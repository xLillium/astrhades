"""Pose authoring and baking. All game-space deltas use metres and degrees.
Keys are kept local to the pose bones in Blender, including planted IK results.
No hard dependency on drivers, constraints, or a separate clip retargeter.
"""
from forms import *
import bpy
import scene

IDENTITY=Quaternion()


def q(x=0,y=0,z=0):
    return Quaternion(D,radians(y)) @ Quaternion(X,radians(x)) @ Quaternion(Z,radians(z))


def pulse(t,begin,peak,end):
    return step(begin,peak,t)*step(end,peak,t)


def value(t,*keys):
    """Piecewise smooth scalar / vector animation. Keys are (phase, value)."""
    for (a,x),(b,y) in zip(keys,keys[1:]):
        if t<=b:return blend(x,y,step(a,b,t))
    return keys[-1][1]


class Pose:
    def __init__(self,g):
        self.g=g
        self.local={}

    def set(self,name,x=0,y=0,z=0,p=O,*,rot=None):
        assert name in self.g.bones,name
        self.local[name]=(q(x,y,z) if rot is None else rot,V(p))

    def add(self,name,x=0,y=0,z=0,p=O,*,rot=None):
        old,offset=self.local.get(name,(IDENTITY,O))
        self.set(name,p=offset+V(p),rot=(rot or q(x,y,z))@old)

    def bind(self,name):return self.g.game(self.g.bones[name][0]) if name else O

    def world(self,name):
        if name is None:return IDENTITY.copy(),O.copy()
        p=self.g.bones[name][1]
        m,v=self.world(p)
        r,y=self.local.get(name,(IDENTITY,O))
        return m@r,v+m@(self.bind(name)-self.bind(p)+y)

    def place(self,bone,point=None,rotation=None):
        parent=self.g.bones[bone][1]
        m,v=self.world(parent)
        inv=m.conjugated()
        rot,p=self.local.get(bone,(IDENTITY,O))
        if point is not None:p=inv@(V(point)-v)-self.bind(bone)+self.bind(parent)
        if rotation is not None:rot=inv@rotation
        self.set(bone,p=p,rot=rot)

    def two(self,upper,lower,tip,target,pole,*,roll=0):
        """Two-bone solve. A stable pole in the parent's basis defines the
        elbow plane through shoulder turns. The final twist is independent.
        """
        _,a=self.world(upper)
        parent=self.g.bones[upper][1]
        direction=self.world(parent)[0]
        u=self.bind(lower)-self.bind(upper)
        v=self.bind(tip)-self.bind(lower)
        axis=(target-a).normalized()
        l,m=u.length,v.length
        d=max(abs(l-m)+.0005,min((target-a).length,l+m-.0005))
        side=V(pole)-axis*axis.dot(pole)
        if side.length<.0001:side=axis.cross(Z if abs(axis.z)<.88 else X)
        along=(d*d+l*l-m*m)/(2*d)
        b=a+axis*along+side.normalized()*sqrt(max(0,l*l-along*along))
        c=a+d*axis
        q1=(direction@u).rotation_difference(b-a) @ direction
        q2=(q1@v).rotation_difference(c-b) @ q1
        self.place(upper,rotation=q1)
        self.place(lower,rotation=Quaternion((c-b).normalized(),radians(roll))@q2)

    def arm(self,i,target,pole,twist=0,wrist=(0,0,0)):
        """Wrist targets relative to the shoulder, in clavicle space, expressed
        in fractions of the two-link arm length. Mirror pose across X for 0.
        """
        s=SIDES[i]
        a,b,c=('Arm'+str(i),'Elbow'+str(i),'Palm'+str(i))
        m=self.world(self.g.bones[a][1])[0]
        L=(self.bind(a)-self.bind(b)).length+(self.bind(b)-self.bind(c)).length
        # Ease into the extension limit. A hard clamp at a straight arm
        # makes the elbow snap for one frame when the shoulder catches up.
        reach=mirror(s,target)
        length=reach.length
        if length>.966:
            reach*=(.966+.032*(1-exp((.966-length)/.032)))/length
        pt=self.world(a)[1]+m@reach*L
        self.two(a,b,c,pt,m@mirror(s,pole),roll=twist*s)
        # A pronation helper cancels the swivel at the elbow cup. Blend the
        # cancellation out toward the wrist, which carries the complete roll.
        helper='Pronator'+str(i)
        if helper in self.g.bones:
            self.set(helper,rot=Quaternion((self.bind(c)-self.bind(b)).normalized(),radians(-twist*s)))
        self.set(c,wrist[0],wrist[1]*s,wrist[2]*s)

    def grip(self,i,curl,spread=0):
        s=SIDES[i]
        for j in range(4):
            k=f'Digit{i}_{j}'
            if k not in self.g.bones:continue
            u=curl*(.951+.057*j)
            self.set(k,y=s*(j-1.42)*spread,z=-s*67*u)
            self.set(k+'End',z=-s*(81*u+6))
        if 'Thumb'+str(i) in self.g.bones:
            self.set('Thumb'+str(i),x=52*curl,y=s*27*curl,z=-s*14*curl)

    def legs(self,dx=.0,dy=.0,dz=.0,step_length=0,lift=0,phase=0):
        for i,s in enumerate(SIDES):
            a,b,c=('Thigh'+str(i),'Shin'+str(i),'Foot'+str(i))
            swing=sin(tau*phase)*s
            rise=max(0,cos(tau*phase)*s) if lift>0 else 0
            foot=self.bind(c)+V((s*dx,dy+rise*lift,s*dz+step_length*swing))
            self.two(a,b,c,foot,(s*.33,0,1.))
            self.place(c,rotation=q(rise*13,5*s))


def keys(g,rig,models):
    animation=rig.animation_data_create()
    actions={}
    bases={b.name:(b.bone.matrix_local.to_3x3().transposed()@scene.B).to_quaternion()
           for b in rig.pose.bones}
    for name,(seconds,fn) in g.clips.items():
        count=round(seconds*30)
        action=bpy.data.actions.new(name='AN_'+name)
        animation.action=action
        previous={}
        track_names=set()
        reset(rig)
        for k in range(count+1):
            t=k/count
            pose=Pose(g)
            fn(pose,t)
            # Do not let one clip's last frame influence the next clip.
            if not k:track_names=set(pose.local)
            assert track_names==set(pose.local),(name,track_names.symmetric_difference(pose.local))
            for joint,(r,p) in pose.local.items():
                bone=rig.pose.bones[joint]
                basis=bases[joint]
                rot=basis@r@basis.conjugated()
                rot.normalize()
                if joint in previous and previous[joint].dot(rot)<0:rot.negate()
                previous[joint]=rot
                bone.rotation_mode='QUATERNION'
                bone.rotation_quaternion=rot
                bone.location=basis@p
                bone.keyframe_insert('rotation_quaternion',frame=k+1,group=joint)
                bone.keyframe_insert('location',frame=k+1,group=joint)
        for layer in action.layers:
            for strip in layer.strips:
                for channel in strip.channelbags:
                    for curve in channel.fcurves:
                        for k in curve.keyframe_points:k.interpolation='LINEAR'
        actions[name]=action
        track=animation.nla_tracks.new()
        track.name=action.name
        track.mute=True
        track.strips.new(action.name,1,action)
        animation.action=None
    for name,action in actions.items():
        apply(rig,action,.5)
        extent=scene.bounds(models,True)
        assert np.max(np.abs(extent))<7.,(name,extent)
        assert (extent[1]-extent[0]).min()>.08,(name,extent)
    rest(rig)
    print('Actions and mid-clip deformation verified:',', '.join(actions),flush=True)
    return actions


def apply(rig,action,t):
    reset(rig)
    rig.animation_data.action=action
    if len(action.slots):rig.animation_data.action_slot=action.slots[0]
    bpy.context.scene.frame_set(1+round((action.frame_range[1]-1)*t))
    bpy.context.view_layer.update()


def reset(rig):
    for pb in rig.pose.bones:pb.matrix_basis=Matrix.Identity(4)


def rest(rig):
    rig.animation_data.action=None
    reset(rig)
    bpy.context.scene.frame_set(1)
    bpy.context.view_layer.update()
