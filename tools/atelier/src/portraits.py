"""Render the book's icon sheet from the same dressed, posed figures.
Run after a roster rebuild. No external raster pipeline or sidecar atlases.
"""
import bpy
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import review,animation
from forms import *

# (tile, field width in metres, three-quarter offset, hue for backdrop)
CONFIG={
    'bront':(0,.928,21,0xCE4F24),
    'thessa':(1,.844,-24,0x0FACC0),
    'avar':(2,.946,-19,0xEE872A),
    'hound':(3,.74,26,0xE27228),
    'seer':(4,.691,23,0x8355CC),
    'titan':(5,.832,-24,0xDE6031),
    'harpy':(6,.723,-22,0xAC2348),
    'reaper':(7,.71,22,0x761838),
    'ward':(8,1.52,12,0x8B47CA),
    'nema':(9,.691,26,0x22AC9A),
    'ione':(10,.704,-23,0xBE4A2B),
}


def icon(g,cache,models,rig,actions):
    index,width,angle,color=CONFIG[g.id]
    sc=bpy.context.scene
    for ob in models:ob.hide_render=True
    animation.apply(rig,actions['Idle'],.199)
    pivot=next(o for o in bpy.data.objects if o.name=='SOCKET_Focus')
    target=pivot.matrix_world.translation.copy()
    elev=4.
    rotation=rx(radians(elev))@rz(radians(angle))
    anchor=V((0,0,g.height*.531))
    parts,_,_=review.frame(models,angle,elev)
    for ob in parts:ob.location=anchor-rotation@target
    cam=sc.camera
    cam.data.type='ORTHO'
    cam.data.ortho_scale=width
    cam.location=anchor+V((0,-8,width*.048))
    cam.rotation_euler=(pi*.5,0,0)
    hue=V(tuple(((color>>k&255)/255.)**2.2 for k in (16,8,0)))
    panel=review.plate(2,6,3.8,hue*.113)
    lamp=bpy.data.lights.new('Bounce','POINT')
    lamp.energy=95.
    lamp.shadow_soft_size=.19
    lamp.color=hue
    key=bpy.data.objects.new('Icon light',lamp)
    sc.collection.objects.link(key)
    key.location=anchor+V((.28,.431,.071))
    review.capture(sc,cache/'icon',256,256,32)
    review.destroy(parts+[panel])
    bpy.data.objects.remove(key,do_unlink=True)
    animation.rest(rig)


def atlas(names=None):
    tile=256
    page=np.ones((tile*3,tile*4,4),dtype='f')
    page[:,:,:3]=.062
    target=ROOT/'assets'/'art'/'bestiary.png'
    # A single-role rebuild must not clear portraits that came from a
    # different machine. Treat the other shipped tiles as read-only.
    if target.is_file() and names is not None:
        source=bpy.data.images.load(str(target),check_existing=False)
        assert tuple(source.size)==(tile*4,tile*3)
        source.pixels.foreach_get(page.ravel())
        bpy.data.images.remove(source)
    for name,(idx,*_) in CONFIG.items():
        if names is not None and name not in names:continue
        path=CACHE/name/'icon.png'
        if not path.is_file():raise FileNotFoundError(path)
        image=bpy.data.images.load(str(path),check_existing=False)
        pixels=np.empty((tile,tile,4),dtype='f')
        image.pixels.foreach_get(pixels.ravel())
        j=tile*(2-idx//4)
        i=tile*(idx%4)
        page[j:j+tile,i:i+tile]=pixels
    image=bpy.data.images.new('Bestiary',tile*4,tile*3,alpha=False)
    image.pixels.foreach_set(page.ravel())
    image.filepath_raw=str(target)
    image.file_format='PNG'
    image.save()


if __name__=='__main__':
    args=sys.argv[sys.argv.index('--')+1:]
    for name in (CONFIG if 'all' in args else args):
        bpy.ops.wm.open_mainfile(filepath=str(OUT/(name+'.blend')))
        import importlib
        g=importlib.import_module(name).make()
        models=[o for o in bpy.data.collections['COL_Geo'].objects if o.type=='MESH']
        rig=next(o for o in bpy.data.objects if o.type=='ARMATURE')
        icon(g,CACHE/name,models,rig,{'Idle':bpy.data.actions['AN_Idle']})
    atlas(None if 'all' in args else args)
