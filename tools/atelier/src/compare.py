"""Cross-check a real --qa --verify-cast run against the Blender controllers.

This reads runtime output only. No glTF library or Blender importer is shared
with the code that generates the expected frame and attachment positions.
"""
import importlib
import sys
import csv
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import animation
from forms import *


def compare(table):
    assert set(table)==set(ROSTER),('missing or unfamiliar roles',set(ROSTER)^set(table))
    total=clips=0
    for name in sorted(table):
        g=importlib.import_module(name).make()
        assert set(g.clips)==set(table[name])
        pos_peak=(0.,'',0,'')
        axis_peak=pos_peak
        tests=0
        for clip,keys in table[name].items():
            seconds,fn=g.clips[clip]
            last=round(seconds*30)
            samples={k for k,_ in keys}
            assert samples in ({(last*j+4)//8 for j in range(9)},set(range(last+1))),(name,clip,samples)
            for (k,duration),poses in keys.items():
                assert duration==round(seconds*30),(name,clip,duration,seconds)
                assert set(poses)==set(g.bones)|set(g.sockets),name
                sample=animation.Pose(g)
                fn(sample,k/duration)
                for joint,(location,up,forward) in poses.items():
                    if joint in g.sockets:
                        local,parent=g.sockets[joint]
                        rot,pt=sample.world(parent)
                        pt+=rot@(g.game(local)-sample.bind(parent))
                    else:
                        rot,pt=sample.world(joint)
                    dist=(pt-location).length*1000
                    error=max((rot@D-up).length,(rot@Z-forward).length)*180/pi
                    pos_peak=max(pos_peak,(dist,clip,k,joint))
                    axis_peak=max(axis_peak,(error,clip,k,joint))
                    tests+=1
        total+=tests
        clips+=len(g.clips)
        print(f'{name} {tests} checks | peak error {pos_peak[0]:.4f} mm {pos_peak[1:]} | {axis_peak[0]:.5f} deg {axis_peak[1:]}',flush=True)
        assert pos_peak[0]<.5 and axis_peak[0]<.05,(name,pos_peak,axis_peak)
    print(f'Passed {total:,} joint and socket checks across {clips} clips for {len(table)} characters.')


if __name__=='__main__':
    data={}
    with (ROOT/'bin'/'cast-poses.tsv').open(encoding='ascii') as f:
        for unit,clip,k,duration,joint,*values in csv.reader(f,delimiter='\t'):
            poses=data.setdefault(unit,{}).setdefault(clip,{}).setdefault((int(k),int(duration)),{})
            assert joint not in poses and len(values)==9
            poses[joint]=[V(tuple(map(float,values[j:j+3]))) for j in (0,3,6)]
    assert data
    compare(data)
