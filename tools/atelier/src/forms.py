"""Articulated, quad-strip surfaces measured in the orthographic drawings.

Local X is image right, Y is the row in the front drawing, Z is distance
toward the camera. A single conversion at the scene boundary gives metres,
Blender -Y forward and Z up. Skin controls and clips use game axes.
"""
from collections import defaultdict
from contextlib import contextmanager
from dataclasses import dataclass
from math import sin, cos, pi, tau, sqrt, copysign, exp, atan2, radians
from pathlib import Path
from mathutils import Matrix, Vector, Quaternion, Euler
import numpy as np

ROOT=Path(__file__).resolve().parents[3]
OUT=ROOT/'out'
CACHE=ROOT/'build'/'atelier'
ASSETS=ROOT/'assets'/'characters'
ART=ROOT/'art'/'turnarounds'
ROSTER=('hound','seer','titan','harpy','reaper','ward','bront','thessa','avar','nema','ione')
V=Vector
X,D,Z=V((1,0,0)),V((0,1,0)),V((0,0,1))
O=V((0,0,0))
SIDES=(-1,1)


def clamp(t):return min(1.,max(0.,t))
def ease(t):
    t=clamp(t)
    return t*t*(3-2*t)


def step(a,b,t):return ease((t-a)/(b-a))
def signed(x,p):return copysign(abs(x)**p,x)
def blend(a,b,t):return a+(b-a)*t
def mirror(s,p):return V((s*p[0],p[1],p[2]))
def sx(s,pts):return [mirror(s,p) for p in pts]
def rx(a):return Matrix.Rotation(a,3,'X')
def ry(a):return Matrix.Rotation(a,3,'Y')
def rz(a):return Matrix.Rotation(a,3,'Z')
def axes(x,y,z):return Matrix((x,y,z)).transposed()


def axis(direction,normal=Z):
    y=V(direction).normalized()
    x=y.cross(normal)
    if x.length_squared<.00001:x=y.cross(D if abs(y.y)<.96 else X)
    x.normalize()
    return axes(x,y,x.cross(y))


def around(n,phase=0):
    for i in range(n):
        a=tau*i/n+phase
        yield i,V((sin(a),0,cos(a)))


def lerpkeys(keys,t):
    if callable(keys):return keys(t)
    if type(keys) in (float,int):return keys
    if isinstance(keys[0],(float,int)):
        q=clamp(t)*(len(keys)-1)
        j=min(int(q),len(keys)-2)
        return blend(keys[j],keys[j+1],q-j)
    for (u,p),(v,q) in zip(keys,keys[1:]):
        if t<=v:return blend(p,q,clamp((t-u)/(v-u)))
    return keys[-1][1]


def path(controls,t):
    f=clamp(t)*(len(controls)-1)
    i=min(len(controls)-2,int(f))
    u=f-i
    p,q=controls[i:i+2]
    m=(q-controls[i-1])*.5 if i else q-p
    n=(controls[i+2]-p)*.5 if i+2<len(controls) else q-p
    return p.lerp(q,ease(u))+m*(u*(1-u)**2)-n*(u*u*(1-u))


def bind(a,b,w):
    if a==b or w<.001:return a
    if w>.999:return b
    return {a:1-w,b:w}


def chain(names,t):
    f=clamp(t)*(len(names)-1)
    i=min(int(f),len(names)-2)
    return bind(names[i],names[i+1],ease(f-i))


def gradient(axis_id,*keys):
    """Standard weight blend with a cubic ease on each side of a joint."""
    def weight(_,p):
        x=p[axis_id]
        for (u,a),(v,b) in zip(keys,keys[1:]):
            if x<=v:return a if a==b else bind(a,b,step(u,v,x))
        return keys[-1][1]
    return weight


@dataclass
class Paint:
    swatch:str
    views:str='all'
    strength:float=1.
    density:float=1.
    boost:float=1.
    sample:object=None
    filter:object=None
    detail:float=1.
    identity:str=''


@dataclass
class Strip:
    points:object
    weights:object
    paint:object
    loop:bool
    smooth:bool
    lining:bool=False


class Studio:
    def __init__(self,id,width,top,floor,height,budget,atlas=2048):
        self.id,self.width,self.floor,self.top=id,width,floor,top
        self.height,self.budget,self.atlas=height,budget,atlas
        self.scale=height/(floor-top)
        self.groups=defaultdict(list)
        self.bones={}
        self.sockets={}
        self.clips={}
        self.origin,self.rotation=O,Matrix.Identity(3)
        self.group='Body'
        self.weight='Root'
        self.joint('Root',(0,floor,0),tail=(0,floor-22,0))
        self.view={'front':(width/2,1,0),'back':(width/2,1,0),
                   'left':(width/2,1,0),'right':(width/2,1,0)}
        self.radius=.5
        self.capsule_height=height*.85
        self.anchors={}

    def blender(self,p):
        return V((p[0],-p[2],self.floor-p[1]))*self.scale

    def game(self,p):
        return V((p[0],self.floor-p[1],p[2]))*self.scale

    def at(self,p):
        return self.origin+self.rotation@V(p)

    def joint(self,name,p,parent=None,*,tail=None):
        assert name not in self.bones and (parent is None or parent in self.bones),name
        self.bones[name]=(self.at(p),parent,None if tail is None else self.at(tail))
        return name

    def socket(self,name,p,parent):
        self.sockets['SOCKET_'+name]=(self.at(p),parent)

    @contextmanager
    def part(self,name=None,weight=None,pos=O,rot=None,scale=1):
        save=self.origin,self.rotation,self.group,self.weight
        self.origin=self.at(pos)
        if rot is not None:self.rotation=self.rotation@rot
        if scale!=1:
            self.rotation=self.rotation@(Matrix.Diagonal(scale) if isinstance(scale,(tuple,list,Vector))
                                         else Matrix.Scale(scale,3))
        if name is not None:self.group=name
        if weight is not None:self.weight=weight
        try:yield
        finally:self.origin,self.rotation,self.group,self.weight=save

    def patch(self,rows,cols,fn,paint,*,loop=False,smooth=True,wt=None,lining=False):
        assert rows>=2 and cols>=3
        points=[]
        weights=[]
        bone=wt or self.weight
        for j in range(rows):
            t=j/(rows if loop else rows-1)
            row=[]
            for i in range(cols):
                p=self.at(fn(j,i,t,i/cols))
                w=bone if not callable(bone) else bone(t,p)
                row.append(p)
                weights.append(w)
            points.append(row)
        self.groups[self.group].append(Strip(np.asarray(points,dtype=np.float32),weights,paint,loop,smooth,lining))

    def loft(self,profile,paint,n=20,*,power=1.,phi=0,warp=None,**kw):
        """Contours with row, half width, depth radius, Z shift and X shift."""
        def surface(j,i,t,u):
            row=profile[j]
            y,w,d=row[:3]
            a=tau*(u-.5)+phi
            q=lerpkeys(power,t)
            v=V((signed(sin(a),q)*w+(row[4] if len(row)>4 else 0),y,
                 signed(cos(a),q)*d+(row[3] if len(row)>3 else 0)))
            return warp(v,t,a) if warp else v
        self.patch(len(profile),n,surface,paint,**kw)

    def oval(self,p,size,paint,n=12,r=7,*,power=1,rot=None,warp=None,**kw):
        with self.part(pos=p,rot=rot,scale=size):
            def surface(j,i,t,u):
                a=tau*(u-.5)
                b=(t-.5)*(pi-.139)
                w=signed(cos(b),power)
                v=V((signed(sin(a),power)*w,signed(sin(b),power),signed(cos(a),power)*w))
                return warp(v,t,a) if warp else v
            self.patch(r+1,n,surface,paint,**kw)

    def sweep(self,pts,w,paint,h=None,*,n=9,r=None,up=Z,twist=0,shape=None,
              power=1,phase=0,warp=None,**kw):
        pts=list(map(V,pts))
        if r is None:r=2*(len(pts)-1)
        if h is None:h=w
        rings=[]
        minimum=.037/max(1.,self.rotation.median_scale)
        last=None
        for j in range(r+1):
            t=j/r
            d=path(pts,min(1,t+.002))-path(pts,max(0,t-.002))
            if d.length<.00001:raise ValueError(f'Zero tangent at {pts}')
            d.normalize()
            if last is None:m=axis(d,up)
            else:m=last.col[1].rotation_difference(d).to_matrix()@last
            last=m
            if twist:m=m@ry(twist*t)
            rings.append((path(pts,t),m.col[0]*max(minimum,lerpkeys(w,t)),m.col[2]*max(minimum,lerpkeys(h,t))))
        def section(j,i,t,u):
            p,x,z=rings[j]
            a=tau*(u-.5)+phase
            k=lerpkeys(power,t)
            u0,v0=signed(sin(a),k),signed(cos(a),k)
            if shape:u0,v0=shape(u0,v0,t,a)
            v=p+x*u0+z*v0
            return warp(v,t,a) if warp else v
        self.patch(r+1,n,section,paint,**kw)

    def line(self,pts,w,paint,n=6,**kw):
        kw.setdefault('r',len(pts)-1)
        self.sweep(pts,w,paint,n=n,**kw)

    def leaf(self,pts,w,paint,*,n=6,r=6,thick=.34,root=.29,**kw):
        tip=min(.051,w*.069)
        self.sweep(pts,[w*root,w*.85,w,w*.754,w*.373,tip],paint,
                   [w*thick*.68,w*thick,w*thick*.76,w*thick*.314,tip],n=n,r=r,**kw)

    def ring(self,p,r,w,paint,*,normal=D,rot=None,n=20,k=6,power=1,warp=None,**kw):
        a,b=(r,r) if isinstance(r,(int,float)) else r
        dr,dh=(w,w) if isinstance(w,(int,float)) else w
        m=axis(normal,D if abs(V(normal).y)<.91 else Z) if rot is None else rot
        with self.part(pos=p,rot=m):
            def vertex(j,i,t,u):
                f=tau*t
                d=dr*cos(u*tau)
                v=V(((a+d)*signed(sin(f),power),dh*sin(u*tau),(b+d)*signed(cos(f),power)))
                return warp(v,t,u) if warp else v
            self.patch(n,k,vertex,paint,loop=True,**kw)

    def jewel(self,p,r,gem,normal=Z,*,n=8,rim='gold',depth=.607):
        m=axis(normal,X if abs(V(normal).y)>.94 else D)
        with self.part(pos=p,rot=m,scale=r):
            self.loft([(-.39,.86,.86),(-.17,1,1),(.2,1,1),(.268,.86,.86)],'bronze',n)
            self.ring((0,.199,0),.884,.123,rim,n=n,k=5)
            self.loft([(.13,.74,.74),(.246,.817,.817),(depth,.45,.45)],gem,n,smooth=False)

    def chain(self,pts,number,r,metal='brass',twist=0,*,wt=None):
        pts=list(map(V,pts))
        for j in range(number):
            t=(j+.5)/number
            p=path(pts,t)
            d=path(pts,t+.012)-path(pts,t-.012)
            m=axis(d)@ry(twist+pi*.5*(j%2))@rx(pi*.5)
            weight=wt(t,self.at(p)) if callable(wt) else wt
            self.ring(p,(.92*r,1.58*r),.311*r,metal,n=12,k=6,rot=m,power=.793,wt=weight)

    def beads(self,pts,count,r,shade='pearl',*,wt=None,sides=7):
        pts=list(map(V,pts))
        self.line(pts,r*.217,'gold',n=4,r=count,wt=wt)
        for j in range(count):
            t=(j+.5)/count
            p=path(pts,t)
            size=r*(.89+.144*cos(tau*t*4))
            self.oval(p,(size,)*3,shade,sides,4,wt=wt(t,self.at(p)) if callable(wt) else wt)

    def triangles(self):
        return sum(len(s.points)*len(s.points[0])*2-(0 if s.loop else 4)
                   for group in self.groups.values() for s in group)
