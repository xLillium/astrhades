"""Neutral multi-view and portrait lighting for a Cycles review."""
import bpy
import animation
import scene
from forms import *


def lights(g):
    sc=bpy.context.scene
    sc.render.engine='CYCLES'
    prefs=bpy.context.preferences.addons['cycles'].preferences
    try:
        prefs.compute_device_type='OPTIX'
        prefs.refresh_devices()
    except TypeError:pass
    for d in prefs.devices:d.use=(d.type=='OPTIX')
    if not any(d.use for d in prefs.devices):
        sc.cycles.device='CPU'
        sc.render.threads_mode='FIXED'
        sc.render.threads=6
    else:sc.cycles.device='GPU'
    print('Cycles device',sc.cycles.device,[d.name for d in prefs.devices if d.use],flush=True)
    sc.cycles.samples=32
    sc.cycles.use_adaptive_sampling=True
    sc.cycles.use_denoising=True
    sc.cycles.denoiser='OPENIMAGEDENOISE'
    sc.cycles.max_bounces=6
    sc.view_settings.view_transform='AgX'
    sc.view_settings.look='AgX - Medium High Contrast'
    sc.world=bpy.data.worlds.new('Nightfall')
    bg=sc.world.node_tree.nodes.get('Background')
    bg.inputs[0].default_value=(.24,.272,.332,1)
    bg.inputs[1].default_value=.694
    target=V((0,0,g.height*.53))
    for name,p,r,flux,color in [
        ('Pearl',(-3.2,-4.73,5.6),4.6,987,(1,.863,.72)),
        ('Sky',(4.8,-2.61,2.1),3.7,587,(.574,.739,1)),
        ('Ember',(1.4,2.9,3.8),2.68,1349,(1,.398,.213)),
        ('Top',(-2.2,1.3,1.8),1.87,384,(.36,.659,1))]:
        l=bpy.data.lights.new('LGT_'+name,'AREA')
        l.energy=flux
        l.color=color
        l.shape='DISK'
        l.size=r
        ob=scene.link(bpy.data.objects.new(l.name,l),'Lights')
        ob.location=V(p)+target
        ob.rotation_euler=(-V(p)).to_track_quat('-Z','Y').to_euler()
    return sc


def shader(name,color,emit=False):
    m=bpy.data.materials.new(name)
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=(*color,1)
    bs.inputs['Roughness'].default_value=.65
    if emit:
        bs.inputs['Base Color'].default_value=(0,0,0,1)
        bs.inputs['Emission Color'].default_value=(*color,1)
        bs.inputs['Emission Strength'].default_value=1
        bs.inputs['Specular IOR Level'].default_value=0.
    return m


def plate(width,height,y=3,color=(.033,.043,.074)):
    mesh=bpy.data.meshes.new('Studio')
    mesh.from_pydata([(-width,y,-height),(width,y,-height),(width,y,height),(-width,y,height)],[],[(0,1,2,3)])
    mesh.materials.append(shader('Velvet',color,True))
    ob=scene.link(bpy.data.objects.new('Panel',mesh),'Geo')
    ob.visible_shadow=False
    ob.visible_diffuse=False
    ob.visible_glossy=False
    return ob


def capture(sc,name,width,height,samples):
    sc.cycles.samples=samples
    sc.render.resolution_x=width
    sc.render.resolution_y=height
    sc.render.image_settings.file_format='PNG'
    sc.render.image_settings.color_mode='RGB'
    sc.render.filepath=str(name.with_suffix('.png'))
    print('Cycles',width,height,samples,name,flush=True)
    bpy.ops.render.render(write_still=True)


def frame(models,angle,elevation):
    dg=bpy.context.evaluated_depsgraph_get()
    rotation=rx(radians(elevation))@rz(radians(angle))
    outputs=[]
    points=[]
    for obj in models:
        mesh=bpy.data.meshes.new_from_object(obj.evaluated_get(dg),depsgraph=dg)
        mesh.transform(rotation.to_4x4())
        ob=scene.link(bpy.data.objects.new('Proof',mesh),'Geo')
        data=np.empty((len(mesh.vertices),3),dtype='f')
        mesh.vertices.foreach_get('co',data.ravel())
        points.append(data)
        outputs.append(ob)
    pts=np.concatenate(points)
    lo,hi=V(pts.min(axis=0)),V(pts.max(axis=0))
    return outputs,(hi+lo)/2,hi-lo


def destroy(objects):
    for ob in objects:
        mesh=ob.data
        bpy.data.objects.remove(ob,do_unlink=True)
        bpy.data.meshes.remove(mesh)


def grid(g,cache,models,rig,actions,fast=False,reel=False):
    sc=bpy.context.scene
    cam=sc.camera
    cam.data.type='ORTHO'
    cam.location=(0,-20,0)
    cam.rotation_euler=(pi*.5,0,0)
    for obj in models:obj.hide_render=True
    clay=shader('Slip',(.437,.389,.325))
    mask=shader('Ink',(0.,0.,0.),True)
    photos=[]
    if reel:
        frames=[(key,t,ang,10,None) for key in g.clips for t,ang in
                ((.27,-27),(.487,36),(.674,66))]
        while len(frames)%4:frames.append(('Idle',.33,25,48,None))
    else:
        frames=[(None,0,0,0,None),(None,0,-90,0,None),
                (None,0,180,0,None),(None,0,90,0,None),
                ('Idle',.38,34,10,None),('Idle',.18,-43,30,clay),
                ('Idle',.38,17,5,mask),('Idle',.19,-21,48,None)]
    w,h=4,len(frames)//4
    cam.data.ortho_scale=max(w,h)*1.1
    panel=plate(5,9,color=(.091,.119,.155))
    for j,(clip,t,angle,elev,mat) in enumerate(frames):
        if clip:animation.apply(rig,actions[clip],t)
        else:animation.rest(rig)
        parts,center,extent=frame(models,angle,elev)
        scale=1/max(extent.x,extent.z)
        shift=V(((j%w-(w-1)/2)*1.1,0,((h-1)/2-j//w)*1.1))
        for ob in parts:
            ob.location=shift-center*scale
            ob.scale=(scale,)*3
            if mat:ob.data.materials[0]=mat
        photos+=parts
    for light in scene.coll('Lights').objects:
        light.location-=Z*g.height*.53
        light.location*=1.87
        light.data.energy*=1.87**2
        light.data.size*=1.87
    unit=(384 if fast else 590) if not reel else 356
    capture(sc,cache/('motion' if reel else 'views'),unit*w,unit*h,12 if fast else 32)
    destroy(photos+[panel])
    for light in scene.coll('Lights').objects:
        light.location/=1.87
        light.location+=Z*g.height*.53
        light.data.energy/=1.87**2
        light.data.size/=1.87
    animation.rest(rig)


def portrait(g,cache,models,rig,actions,clip='Idle',t=.182,angle=28,elevation=3,fast=False):
    sc=bpy.context.scene
    for obj in models:obj.hide_render=True
    animation.apply(rig,actions[clip],t)
    parts,center,extent=frame(models,angle,elevation)
    for ob in parts:ob.location=-center+Z*g.height*.53
    cam=sc.camera
    cam.data.type='PERSP'
    cam.data.lens=65
    cam.data.clip_start=.03
    cam.location=(0,-max(extent.z*1.086,extent.x)*2.09-extent.y*.37,g.height*.53)
    cam.rotation_euler=(pi*.5,0,0)
    back=plate(18,18,3.8,(.008,.011,.021))
    dim=934 if fast else 1760
    capture(sc,cache/('portrait' if clip=='Idle' else clip.lower()),dim,dim,16 if fast else 48)
    destroy(parts+[back])
    animation.rest(rig)
