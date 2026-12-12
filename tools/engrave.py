"""Vector-like geometric masks used by the interface. All sizes in design units."""
from pathlib import Path
import math
import random
import numpy as np
from PIL import Image, ImageDraw

out = Path(__file__).resolve().parents[1] / 'assets' / 'art'
out.mkdir(parents=True, exist_ok=True)
rng = random.Random(19942)
g='#f9cd7e'
p='#ffe9aa'
l='#b26d37'
k='#100f1a'
def write(name,canvas):
    canvas.save(out / (name+'.png'))

def button():
    canvas=Image.new('RGBA',(1160,174))
    draw=ImageDraw.Draw(canvas)
    # A tapered tab of crimson silk. Points are retained by a rough ink stroke.
    draw.polygon([(32,88),(156,26),(1007,26),(1128,88),(1007,149),(156,149)],k)
    draw.polygon([(64,88),(174,32),(986,32),(1096,88),(986,143),(174,143)],'#8a1627')
    for i in range(110):
        u=i/109
        y=33+i
        h=abs(u-.5)*201
        x=68+h+rng.uniform(-23,12)
        x1=1092-h+rng.uniform(-11,21)
        ink=int(172+8*rng.uniform(-1,1)-46*u)
        draw.line((x,y,x1,y),(ink,18,33,255),1)
    for i in range(140):
        x=rng.choice((1,-1))*rng.randint(260,524)+580
        y=rng.randint(35,137)
        draw.line((x,y,x+rng.randint(-38,45),y-rng.randint(0,4)),rng.choice(('#8d1c28','#b12b27','#701323')),rng.randint(1,3))
    for sign in (-1,1):
        for v in (-1,1):
            t=lambda x,y:(580+x*sign,87+v*y)
            draw.polygon([t(0,61),t(404,64),t(539,0),t(407,58)],g)
            draw.polygon([t(245,73),t(433,73),t(500,36),t(432,69)],l)
            draw.polygon([t(442,22),t(509,0),t(442,2),t(390,0)],'#d1944d')
            draw.polygon([t(530,3),t(565,0),t(543,9)],p)
    for x in (136,1024):
        draw.polygon([(x-26,87),(x,58),(x+26,87),(x,116)],p)
        draw.polygon([(x-19,87),(x,66),(x+19,87),(x,108)],k)
        draw.polygon([(x-12,87),(x,73),(x+12,87),(x,101)],g)
    write('selection',canvas)

def bar():
    canvas=Image.new('RGBA',(984,156))
    d=ImageDraw.Draw(canvas)
    for color,a,b,c in [(k,14,930,980),(l,20,926,971),(g,25,923,966),(k,31,918,957)]:
        d.polygon([(4,a),(b,a),(c,78),(b,156-a),(4,156-a)],color)
    d.polygon([(4,37),(913,37),(944,78),(913,119),(4,119)],'#401625')
    for x in (60,87,900,930):
        d.line((x,21,x+33,78,x,135),g,5)
    d.polygon([(595,14),(824,3),(899,15),(825,10)],g)
    d.polygon([(490,142),(828,153),(901,142),(824,148)],l)
    d.polygon([(903,78),(933,47),(967,78),(933,109)],l)
    d.polygon([(910,78),(933,52),(956,78),(933,104)],p)
    d.polygon([(916,78),(933,58),(950,78),(933,98)],'#790d22')
    d.polygon([(916,78),(933,58),(950,78),(929,85)],'#ff4642')
    write('health',canvas)

def skill(name,c):
    m=Image.new('RGBA',(280,280))
    d=ImageDraw.Draw(m)
    for radius,color in [(138,k),(126,l),(122,p),(117,k),(107,'#262437'),(98,'#0c1020')]:
        d.polygon([(140-radius,140),(140,140-radius),(140+radius,140),(140,140+radius)],color)
    for s in (-1,1):
        for z in (-1,1):
            d.line([(140+s*108,140+z*28),(140+s*87,140+z*63),(140+s*29,140+z*108)],g,4)
    if name=='dash':
        for i in range(4):
            x=59+i*16
            y=121+i*20
            d.polygon([(x,y),(x+24,y+3),(207-i*9,78+i*25),(169-i*4,128+i*21),(x+21,y+15)], c)
        d.polygon([(100,203),(162,123),(200,95),(173,153)],p)
    elif name=='lance':
        d.polygon([(81,202),(133,125),(201,75),(159,146)],c)
        d.polygon([(81,202),(201,75),(159,146)],p)
        d.polygon([(63,143),(103,150),(129,145),(135,179),(135,215),(109,174)],g)
        d.line([(88,95),(112,131)],p,4)
        d.line([(135,70),(136,104)],g,4)
        d.line([(182,154),(211,154)],p,4)
        d.line([(164,172),(190,193)],g,4)
        d.polygon([(97,160),(114,143),(138,160),(114,184)],k)
        d.polygon([(106,160),(116,151),(129,160),(116,174)],'#fa3835')
    write(name,m)

def glows():
    v,u=np.mgrid[-1:1:512j,-1:1:512j]
    for name,value in [('aura',np.maximum(0,1-np.hypot(u,v))**2.5),
                       ('vignette',np.clip((np.hypot(u*.88,v*1.04)-.605)*1.32,0,1)**1.85),
                       ('shade',np.clip((1-v)*.5,0,1)**1.68)]:
        im=np.ones((512,512,4),dtype='uint8')*255
        im[...,3]=np.uint8(value*255)
        write(name,Image.fromarray(im))

def icon():
    m=Image.new('RGBA',(256,256))
    d=ImageDraw.Draw(m)
    for r,col in ((125,k),(116,g),(109,l),(100,k)):
        d.ellipse((128-r,128-r,128+r,128+r),col)
    for s in (-1,1):
        for i in range(4):
            a=120+i*19
            d.polygon([(128+48*s,a),(128+(124-10*i)*s,a-39),(128+(111-12*i)*s,a-6),(128+43*s,a+14)],g)
    for x,y,col in ((66,111,k),(58,97,p),(48,82,'#a30722')):
        d.polygon([(128-x,128),(128,128-y),(128+x,128),(128,128+y)],col)
    d.polygon([(80,128),(128,46),(126,106),(131,131)],'#ff7441')
    d.polygon([(176,128),(128,46),(131,131)],'#eb3322')
    d.polygon([(80,128),(131,131),(128,210)],'#dd1833')
    d.polygon([(108,127),(128,83),(150,127),(128,171)],'#ffefd0')
    m.save(out / 'vow.ico',sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
if __name__=='__main__':
    bar()
    button()
    skill('dash','#59ffe1')
    skill('lance','#ffad25')
    glows()
    icon()
