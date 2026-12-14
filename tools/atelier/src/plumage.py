"""Layered flight feathers. A flight is guided by a spar and the ends of the
primary feathers from the design. Both faces have a row of smaller coverts.
The leading ridge, shaft and curved, notched vanes hold their shape in profile.
"""
from forms import *


def vane(sw,accent,split,amount=1.,density=.97):
    # The outer few centimetres of alternate pinions are dipped in metal.
    # Bent strokes fan away from the raised rachis on both surfaces.
    def pigments(p,n,u,v,c):
        ridge=np.abs(np.sin(u*tau))
        along=1.-v+.149*ridge
        light=.078*np.sin(along*201+np.sin(17*ridge))+.052*np.cos(along*118.7)
        streaks=1.+light+.053*np.sin(61.6*along+.314)
        luma=c.mean(axis=2)
        value=np.clip(luma,.071,.296)*streaks
        cold=np.array(sw)*(.561+.54*np.clip(value/.242,0,1.311))[...,None]
        brightness=np.clip(.69+.69*value+.829*light,0.,1.26)
        copper=brightness[...,None]*np.array(accent)
        shaft=np.clip((.056-ridge)*29.61,.0,1.)*np.clip((.91-v)*10,0,1)
        tip=np.clip((v-split-.021*np.cos(ridge*10)-.059*ridge)*78,.0,1.)
        k=np.maximum(shaft*.773,tip)*amount
        return cold+(copper-cold)*k[...,None]
    return Paint('fur','fb',.966,density,1.221,filter=pigments,detail=1.21)


def flight(g,curve,span,paint,weight,*,notch=.7,quill='brass',rich=True,twist=.0):
    # A quill is asymmetric. The trailing edge is the broader of the two.
    # Cut a shallow notch in the individual vanes away from the shaft.
    controls=list(map(V,curve))
    def roll(x,z,t,a):
        back=1.046-.167*x
        tip=1.-notch*max(0.,1.-abs(t-.8)*14)*max(0.,x)
        return x*back*tip,z*(.47+.61*(1-abs(x))**1.61)+.31*x-.421*x*x
    count=10 if rich else 7
    g.sweep(controls,[.26*span,.734*span,.969*span,span,span*.963,span*.903,span*.702,.397],
            paint,[2.46,4.51,4.79,4.,2.79,1.39,.24],
            shape=roll,twist=twist,n=8 if rich else 6,r=count,wt=weight)
    if rich and quill:
        pts=[path(controls,w)+Z*lerpkeys([3.11,4.99,4.73,3.8,2.1],w) for w in (.087,.25,.42,.6,.77,.897)]
        g.line(pts,[1.34,1.17,.758,.179],quill,n=4,wt=weight)


def guard(g,pts,w,paint,weight,*,r=5,twist=0,n=6,rank=1):
    def camber(x,z,t,a):return x*(1-.131*x),z*(1-.533*abs(x))-.346*x*x+.195*x
    g.sweep(pts,[w*.338,w*.837,w,w*.871,w*.591,.14],paint,
            [w*.29,w*.386,w*.438*rank,w*.241,.111],n=n,r=r,twist=twist,shape=camber,wt=weight)
