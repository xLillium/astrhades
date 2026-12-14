"""Report where the mesh stretches the most during an action.

Measure actual model edges along and across each patch in metres. Rank by
the absolute length change, with the original length and reference pixel
coordinates alongside. Rigid details should not move relative to one
another. Folds, tassels and loose skin can extend as part of the performance.
"""
import argparse
import sys
import importlib
import json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import animation
import clearance
from forms import *


class Stretch:
    def __init__(self,g):
        self.skin=clearance.Surfaces(g)
        self.skin.evaluate(animation.Pose(g))
        parts=[]
        start=0
        self.labels=[]
        for group,pieces in g.groups.items():
            for n,strip in enumerate(pieces):
                a=np.arange(len(strip.weights),dtype='i').reshape(strip.points.shape[:2])+start
                start+=a.size
                if all(j==strip.weights[0] for j in strip.weights) and isinstance(strip.weights[0],str):continue
                horizontal=np.stack((a,np.roll(a,-1,axis=1)),axis=2).reshape(-1,2)
                b=np.roll(a,-1,axis=0)
                vertical=np.stack((a if strip.loop else a[:-1],b if strip.loop else b[:-1]),axis=2).reshape(-1,2)
                self.labels.extend([group+'-'+str(n)]*(len(horizontal)+len(vertical)))
                parts.extend([horizontal,vertical])
        self.labels=np.asarray(self.labels)
        if not parts:return
        self.pairs=np.concatenate(parts,axis=0)
        self.rest=self.lengths()
        self.v=self.skin.vertices.copy()

    def lengths(self):
        v=self.skin.vertices
        d=v[self.pairs[:,0]]-v[self.pairs[:,1]]
        return np.sqrt(np.einsum('ij,ij->i',d,d))

    def measure(self,g,name,frames,bake,stride):
        if not len(self.labels):return {}
        worst=self.rest.copy()
        when=np.zeros(len(worst),dtype='i')
        for k in range(0,frames+1,stride):
            pose=animation.Pose(g)
            bake(pose,k/frames)
            self.skin.evaluate(pose)
            val=self.lengths()
            hit=np.abs(val-self.rest)>np.abs(worst-self.rest)
            np.copyto(worst,val,where=hit)
            when[hit]=k
        change=np.abs(worst-self.rest)
        order=np.argsort(-change)
        entries={}
        for i in order:
            if change[i]<.006:break
            patch=self.labels[i]
            if patch in entries:continue
            u,v=self.pairs[i]
            center=(self.v[u]+self.v[v])*.5/g.scale
            entries[str(patch)]={'frame':int(when[i]),'rest_mm':round(1000*float(self.rest[i]),2),
                                 'posed_mm':round(1000*float(worst[i]),2),
                                 'x':round(float(center[0]),2),'row':round(g.floor-float(center[1]),2),
                                 'z':round(float(center[2]),2)}
        return entries


def audit(g,stride=1,only=None,top=3):
    surface=Stretch(g)
    report={}
    for name,(seconds,bake) in g.clips.items():
        if only and name!=only:continue
        row=surface.measure(g,name,round(seconds*30),bake,stride)
        report[name]=row
        print(g.id,name,*[f"{group} {data['rest_mm']:.0f} -> {data['posed_mm']:.0f} mm @ {data['frame']}"
             for group,data in list(row.items())[:top]],flush=True)
    return report


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('roles',nargs='+')
    parser.add_argument('--clip')
    parser.add_argument('--stride',type=int,default=1)
    parser.add_argument('--top',type=int,default=3)
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    for name in args.roles:
        g=importlib.import_module(name).make()
        data=audit(g,args.stride,args.clip,args.top)
        folder=CACHE/name
        folder.mkdir(parents=True,exist_ok=True)
        (folder/'strain.json').write_text(json.dumps(data,indent=2)+'\n',encoding='utf-8')
