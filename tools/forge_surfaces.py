"""Bake UV-aligned material channels for the temple. No source textures required."""
from pathlib import Path
import math
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as nd

out = Path(__file__).resolve().parents[1] / 'assets' / 'surface'
out.mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(744)
pi = np.pi

def sat(x):
    return np.clip(x, 0, 1)

def noise(n, count, order=3):
    src = rng.standard_normal((count,count), dtype=np.float32)
    return nd.zoom(src, n/count, order=order, mode="grid-wrap", grid_mode=True)

def fractal(n, count=3, fall=.52, levels=7):
    return sum(noise(n, count*2**i)*fall**i for i in range(levels))

def save(name, value):
    Image.fromarray(np.uint8(np.clip(value,0,255))).save(out / (name+'.png'), compress_level=4)

def normal(name, h, strength):
    x,y=[-strength*(np.roll(h,-1,a)-np.roll(h,1,a)) for a in (1,0)]
    d=127.5 / np.sqrt(1+x*x+y*y)
    save(name, np.stack((127.5+x*d,127.5+y*d,127.5+d),axis=-1))

def mix(a,b,x):
    return a+(b-a)*x[...,None]

def polar(x,y,r,a):
    return (x+math.sin(a)*r,y-math.cos(a)*r)

def emblem(draw, cx, cy, r, color, void, wings=True):
    # Sunburst, cut feathers and a narrow, four-point pupil.
    def disk(s,fill):
        draw.ellipse((cx-s*r,cy-s*r,cx+s*r,cy+s*r),fill=fill)
    def pt(x,y):
        return cx+x*r,cy+y*r
    if wings:
        for sign in (-1,1):
            for i in range(6):
                b=i*.19-.53
                top=3.12-.29*i
                outline=[(1.02,b*1.1),(top*.76,b-.12),(top,b-.44+i*.028),
                         (top-.38,b-.04),(top*.71,b+.063),(1.05,b*1.1+.14)]
                draw.polygon([pt(sign*x,y) for x,y in outline], fill=color)
    for i in range(24):
        a=pi*i/12
        if wings and abs(math.cos(a))<.5:
            continue
        length=1.48 if i%6==0 else (1.22 if i%2==0 else 1.08)
        draw.polygon([polar(cx,cy,s*r,a+d) for s,d in ((.97,-.105),(length,0),(.97,.105))],fill=color)
    for s,c in ((.913,color),(.83,void),(.77,color),(.74,void)):
        disk(s,c)
    for s,c in ((1,color),(.72,void)):
        draw.polygon([pt(x*s,y*s) for x,y in ((-.86,0),(-.42,-.237),(0,-.335),(.42,-.237),
                    (.86,0),(.42,.237),(0,.335),(-.42,.237))],fill=c)
    draw.polygon([pt(0,-.74),pt(.235,0),pt(0,.74),pt(-.235,0)],fill=color)
    draw.polygon([pt(0,-.36),pt(.083,0),pt(0,.36),pt(-.083,0)],fill=void)

def marble():
    n=768
    f=fractal(n,4,.58)
    vein=sat(1-np.abs(fractal(n,3,.54))**.62*1.8)
    fine=noise(n,340,1)
    cuts=sat((noise(n,42,1)+.52*fine-1.6)*2)
    h=.5+.019*f+.045*vein+.006*fine-.04*cuts
    normal('relief',h,2.4)
    a=220+13*f+25*vein+5*fine-23*cuts
    save('marble',np.stack((a,a,a*1.025),axis=-1))

def court():
    n=2048
    u=np.linspace(-12,12,n,endpoint=False,dtype=np.float32)
    x,y=np.meshgrid(u,u)
    a=np.arctan2(y,x)
    r=np.hypot(x,y)
    f=fractal(n,12,.62)
    wear=fractal(n,42,.61,6)
    grit=noise(n,813,1)
    scratches=sat((np.abs(noise(n,38,1)+.13*wear)-1.8)*1.7)
    jag=.015*wear+.008*grit+.035*scratches
    # Cut flagstones on the diagonal, with circular voussoirs around the dais.
    xx=(x+y)/2.2
    yy=(x-y)/2.2
    tx,ty=np.floor(xx),np.floor(yy)
    tile=rng.random((64,64),dtype=np.float32)[np.int32(tx),np.int32(ty)]
    e1=(.5-np.abs(xx%1-.5))*1.56
    e2=(.5-np.abs(yy%1-.5))*1.56
    joint=np.minimum(e1,e2)
    radial=(r>4.22)&(r<5.11)
    arc=a*40/(2*pi)
    joint=np.where(radial,(.5-np.abs(arc%1-.5))*.76,joint)
    tile=np.where(radial,rng.random(64,dtype=np.float32)[np.int32(np.floor(arc))]*.7,tile)
    for radius in (4.22,5.11):
        joint=np.minimum(joint,np.abs(r-radius))
    edge=joint+jag
    mortar=sat((.022-edge)*88)
    rim=sat(1-np.abs(edge-.038)*32)
    groove=sat((.095-edge)*13)
    # Irregular chisel marks and hairline fractures.
    fissure=sat(1.06-np.abs(fractal(n,7,.46,7))*36)*sat(wear*.72+.46)
    vein=sat(1-np.abs(fractal(n,11,.5))**.41*1.18)*sat(f*.5+.7)
    depth=.41+.088*tile+.027*f+.011*wear+.004*grit-.27*mortar-.12*groove-.035*fissure
    shade=81+19*(tile-.5)+4*f+1.7*wear+grit*2.7+24*vein-29*fissure-12*scratches
    shade+=-13*radial+14*rim-14*groove-32*mortar
    shade*=1-.29*sat((r-5.45)*.26)
    base=np.stack((shade*.87+4*tile,shade*.935,shade*1.135+4),axis=-1)
    # Ink-like engraved goldwork, drawn in world units.
    mask=Image.new("L",(n,n),0)
    d=ImageDraw.Draw(mask)
    px=n/24
    center=n/2
    def uv(p):
        return (round(center+p[0]*px),round(center+p[1]*px))
    def path(points, c=220, width=.024):
        d.line([uv(p) for p in points],fill=c,width=max(1,round(width*px)),joint="curve")
    def poly(points,c=220):
        d.polygon([uv(p) for p in points],fill=c)
    def arc_line(r,start=0,end=2*pi,w=.024,c=220):
        steps=int((end-start)*r*36)+2
        path([polar(0,0,r,t) for t in np.linspace(start,end,steps)],c,w)
    def axis(t,u,v):
        return (math.sin(t)*u+math.cos(t)*v,-math.cos(t)*u+math.sin(t)*v)
    for rad,w,c in ((1.85,.022,105),(3.06,.023,115),(3.90,.032,166),(4.1,.046,210),
                    (4.31,.03,181),(5.01,.026,184),(5.21,.044,200),(5.32,.014,128)):
        arc_line(rad,w=w,c=c)
    for i in range(40):
        t=(i+.5)*pi/20
        poly([axis(t,r,u) for r,u in ((4.44,0),(4.68,.176),(4.9,0),(4.68,-.176))],152)
        poly([axis(t,r,u) for r,u in ((4.51,0),(4.68,.12),(4.83,0),(4.68,-.12))],0)
        poly([axis(t,r,u) for r,u in ((4.58,0),(4.68,.065),(4.77,0),(4.68,-.065))],206)
        for s in (-1,1):
            path([axis(t,r,u*s) for r,u in ((4.91,.182),(4.91,.288),(4.46,.288),(4.46,.182),(4.67,.24),(4.91,.182))],138,.024)
    for i in range(120):
        t=i*pi/60
        path([axis(t,4.0,0),axis(t,4.07 if i%5==0 else 4.04,0)],201,.026)
    for i in range(8):
        t=pi*i/4
        poly([axis(t,r,u) for r,u in ((5.22,-.205),(5.22,.205),(5.87,0))],180)
        poly([axis(t,r,u) for r,u in ((5.22,-.136),(5.22,.136),(5.71,0))],0)
        poly([axis(t,r,u) for r,u in ((3.87,0),(3.51,.092),(3.15,0),(3.51,-.092))],172)
    # Two laurel boughs follow the sun.
    for sign in (-1,1):
        for i in range(22):
            a0=pi-.11-i*.127
            for side in (-1,1):
                poly([polar(0,0,r,sign*(a0+k)) for r,k in
                      ((3.48,0),(3.48+side*.178,-.036),(3.48+side*.32,-.128),
                       (3.48+side*.132,-.105),(3.48,-.024))],171 if i%2 else 148)
            arc_line(3.48,min(sign*a0,sign*(a0-.125)),max(sign*a0,sign*(a0-.125)),.018,163)
    emblem(d,center,center,px*.952,203,0)
    for s in (-1,1):
        poly([(0,s*2.98),(.19,s*1.97),(0,s*1.52),(-.19,s*1.97)],170)
        poly([(0,s*2.53),(.09,s*1.95),(0,s*1.74),(-.09,s*1.95)],0)
    gold=np.asarray(mask,dtype=np.float32)/255
    indented=nd.maximum_filter(gold,5)
    base*=1-.48*indented[...,None]
    gild=np.stack((198+wear*13,158+wear*12,89+wear*10),axis=-1)
    strength=gold*sat(.89+.145*wear+.14*grit)*(1-mortar*.92)
    base=mix(base,gild,strength)
    depth+=-.057*indented+.085*strength
    save('court',base)
    normal('court_n',depth,1.3)

def molten():
    n=1024
    warp=fractal(n,5,.5,6)
    v,u=np.meshgrid(np.arange(n,dtype='f'),np.arange(n,dtype='f'))
    uv=[u+warp*32,v+fractal(n,4,.49,6)*41]
    flow=nd.map_coordinates(fractal(n,8,.56,7),uv,order=1,mode='grid-wrap')
    f=flow*.8+.28*warp+noise(n,90,1)*.14
    fiss=sat((.21-np.abs(f)) * 5)
    t=sat((f+1.06)*.51)
    t=sat(t+.445*fiss+.07*noise(n,138,1))
    crust=sat((warp*.38-flow-1.11)*2.65)
    t=sat(t*(1-.82*crust))
    save('current',np.stack((42+196*t**.73,6+126*t**2.9,15+13*t**4),axis=-1))
    t=sat((.43-np.abs(f+.34))*2.5)*sat(warp*.52+.48)
    h=sat(.3*t+sat(t-.56)*1.57)
    save('scoria',np.stack((231*h**.8,173*h**1.9,41*h**3,250*sat(h*3)),axis=-1))

def veil():
    # Tileable, translucent smoke for the cooler edges of the lava channels.
    n=512
    wave=fractal(n,5,.57,6)
    cloud=fractal(n,4,.56,6)
    v,u=np.meshgrid(np.arange(n,dtype='f'),np.arange(n,dtype='f'))
    projected=nd.map_coordinates(cloud,[u+25*wave,v+32*fractal(n,5,.54,5)],order=1,mode='grid-wrap')
    a=sat(.49+projected*.294)
    save('veil',np.stack((111+95*a,107+84*a,128+91*a,140*a**1.51),axis=-1))

def textile():
    n=1024
    m=Image.new('RGB',(n,n),(162,15,37))
    d=ImageDraw.Draw(m)
    c=(236,172,78)
    v=(139,15,35)
    for u in (62,101,928,965):
        d.line([u,0,u,n],c,width=9 if u in (62,965) else 4)
    for s in (-1,1):
        def p(x,y):return (512+x*s,y)
        d.polygon([p(360,204),p(290,130),p(0,258),p(0,283),p(292,151)],c)
        for u in (341,374):
            d.line([p(u,0),p(u,167)],c,3)
        d.line([p(280,594),p(280,787),p(0,931)],c,5)
        for i in range(6):
            d.polygon([p(189-i*26,611+i*13),p(212-i*26,598+i*13),p(212-i*26,697+i*26)],c)
    d.polygon([(512,336),(567,500),(512,855),(457,500)],c)
    d.polygon([(512,364),(552,500),(512,740),(472,500)],v)
    emblem(d,512,470,113,c,v)
    f=fractal(n,6,.58)
    save('votive',np.asarray(m)*(1+.07*f[...,None]))
    m=Image.new('RGB',(n,n),(34,31,53))
    d=ImageDraw.Draw(m)
    c=(179,112,52)
    v=(41,30,51)
    for i in range(0,n,128):
        d.line((i,0,i,n),(12,13,28),12)
        d.line((i+7,0,i+7,n),(94,66,55),4)
    for u in (12,29,60,106):
        d.rectangle((u,u,n-u,n-u),outline=c,width=6)
    for a in range(0,360,10):
        t=a*pi/180
        d.line([polar(512,535,230,t),polar(512,535,392 if a%20==0 else 283,t)],c,3)
    for s in (-1,1):
        for i in range(65,1024,73):
            x=512+435*s
            d.polygon([(x,i-21),(x+18,i),(x,i+21),(x-18,i)],c)
    for r in (192,216,310,321,389):
        d.ellipse((512-r,535-r,512+r,535+r),outline=c,width=6)
    emblem(d,512,535,165,(225,154,64),v,False)
    save('portal',np.asarray(m)*(1+.095*f[...,None]))

if __name__ == '__main__':
    marble()
    court()
    molten()
    textile()
    veil()
