"""CPU pose fitting pass for the hand-authored cast.

Evaluate the actual weighted surfaces. Find floor contacts and flag any
intersection of a glove or finger with the opposite hand, head or costume.
The per-action report points to the exact frame to review in Blender. It is
a diagnostic, as a gesture can intentionally touch part of a costume.
"""
import argparse
import importlib
import json
import sys
from pathlib import Path
from mathutils.bvhtree import BVHTree
sys.path.insert(0,str(Path(__file__).resolve().parent))
import animation
from forms import *


class Surfaces:
    def __init__(self,g):
        self.g=g
        self.names=list(g.bones)
        self.index={name:i for i,name in enumerate(self.names)}
        self.rest=[g.game(g.bones[name][0]) for name in self.names]
        self.parent=[self.index.get(g.bones[name][1],-1) for name in self.names]
        self.parts=[]
        self.first=[]
        self.mask=[]
        self.faces=[]
        points=[]
        total=0
        influences=defaultdict(list)
        categories={}
        for i,name in enumerate(self.names):
            parent=g.bones[name][1]
            role=categories.get(parent,0)
            if name in ('Palm0','Palm1'):role=1+int(name[-1])
            elif name.startswith(('Arm','Elbow')):role=3
            categories[name]=role
        for group,pieces in g.groups.items():
            for strip in pieces:
                self.parts.append(group)
                self.first.append(total)
                points.append(strip.points.reshape(-1,3))
                count=defaultdict(float)
                for k,wt in enumerate(strip.weights):
                    for joint,w in ({wt:1.} if isinstance(wt,str) else wt).items():
                        if w<=0:continue
                        count[categories[joint]]+=w
                        influences[self.index[joint]].append((total+k,w))
                self.mask.append(max(count,key=count.get))
                rows,cols=strip.points.shape[:2]
                facets=[]
                for j in range(rows if strip.loop else rows-1):
                    a=j*cols
                    b=((j+1)%rows)*cols
                    for i in range(cols):
                        t=(i+1)%cols
                        facets.append((a+i,a+t,b+t))
                        facets.append((a+i,b+t,b+i))
                if not strip.loop:
                    for m in (0,(rows-1)*cols):
                        if strip.lining:
                            for i in range(cols//2-1):
                                a=m+i
                                b=m+cols-1-i
                                facets.extend([(a,a+1,b-1),(a,b-1,b)])
                        else:
                            facets.extend((m,m+i,m+i+1) for i in range(1,cols-1))
                self.faces.append(facets)
                total+=len(strip.weights)
        self.first=np.array(self.first,dtype=np.int32)
        self.last=np.append(self.first[1:],total)
        self.mask=np.array(self.mask,dtype=np.int8)
        self.hand=[np.flatnonzero(self.mask==i) for i in (1,2)]
        base=np.concatenate(points)*np.array([1,-1,1])*g.scale+[0,g.floor*g.scale,0]
        self.source=[]
        self.vertices=np.empty_like(base,dtype=np.float32)
        for i,arr in influences.items():
            idx,w=np.array(arr).T
            idx=idx.astype(np.int32)
            local=base[idx]-self.rest[i]
            self.source.append((i,idx,local.astype(np.float32),w[:,None].astype(np.float32)))

    def evaluate(self,pose):
        transforms=[]
        for i,name in enumerate(self.names):
            q,d=pose.local.get(name,(animation.IDENTITY,O))
            p=self.parent[i]
            if p==-1:transforms.append((q,self.rest[i]+d))
            else:
                r,o=transforms[p]
                transforms.append((r@q,o+r@(self.rest[i]-self.rest[p]+d)))
        v=self.vertices
        v.fill(0)
        for i,idx,local,w in self.source:
            r,o=transforms[i]
            v[idx]+=(local@np.asarray(r.to_matrix(),dtype='f').T+np.asarray(o,dtype='f'))*w
        assert np.isfinite(v).all()
        self.low=np.minimum.reduceat(v,self.first,axis=0)
        self.high=np.maximum.reduceat(v,self.first,axis=0)
        self.volumes={}

    def surface(self,i):
        if i not in self.volumes:
            v=self.vertices[self.first[i]:self.last[i]]
            self.volumes[i]=BVHTree.FromPolygons(v.tolist(),self.faces[i],all_triangles=True)
        return self.volumes[i]

    def overlap(self):
        for side,hand in enumerate(self.hand):
            if not len(hand):continue
            low=self.low[hand].min(axis=0)
            high=self.high[hand].max(axis=0)
            candidates=(self.mask==0)|((side==0)&(self.mask==2))
            candidates&=np.all((self.low<high)&(self.high>low),axis=1)
            for i in np.flatnonzero(candidates):
                contact=(self.low[hand]<self.high[i])&(self.high[hand]>self.low[i])
                for j in hand[contact.all(axis=1)]:
                    pairs=self.surface(i).overlap(self.surface(j))
                    if pairs:yield self.parts[j]+str(side)+'/'+self.parts[i],len(pairs)


def audit(g,stride=1,only=None):
    skin=Surfaces(g)
    results={}
    for name,(seconds,bake) in g.clips.items():
        if only and name!=only:continue
        count=round(seconds*30)
        low=(1000,'',0)
        high=(-1000,'',0)
        floating=(-1000,0)
        highlights={}
        touched=defaultdict(list)
        for k in sorted(set(range(0,count+1,stride))|{count//2,count}):
            p=animation.Pose(g)
            bake(p,k/count)
            skin.evaluate(p)
            a=skin.low[:,1].argmin()
            b=skin.high[:,1].argmax()
            low=min(low,(float(skin.low[a,1]),skin.parts[a],k))
            high=max(high,(float(skin.high[b,1]),skin.parts[b],k))
            floating=max(floating,(float(skin.low[a,1]),k))
            hits=defaultdict(int)
            for label,n in skin.overlap():hits[label]+=n
            for label,n in hits.items():
                highlights[label]=max(highlights.get(label,(0,0)),(int(n),k))
                touched[label].append(k)
        extremes=lambda hit:[round(hit[0],4),*hit[1:]]
        metrics={'floor':extremes(low),'peak':extremes(high),'gap':extremes(floating),
                 'intersections':{key:{'maxPairs':n,'key':k,'frames':touched[key]} for key,(n,k) in highlights.items()}}
        results[name]=metrics
        print(g.id,name,'lowest',*metrics['floor'],'gap',*metrics['gap'],'highest',*metrics['peak'],highlights,flush=True)
    return results


if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('roles',nargs='+')
    args.add_argument('--step',type=int,default=1)
    args.add_argument('--clip')
    params=args.parse_args(sys.argv[sys.argv.index('--')+1:])
    for name in params.roles:
        result=audit(importlib.import_module(name).make(),params.step,params.clip)
        directory=CACHE/name
        directory.mkdir(parents=True,exist_ok=True)
        if not params.clip:
            (directory/'clearance.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
