"""Inspect animated costume clearance between any two sets of modeled parts.

Use the same CPU skinning as clearance.py. The optional --new flag ignores
surface strip pairs which already touch by design at bind, such as a
gold cuff on the forearm. Indices identify the strips within each part.
"""
import argparse
import importlib
import re
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import animation
from clearance import Surfaces
from forms import *


def audit(g,first,second,only=None,stride=1,skip=False):
    data=Surfaces(g)
    names=data.parts
    ids=defaultdict(int)
    local=[]
    for n in names:
        local.append(ids[n])
        ids[n]+=1
    def select(pattern):
        expr=re.compile(pattern,re.I)
        result=np.flatnonzero([bool(expr.fullmatch(x)) for x in names])
        if not len(result):raise ValueError((pattern,'no matches',list(ids)))
        return result

    a,b=select(first),select(second)
    def hits(ignore):
        low,high=data.low,data.high
        bounds=(low[a]<high[b].max(axis=0))&(high[a]>low[b].min(axis=0))
        found=set()
        for i in a[bounds.all(axis=1)]:
            overlap=((low[i]<high[b])&(high[i]>low[b])).all(axis=1)
            for j in b[overlap]:
                pair=(min(i,j),max(i,j))
                if i==j or pair in found or pair in ignore:continue
                found.add(pair)
                count=len(data.surface(i).overlap(data.surface(j)))
                if count:yield pair,count
    data.evaluate(animation.Pose(g))
    ignore={pair for pair,_ in hits(())} if skip else set()
    print(g.id,len(a),'x',len(b),'strips,',len(ignore),'excluded at bind')
    for name,(duration,clip) in g.clips.items():
        if only and not re.fullmatch(only,name,re.I):continue
        n=round(duration*30)
        flagged=defaultdict(list)
        for k in sorted(set(range(0,n+1,stride))|{n//2,n}):
            p=animation.Pose(g)
            clip(p,k/n)
            data.evaluate(p)
            top={}
            for (i,j),pairs in hits(ignore):
                key=names[i],names[j]
                top[key]=max(top.get(key,(0,)),(pairs,local[i],local[j]))
            for key,contact in top.items():flagged[key].append((*contact,k))
        if not flagged:
            print(name,'clear')
        for (u,v),rows in sorted(flagged.items()):
            num,i,j,k=max(rows)
            print(f'{name} {u}[{i}] / {v}[{j}] peak {num} at {k/n:.3f}, {len(rows)} keys {rows[0][-1]/n:.3f} through {rows[-1][-1]/n:.3f}',flush=True)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('role')
    parser.add_argument('first')
    parser.add_argument('second')
    parser.add_argument('--clip')
    parser.add_argument('--step',type=int,default=1)
    parser.add_argument('--new',action='store_true')
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    audit(importlib.import_module(args.role).make(),args.first,args.second,args.clip,args.step,args.new)
