"""Layered clumps with a swept surface part and finer tangent streaks."""
from forms import *


def silk(root,high,*,density=1,period=6,amount=.516):
    # Striae run along the shaft. Keep ridges coherent over a bend and
    # graduate the root and trailing tip to the deeper pigment.
    def pigment(p,n,u,v,c):
        theta=tau*u
        drift=np.sin(theta*3.1+v*5)*.167+.344*np.sin(5.37*v-6*u)
        wave=theta*period+drift+1.31
        wide=.81+.271*np.cos(theta*4+v*3.21)+.126*np.cos(theta*7-v*2.39)
        strokes=.109*np.cos(wave)+.066*np.cos(wave*2.11+.18*np.sin(v*5.2))
        edge=np.maximum(.0,np.cos(wave*1.1-.12))**7
        fade=(.53+.47*np.maximum(0,np.sin(v*pi))**.558)*(.771+.229*v)
        strength=wide*fade+strokes+.093*edge
        m=c[:,:,0]*.526+c[:,:,1]*.429+c[:,:,2]*.214
        flicker=np.clip((m-.18)*1.17,-.206,.468)
        f=np.clip((.547+flicker*amount)*strength-.091,0,1.08)
        return np.array(root)+(np.array(high)-np.array(root))*f[...,None]
    return Paint('hair','portrait',.943,density,1.06,filter=pigment,detail=1.36)


def tuft(g,points,width,brush,*,wt=None,part=0,tilt=0,up=Z,edge=None,n=9,r=9,depth=.68):
    """Asymmetric lock with a convex side and one shallow parting."""
    def shape(x,z,t,a):
        flute=1-.291*exp(-((x-part+.087*sin(t*4))/.146)**2)
        return x*(1+.147*z),z*flute*(1+.141*cos(3*a-.07))+.115*sin(a*5)
    pts=list(map(V,points))
    w=width
    g.sweep(pts,[.465*w,.897*w,w,.91*w,.694*w,.312*w,.031],
            brush,[.512*w*depth,.939*w*depth,w*depth,.711*w*depth,.292*w*depth,.034],
            n=n,r=r,up=up,twist=tilt,shape=shape,wt=wt)
    if edge:
        vec=V(up).normalized()*w*depth
        g.line([path(pts,t)+vec*lerpkeys([.528,.883,.998,.786,.382,.027],t) for t in (0,.221,.374,.55,.74,.92)],
               [.23,.779,.884,.617,.041],edge,n=4,wt=wt)
