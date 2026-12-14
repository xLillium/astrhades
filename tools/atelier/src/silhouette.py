"""Audit the T-pose against all four elevations, inside Blender.

Neutral grey is the uniform backdrop, cyan is missing volume and amber
is extra volume. White outlines mark the projection of the actual mesh.
Measurements are a guide to picking the next sculpt pass, not a gate.
"""
import json
import importlib
import sys
from pathlib import Path
import bpy
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent))
from forms import ART,CACHE


def triangles(g):
    pieces=[]
    for group in g.groups.values():
        for strip in group:
            grid=strip.points
            a=grid if strip.loop else grid[:-1]
            b=np.roll(grid,-1,axis=0) if strip.loop else grid[1:]
            c=np.roll(b,-1,axis=1)
            d=np.roll(a,-1,axis=1)
            pieces.extend([np.stack(face,axis=2).reshape(-1,3,3) for face in ((a,b,c),(a,c,d))])
            if not strip.loop:
                for cap in (grid[0],grid[-1]):
                    if strip.lining:
                        half=len(cap)//2
                        p,q=cap[:half],cap[half:][::-1]
                        pieces.extend([np.stack(f,axis=1) for f in ((p[:-1],p[1:],q[1:]),(p[:-1],q[1:],q[:-1]))])
                    else:
                        pieces.append(np.stack((np.broadcast_to(cap[0],cap[1:-1].shape),cap[1:-1],cap[2:]),axis=1))
    return np.concatenate(pieces,axis=0)


def raster(tris,side,view,width,res):
    # Scan-convert each triangle to horizontal runs, then union the runs.
    col=0 if side in ('front','back') else 2
    sign=1 if side in ('front','right') else -1
    cx,gain,row=view[:3]
    wide=view[3] if len(view)>3 else gain
    x=(cx+sign*wide*tris[:,:,col])*(res/width)
    y=(row+gain*tris[:,:,1])*(res/width)
    order=np.argsort(y,axis=1)
    x0,x1,x2=np.take_along_axis(x,order,axis=1).T
    y0,y1,y2=np.take_along_axis(y,order,axis=1).T
    start=np.ceil(y0-.5).astype('i').clip(0,res)
    end=np.ceil(y2-.5).astype('i').clip(0,res)
    length=end-start
    i=np.repeat(np.arange(len(tris)),length)
    r=np.arange(len(i))-np.repeat(np.cumsum(length)-length,length)+start[i]
    sy=r+.5
    def at(ax,ay,bx,by):
        return ax[i]+(bx[i]-ax[i])*(sy-ay[i])/np.maximum(.00001,by[i]-ay[i])
    first=at(x0,y0,x2,y2)
    second=np.where(sy<y1[i],at(x0,y0,x1,y1),at(x1,y1,x2,y2))
    changes=np.zeros((res,res+1),'i')
    for edge,d in ((np.minimum(first,second),1),(np.maximum(first,second),-1)):
        col=np.ceil(edge-.5).astype('i').clip(0,res)
        np.add.at(changes,(r,col),d)
    return np.cumsum(changes[:,:-1],axis=1)>0


def mask(name):
    im=bpy.data.images.load(str(name),check_existing=True)
    w,h=im.size
    assert w==h,(w,h)
    a=np.empty((h,w,4),'f')
    im.pixels.foreach_get(a.ravel())
    a=a[::-1,:,:3]
    bg=np.median(a[:18,:18],axis=(0,1))
    primary=np.abs(a-bg).max(axis=2)>.135
    vote=sum(np.roll(primary,(x,y),axis=(0,1)).astype('i')
             for x in (-1,0,1) for y in (-1,0,1))
    return vote>=4


def panel(ref,mesh):
    data=np.zeros((*ref.shape,4),'f')
    data[:,:,:]=[.022,.025,.042,1]
    data[mesh&ref]=[.118,.143,.171,1]
    data[ref&~mesh]=[.032,.68,.94,1]
    data[mesh&~ref]=[1,.32,.034,1]
    boundary=mesh&~(np.roll(mesh,1,0)&np.roll(mesh,-1,0)&np.roll(mesh,1,1)&np.roll(mesh,-1,1))
    data[boundary]=[.884,.855,.826,1]
    return data


def audit(g,folder):
    tris=triangles(g)
    panels=[]
    scores={}
    for side in ('front','back','left','right'):
        ref=mask(ART/g.id/(side+'.png'))
        mesh=raster(tris,side,g.view[side],g.width,len(ref))
        left=(ref&~mesh).sum()
        right=(mesh&~ref).sum()
        scores[side]=dict(overlap=round(float((ref&mesh).sum()/(ref|mesh).sum()),4),
                          extra=round(float(right/ref.sum()),4),missing=round(float(left/ref.sum()),4))
        panels.append(panel(ref,mesh))
    sheet=np.concatenate([np.concatenate(panels[:2],axis=1),np.concatenate(panels[2:],axis=1)],axis=0)
    h,w=sheet.shape[:2]
    canvas=bpy.data.images.new('Silhouette QA',width=w,height=h,alpha=False,float_buffer=True)
    canvas.pixels.foreach_set(np.ascontiguousarray(sheet[::-1]).ravel())
    canvas.filepath_raw=str(folder/'silhouette.png')
    canvas.file_format='PNG'
    canvas.save()
    bpy.data.images.remove(canvas)
    print(g.id,'overlap in projection',*(f"{side} {val['overlap']:.1%}" for side,val in scores.items()),flush=True)
    return scores


if __name__=='__main__':
    for role in sys.argv[sys.argv.index('--')+1:]:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        g=importlib.import_module(role).make()
        folder=CACHE/g.id
        folder.mkdir(parents=True,exist_ok=True)
        report=audit(g,folder)
        (folder/'silhouette.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
