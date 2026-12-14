"""Audit at the bake rate. Run standalone or alongside the final export."""
import sys
import importlib
import json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import animation
from forms import *


def audit(g,verbose=False):
    report={}
    for clip,(seconds,fn) in g.clips.items():
        count=round(seconds*30)
        previous=initial=None
        peak=(0.,'',0)
        speed=(0.,'',0)
        loop=clip in ('Idle','Move','Guard')
        gap=1e6
        touch=1e6
        for k in range(count+1):
            pose=animation.Pose(g)
            fn(pose,k/count)
            joints={}
            for name,(pt,parent,_) in g.bones.items():
                q,delta=pose.local.get(name,(animation.IDENTITY,O))
                qa,pa=joints[parent][1:] if parent else (animation.IDENTITY,O)
                pos=pa+qa@(pose.bind(name)-pose.bind(parent)+delta)
                joints[name]=(q,qa@q,pos)
                if previous:
                    delta=q.rotation_difference(previous[name][0]).angle
                    peak=max(peak,(min(delta,tau-delta)*180/pi,name,k))
                    speed=max(speed,((pos-previous[name][-1]).length*30,name,k))
            if k==0:initial=joints
            if 'Palm0' in joints:
                gap=min(gap,(joints['Palm0'][-1]-joints['Palm1'][-1]).length)
                touch=min(touch,min((joints[x][-1]-joints['Head'][-1]).length for x in ('Palm0','Palm1')))
            previous=joints
        seam=max((initial[n][-1]-previous[n][-1]).length for n in joints)
        angular=0
        if loop:
            # Comparing positions alone misses a roll at the end of a
            # chain. Compare axes too, allowing opposite quaternion signs.
            for joint in joints:
                delta=initial[joint][1].rotation_difference(previous[joint][1])
                angular=max(angular,atan2(V((delta.x,delta.y,delta.z)).length,abs(delta.w))*360/pi)
        result={'seconds':count/30,'frames':count+1,'maxAngle':round(peak[0],3),
                'bone':peak[1],'key':peak[2],'fastest':round(speed[0],3),'endpoint':speed[1]}
        if gap<1e6:result.update(wristGap=round(gap,3),wristHead=round(touch,3))
        if loop:result.update(seamMm=round(1000*seam,4),seamDegrees=round(angular,4))
        if verbose:print(clip,result,flush=True)
        assert peak[0]<46 and (not loop or (seam<.0005 and angular<.05)),(g.id,clip,result)
        report[clip]=result
    return report


if __name__=='__main__':
    for name in sys.argv[sys.argv.index('--')+1:]:
        g=importlib.import_module(name).make()
        print('Checking',g.id)
        report=audit(g,True)
        folder=CACHE/name
        folder.mkdir(exist_ok=True,parents=True)
        (folder/'timing.json').write_text(json.dumps(report,indent=2)+'\n')
