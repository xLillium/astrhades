"""Reopen the delivered .blend files in a clean process. Read only.
blender -b --factory-startup --python-exit-code 1 -P tools/atelier/src/audit.py -- all --installed
"""
import argparse
import hashlib
import importlib
import sys
from pathlib import Path
import bpy
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent))
import animation
import scene
from forms import ART, ASSETS, OUT, ROSTER


def check(role,installed):
    g=importlib.import_module(role).make()
    native=OUT/(role+'.blend')
    bpy.ops.wm.open_mainfile(filepath=str(native),load_ui=False,use_scripts=False)
    sc=bpy.context.scene
    assert sc.render.fps==30 and sc.unit_settings.scale_length==1,role
    assert sc.view_settings.view_transform=='AgX' and sc.camera,role
    for layer in ('Blockout','Reference','Geo','Collision','Lights','Cameras','Rig'):
        assert scene.coll(layer).objects,(role,layer)
    for layer in ('Blockout','Reference','Collision'):
        assert scene.coll(layer).hide_render,(role,layer)
    for direction in ('front','left','right','back'):
        name=direction+'.png'
        reference=bpy.data.images[name]
        assert reference.packed_file and tuple(reference.size)==(1024,1024),(role,name)
        assert reference.packed_file.data==(ART/role/name).read_bytes(),(role,'different drawing',name)
    maps=[img for img in bpy.data.images if img.name.startswith('T_')]
    assert {img.name.split('_')[-1] for img in maps}=={'BC','N','ORM','E'},role
    for img in maps:
        assert img.packed_file and tuple(img.size)==(g.atlas,g.atlas),(role,img.name)
    rig,=[ob for ob in scene.coll('Rig').objects if ob.type=='ARMATURE']
    assert rig.animation_data.action is None and all(t.mute for t in rig.animation_data.nla_tracks),role
    assert set(rig.data.bones.keys())==set(g.bones),role
    for name,(_,joint) in g.sockets.items():
        ref=bpy.data.objects[name]
        assert ref.parent==rig and ref.parent_type=='BONE' and ref.parent_bone==joint,(role,name)
    models=list(scene.coll('Geo').objects)
    assert 0<len(models)<=30 and all(m.find_armature()==rig and m.data.uv_layers.active for m in models),role
    neutral=scene.bounds(models,True)
    # The drawing height sets scale. A curved horn or pearl can overhang
    # its landmark, so compare to the actual authored surface in metres.
    assert -.02<neutral[0][2]<.02,(role,neutral)
    metrics=scene.validate(g,models)
    assert np.allclose(neutral,metrics['bounds'],atol=.00001),(role,'not at rest')
    for group,strips in g.groups.items():
        name='SM_'+role.title()+'_'+group
        obj=bpy.data.objects[name]
        expected=np.asarray([g.blender(v) for strip in strips for v in strip.points.reshape(-1,3)],dtype='f')
        actual=np.empty((len(obj.data.vertices),3),dtype='f')
        obj.data.vertices.foreach_get('co',actual.ravel())
        assert np.allclose(actual,expected,rtol=0,atol=.00001),(role,name,'different geometry')
    assert set(bpy.data.actions.keys())=={'AN_'+name for name in g.clips},role
    for name,(seconds,_) in g.clips.items():
        take=bpy.data.actions['AN_'+name]
        assert tuple(take.frame_range)==(1,1+round(seconds*30)),(role,name)
        animation.apply(rig,take,.5)
        ext=scene.bounds(models,True)
        assert np.isfinite(ext).all() and np.max(np.abs(ext))<7.,(role,name,ext)
        assert (ext[1]-ext[0]).min()>.08,(role,name,ext)
    animation.rest(rig)
    assert np.allclose(scene.bounds(models,True),neutral,atol=.0001),(role,'rest')
    glb=OUT/(role+'.glb')
    digest=hashlib.sha256(glb.read_bytes()).digest()
    if installed:
        assert digest==hashlib.sha256((ASSETS/glb.name).read_bytes()).digest(),(role,'uninstalled change')
    print(f'{role:>7}  {len(models):2} parts  {len(g.bones):2} joints  {len(g.sockets):2} sockets  '
          f'{len(g.clips):2} actions  {glb.name}  {digest.hex()[:16]}',flush=True)
    return len(g.clips)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('roles',nargs='+',choices=ROSTER+('all',))
    parser.add_argument('--installed',action='store_true')
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    names=ROSTER if 'all' in args.roles else args.roles
    total=0
    for role in names:
        print(f'Checking {role}...',flush=True)
        total+=check(role,args.installed)
    print(f'Reopened {len(names)} character projects and checked {total} actions.',flush=True)
