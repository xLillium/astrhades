"""Blender scene assembly, logical parts, quad checks and deform groups."""
from collections import Counter
import bpy
import bmesh
from forms import *
from paint import SWATCH

COLLECTIONS=('Reference','Blockout','Geo','Rig','Collision','Lights','Cameras')
B=axes(X,Z,-D) # game XYZ to Blender XYZ


def coll(name):return bpy.data.collections['COL_'+name]
def link(obj,name):
    coll(name).objects.link(obj)
    return obj


def empty(name,pos,layer,size=.046):
    obj=link(bpy.data.objects.new(name,None),layer)
    obj.location=pos
    obj.empty_display_size=size
    return obj


def view(g):
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=1
    scene.render.fps=30
    for name in COLLECTIONS:
        c=bpy.data.collections.new('COL_'+name)
        scene.collection.children.link(c)
        if name in ('Blockout','Reference','Collision'):
            c.hide_render=True
            c.hide_viewport=True
    # Match the orthographic registration before building the surface.
    target=empty('EMPTY_CamTarget_Study',(0,0,g.height*.5),'Cameras')
    for name,d in [('Front',-D),('Left',X),('Right',-X),('Back',D),('Study',-D+.68*X+.18*Z)]:
        camera=bpy.data.cameras.new('CAM_'+name)
        ob=link(bpy.data.objects.new(camera.name,camera),'Cameras')
        ob.location=target.location+d.normalized()*9
        ob.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler()
        camera.type='ORTHO'
        camera.ortho_scale=g.width*g.scale
        if name=='Front':scene.camera=ob
        if name=='Study':continue
        image=bpy.data.images.load(str(ART/g.id/(name.lower()+'.png')),check_existing=True)
        guide=empty('REF_'+name,target.location-d*.95,'Reference',g.width*g.scale)
        guide.empty_display_type='IMAGE'
        guide.data=image
        guide.rotation_euler=ob.rotation_euler
        guide.color[3]=.34
        guide.empty_image_depth='BACK'
        guide.hide_render=True
    # A true-scale mannequin and the existing combat capsule are artist guides.
    for ref,layer,diameter,h,x in [('Scale_180','Blockout',.46,1.8,-1.96),
                                      ('Combat','Collision',2*g.radius,g.capsule_height,0)]:
        bm=bmesh.new()
        r=min(h/2,diameter/2)
        bmesh.ops.create_uvsphere(bm,u_segments=14,v_segments=10,radius=r)
        for v in bm.verts:v.co.z+=h*.5+copysign(max(0,h*.5-r),v.co.z)
        data=bpy.data.meshes.new('SM_'+g.id.title()+'_'+ref)
        bm.to_mesh(data)
        bm.free()
        obj=link(bpy.data.objects.new(data.name,data),layer)
        obj.location.x=x
        obj.display_type='WIRE'
    scene.render.resolution_x=scene.render.resolution_y=1280
    scene.render.resolution_percentage=100
    scene.view_settings.view_transform='AgX'


def prepare(g):
    totals=Counter()
    for name,group in g.groups.items():
        for strip in group:
            assert np.isfinite(strip.points).all(),name
            for weights in strip.weights:
                if isinstance(weights,str):
                    assert weights in g.bones,(name,weights)
                else:
                    assert 0<len(weights)<=4 and abs(sum(weights.values())-1)<.00001
                    assert all(b in g.bones and w>0 for b,w in weights.items()),weights
            totals[name]+=strip.points.shape[0]*strip.points.shape[1]*2-(0 if strip.loop else 4)
    print(g.id,dict(totals),'triangles',sum(totals.values()),'budget',g.budget,flush=True)
    assert 400<sum(totals.values())<=g.budget,'Triangle budget exceeded'
    assert len(g.groups)<=30 and len(g.bones)<=128
    return totals


def geometry(g,mat):
    models=[]
    for group,strips in g.groups.items():
        name='SM_'+g.id.title()+'_'+group
        points=[]
        faces=[]
        nodes=[]
        weights=defaultdict(list)
        for strip in strips:
            start=len(points)
            rows,cols=strip.points.shape[:2]
            points.extend([g.blender(v) for v in strip.points.reshape(-1,3)])
            for j,influences in enumerate(strip.weights):
                if isinstance(influences,str):
                    weights[influences,1.].append(j+start)
                else:
                    for key,v in influences.items():weights[key,float(round(v,6))].append(j+start)
            tile=getattr(strip,'tile',(1,1,1,1,None))
            for j in range(rows if strip.loop else rows-1):
                a=start+j*cols
                b=start+((j+1)%rows)*cols
                for i in range(cols):
                    t=(i+1)%cols
                    faces.append((a+i,a+t,b+t,b+i))
                    nodes.append((strip,start,i,j,tile))
            if not strip.loop:
                end=start+(rows-1)*cols
                # Polygon caps are rigid end zones. Triangulate them while
                # preserving every single loop on the bending portion.
                for root in (start,end):
                    if strip.lining:
                        # Pair each outer edge to the matching lining edge.
                        # A single triangulation fan would close the open hem.
                        for j in range(cols//2-1):
                            f=(root+j,root+j+1,root+cols-2-j,root+cols-1-j)
                            faces.append(f if root==end else f[::-1])
                            nodes.append((strip,start,-2,root,tile))
                    else:
                        for j in range(1,cols-1):
                            f=(root,root+j,root+j+1)
                            faces.append(f if root==end else f[::-1])
                            nodes.append((strip,start,-1,root,tile))
        data=bpy.data.meshes.new(name)
        data.from_pydata(points,[],faces)
        assert not data.validate(verbose=True),name
        bm=bmesh.new()
        bm.from_mesh(data)
        assert all(e.is_manifold for e in bm.edges),name+' boundary'
        assert all(v.link_faces for v in bm.verts),name+' loose vertex'
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        bm.normal_update()
        bm.to_mesh(data)
        bm.free()
        data.update()
        assert len(data.polygons)==len(faces)
        # One seam on the inside of a loop, and another on closing rings.
        uv=np.empty((len(data.loops),2),dtype='f')
        for f,(strip,root,i,j,(px,py,width,height,spacing)) in zip(data.polygons,nodes):
            rows,cols=strip.points.shape[:2]
            f.use_smooth=strip.smooth and i>=0
            for k,vert in zip(f.loop_indices,f.vertices):
                row,col=divmod(vert-root,cols)
                if i==-2:
                    u=min(col,cols-1-col)/cols
                    t=(.012 if row==0 else .988)+(.005 if col>cols//2 else -.005)
                elif i==-1:
                    angle=tau*col/cols
                    u=.5+.36*sin(angle)
                    t=(.016+.014*cos(angle)) if row==0 else .984+.014*cos(angle)
                else:
                    if col==0 and i==cols-1:col=cols
                    if row==0 and j==rows-1:row=rows
                    u=col/cols
                    t=spacing[row] if spacing is not None else row/(rows if strip.loop else rows-1)
                uv[k,0]=(px+width*u)/g.atlas
                uv[k,1]=1-(py+height*t)/g.atlas
        uvmap=data.uv_layers.new(name='Surface')
        uvmap.data.foreach_set('uv',uv.ravel())
        data.set_sharp_from_angle(angle=1.147)
        data.materials.append(mat)
        ob=link(bpy.data.objects.new(name,data),'Geo')
        groups={b:ob.vertex_groups.new(name=b) for b in g.bones}
        for (bone,w),idx in weights.items():groups[bone].add(idx,w,'REPLACE')
        data.update()
        data.calc_loop_triangles()
        models.append(ob)
    return models


def rigging(g,models):
    data=bpy.data.armatures.new('ARM_'+g.id.title())
    ob=link(bpy.data.objects.new(data.name,data),'Rig')
    data.display_type='STICK'
    data.show_names=False
    ob.show_in_front=False
    bpy.context.view_layer.objects.active=ob
    ob.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for name,(p,parent,q) in g.bones.items():
        b=data.edit_bones.new(name)
        if q is None:
            q=next((v for v,par,_ in g.bones.values() if par==name and (p-v).length>2.8),p-D*14)
        assert (p-q).length>.01,(name,p,q)
        b.head=g.blender(p)
        b.tail=g.blender(q)
        if parent:b.parent=data.edit_bones[parent]
        b.use_connect=False
        b.use_deform=True
    bpy.ops.object.mode_set(mode='OBJECT')
    for m in models:
        m.parent=ob
        mod=m.modifiers.new('Skin','ARMATURE')
        mod.object=ob
    bpy.context.view_layer.update()
    sockets=[]
    for name,(p,parent) in g.sockets.items():
        obj=empty(name,g.blender(p),'Rig',.043)
        obj.parent=ob
        obj.parent_type='BONE'
        obj.parent_bone=parent
        bpy.context.view_layer.update()
        obj.matrix_world=Matrix.Translation(g.blender(p))
        sockets.append(obj)
    return ob,sockets


def bounds(objects,deformed=False):
    dg=bpy.context.evaluated_depsgraph_get() if deformed else None
    parts=[]
    for m in objects:
        obj=m.evaluated_get(dg) if deformed else m
        data=np.empty((len(obj.data.vertices),3),dtype='f')
        obj.data.vertices.foreach_get('co',data.ravel())
        parts.append(data)
    pts=np.concatenate(parts)
    assert np.isfinite(pts).all()
    return np.stack((pts.min(axis=0),pts.max(axis=0)))


def validate(g,objects):
    extent=bounds(objects)
    tris=sum(len(o.data.loop_triangles) for o in objects)
    quads=sum(sum(len(p.vertices)==4 for p in o.data.polygons) for o in objects)
    assert quads*2/tris>.7
    assert tris==g.triangles()
    assert abs(extent[0,2])<.0201,(g.id,extent)
    assert all((o.scale-V((1,1,1))).length<.00001 for o in objects)
    print(f'{len(objects)} logical parts, {tris:,} triangles, {len(g.bones)} joints. '
          f'Rest bounds {extent.round(3).tolist()}',flush=True)
    return {'triangles':tris,'joints':len(g.bones),'bounds':extent.tolist(),
            'quads':quads,'meshes':len(objects),'atlas':g.atlas}
