"""Blender CLI entry point. Run from the repository root.
blender -b --factory-startup --python-exit-code 1 -P tools/atelier/src/build.py -- bront --review --install
"""
import sys
import argparse
import importlib
import json
import struct
import shutil
import time
from pathlib import Path
import bpy
sys.path.insert(0,str(Path(__file__).resolve().parent))
import scene
import paint
import animation
import review
import portraits
import performance
import clearance
import silhouette
from forms import *


def export(g,folder,rig,models,sockets):
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=rig
    for ob in [*models,rig,*sockets]:ob.select_set(True)
    # Store every reference and material inside the native project.
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.file.pack_all()
    project=folder/(g.id+'.blend')
    bpy.ops.wm.save_as_mainfile(filepath=str(project),compress=True)
    file=folder/(g.id+'.glb')
    bpy.ops.export_scene.gltf(
        filepath=str(file),use_selection=True,export_format='GLB',export_image_format='AUTO',
        export_draco_mesh_compression_enable=False,export_meshopt_compression_enable=False,
        export_yup=True,export_skins=True,export_rest_position_armature=True,
        export_normals=True,export_texcoords=True,export_materials='EXPORT',
        export_tangents=False,export_leaf_bone=False,export_influence_nb=4,
        export_all_influences=False,export_def_bones=False,export_morph=False,
        export_animations=True,export_animation_mode='ACTIONS',export_frame_range=False,
        export_anim_slide_to_zero=True,export_force_sampling=True,
        export_optimize_animation_size=True,export_reset_pose_bones=True)
    return file


def check(g,file,report):
    with open(file,'rb') as stream:
        signature,version,size,num,section=struct.unpack('<4s4I',stream.read(20))
        assert signature==b'glTF' and version==2 and size==file.stat().st_size and section==0x4E4F534A
        src=json.loads(stream.read(num))
    assert len(src['materials'])==len(src['skins'])==1
    assert len(src['meshes'])==report['meshes']
    nodes=src['nodes']
    joint_ids=src['skins'][0]['joints']
    assert len(joint_ids)==len(g.bones) and nodes[joint_ids[0]]['name']=='Root'
    assert {nodes[i]['name'] for i in joint_ids}==set(g.bones)
    assert all(j<i for i,n in enumerate(joint_ids) for j,m in enumerate(joint_ids)
               if n in nodes[m].get('children',[]))
    assert set(g.sockets).issubset({n['name'] for n in nodes})
    assert all(n.get('skin')==0 for n in nodes if 'mesh' in n)
    assert all('bufferView' in img and 'uri' not in img for img in src['images'])
    assert len(src['images'])>=4
    mat=src['materials'][0]
    assert all(k in mat for k in ('normalTexture','emissiveTexture'))
    assert all(k in mat['pbrMetallicRoughness'] for k in ('baseColorTexture','metallicRoughnessTexture'))
    indices=0
    for m in src['meshes']:
        for p in m['primitives']:
            assert p['material']==0
            assert set(p['attributes'])=={'POSITION','NORMAL','TEXCOORD_0','WEIGHTS_0','JOINTS_0'}
            indices+=src['accessors'][p['indices']]['count']
    assert indices==report['triangles']*3,(indices,report['triangles'])
    names=[a['name'] for a in src['animations']]
    assert set(names)=={'AN_'+c for c in g.clips},names
    report.update(bytes=size,clips=names)
    print('Packed GLB',size,'bytes.',', '.join(names),flush=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(file),import_pack_images=True,merge_vertices=False,disable_bone_shape=True)
    models=[o for o in bpy.data.objects if o.type=='MESH']
    rigs=[o for o in bpy.data.objects if o.type=='ARMATURE']
    assert len(models)==report['meshes'] and len(rigs)==1
    assert all(o.find_armature()==rigs[0] and o.data.uv_layers.active for o in models)
    assert len(rigs[0].data.bones)==len(g.bones) and len(bpy.data.actions)>=len(g.clips)
    assert sum(len(m.data.polygons) for m in models)==report['triangles']
    assert all(i.size[0]==g.atlas and i.size[1]==g.atlas for i in bpy.data.images if i.type=='IMAGE')
    print('Round-trip import passed.',flush=True)


def build(role,args):
    start=time.monotonic()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    module=importlib.import_module(role)
    g=module.make()
    assert role==g.id
    cache=CACHE/g.id
    if args.fast:cache=cache/'draft'
    cache.mkdir(parents=True,exist_ok=True)
    OUT.mkdir(exist_ok=True)
    if args.fast:g.atlas=1024
    if args.atlas:g.atlas=args.atlas
    scene.prepare(g)
    scene.view(g)
    maps=paint.bake(g,cache)
    models=scene.geometry(g,paint.surface(g,maps))
    rig,sockets=scene.rigging(g,models)
    report=scene.validate(g,models)
    report['timing']=performance.audit(g)
    if args.review:
        report['projection']=silhouette.audit(g,cache)
    if not args.fast:
        report['clearance']=clearance.audit(g)
    review.lights(g)
    actions=animation.keys(g,rig,models)
    bpy.context.scene.frame_end=round(max(a.frame_range[1] for a in actions.values()))
    if not args.study:file=export(g,cache if args.fast else OUT,rig,models,sockets)
    if args.review:review.grid(g,cache,models,rig,actions,args.fast)
    if args.motion:review.grid(g,cache,models,rig,actions,args.fast,True)
    if args.portrait:review.portrait(g,cache,models,rig,actions,args.clip,args.time,args.angle,args.elev,args.fast)
    if args.install:portraits.icon(g,cache,models,rig,actions)
    if not args.study:
        check(g,file,report)
        if args.install:
            shutil.copyfile(file,ASSETS/file.name)
            portraits.atlas([g.id])
    (cache/'checks.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(role,'completed in',round(time.monotonic()-start,1),'s.',flush=True)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('roles',nargs='+',choices=ROSTER+('all',))
    parser.add_argument('--atlas',type=int)
    parser.add_argument('--clip',default='Idle')
    parser.add_argument('--time',type=float,default=.182)
    parser.add_argument('--angle',type=float,default=28.)
    parser.add_argument('--elev',type=float,default=3.)
    for flag in ('study','fast','review','motion','portrait','install'):
        parser.add_argument('--'+flag,action='store_true')
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    if args.install and (args.study or args.fast):parser.error('Only publish a full, verified export.')
    for role in (ROSTER if 'all' in args.roles else args.roles):build(role,args)
