"""Generate two sets of UV-aligned stone, relief and moving emissive materials.

All detail comes from world-space functions, seeded noise and planar geometry.
Run with the same dependencies as forge_surfaces.py. No reference images.
"""
import math
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as nd
from forge_surfaces import save, normal, noise, fractal, sat, mix

rng = np.random.default_rng(952115)
pi = np.pi


def medallion(n, night):
    # Gilt inlay and dark chiseled surround. Coordinates are in metres.
    layer = Image.new("L", (n, n))
    d = ImageDraw.Draw(layer)
    scale = n/24

    def turn(x, y, angle):
        c, s = math.cos(angle), math.sin(angle)
        return x*c-y*s, x*s+y*c

    def pt(x, y):
        return round(n/2+x*scale), round(n/2+y*scale)

    def shape(points, a=0, strength=217):
        d.polygon([pt(*turn(x, y, a)) for x, y in points], fill=strength)

    def path(points, width=.026, ink=190):
        d.line([pt(x, y) for x, y in points], fill=ink, width=max(1, round(width*scale)), joint="curve")

    def circle(x, y, r, w=.022, ink=173, solid=False):
        bounds = [pt(x-r, y-r), pt(x+r, y+r)]
        d.ellipse(bounds, outline=ink, width=max(1, round(w*scale)), fill=ink if solid else None)

    def star(x, y, r, angle, ink=227):
        shape([(x+s*math.cos(angle+i*pi/4), y+s*math.sin(angle+i*pi/4))
               for i, s in enumerate([r, r*.21]*4)], strength=ink)

    if night:
        for i in range(8):
            a = i*pi/4
            shape([(-.15, 5.49), (0, 6.78), (.15, 5.49)], a, 139)
            shape([(-.085, 5.49), (0, 6.38), (.085, 5.49)], a, 0)
            p, q = turn(0, 5.17, a)
            star(p, q, .31, a)
            chain = []
            for k in range(6):
                x, y = turn(0, rng.uniform(3.64, 4.65), a+.091+k*.126)
                chain.append((x, y))
                circle(x, y, .056, ink=215, solid=True)
                if k in (0, 3):
                    star(x, y, .21, a+.33)
            path(chain, .018, 135)
            # Crescent moons, alternating the illuminated side.
            x, y = turn(0, 5.22, a+pi/8)
            circle(x, y, .177, ink=187, solid=True)
            vx, vy = turn(.094, -.043, a+pi/8)
            circle(x+vx, y+vy, .155, ink=0, solid=True)
        for radius, ink in ((1.24, 164), (1.39, 151), (3.17, 190), (3.25, 137),
                            (4.88, 123), (4.95, 155), (5.49, 225), (5.61, 122)):
            circle(0, 0, radius, .033, ink)
        for i in range(32):
            a = pi*i/16
            tip = 3.09 if i%4 == 0 else 2.44 if i%2 == 0 else 1.98
            shape([(-.139, 1.37), (0, tip), (.139, 1.37)], a)
            shape([(-.085, 1.37), (0, tip*.92), (.085, 1.37)], a, 0)
            if i%2:
                star(*turn(0, 2.72, a), .152, a, 185)
            for k in range(3):
                t = a+k*pi/48
                path([turn(0, 5.49, t), turn(0, 5.37, t)], .022, 135)
        circle(0, 0, 1.087, ink=210, solid=True)
        circle(.135, -.197, .913, ink=0, solid=True)
        star(.162, -.192, .704, 0)
        star(.162, -.192, .41, 0, 0)
        # Sparse trails of stardust between the larger inlays.
        for _ in range(312):
            x, y = turn(0, rng.uniform(5.81, 11.7), rng.random()*pi*2)
            star(x, y, rng.uniform(.048, .143), 0, 139)
    else:
        for rad in (3.37, 3.47, 4.36, 4.47, 5.72, 5.79):
            circle(0, 0, rad, .038, 162 if rad<4 else 182)
        for i in range(20):
            a = i*pi/10
            # Repeated spiral waves between the circular chains.
            wave = []
            for t in np.linspace(0, 1, 120):
                u = .09+.33*t
                x, y = math.cos(8.15*t)*u, math.sin(8.15*t)*u
                wave.append(turn(x, y+3.89, a))
            path(wave, .066, 198)
            shape([(.5, 3.85), (.67, 4.1), (1.01, 4.18), (.64, 4.17), (.35, 4.02)], a, 177)
            for q in range(4):
                t = a+q*pi/40
                path([turn(0, 5.67, t), turn(0, 5.55, t)], .025, 184)
            shape([(-.15, 5.82), (0, 6.26), (.15, 5.82)], a)
            shape([(-.09, 5.82), (0, 6.12), (.09, 5.82)], a, 0)
        # A twelve-petalled lotus with offset interior petals.
        for i in range(12):
            a=i*pi/6
            for scale_r, c in ((1, 150), (.87, 0), (.58, 153)):
                def petal(x, y):
                    return x*scale_r, (y-1.66)*scale_r+1.66
                shape([petal(x, y) for x, y in ((0,.45),(-.32,1.35),(-.42,2),(-.32,2.48),
                      (0,3.21),(.32,2.48),(.42,2),(.32,1.35))], a, c)
            shape([(0,.51),(-.14,1.34),(0,1.91),(.14,1.34)], a+pi/12)
            shape([(0,.97),(-.17,1.81),(0,2.59),(.17,1.81)], a, 0)
        circle(0, 0, .66, ink=194, solid=True)
        circle(0, 0, .51, ink=0, solid=True)
        shape([(0,-.48),(-.201,.095),(0,.43),(.201,.095)])
        for i in range(4):
            a=i*pi/2
            for side in (-1,1):
                path([turn(x*side, y, a) for x, y in [(0, 5.78),(.48,6.65),(1.6,6.65),
                      (1.6,6.28),(.94,6.28),(.94,6.51)]], .031, 118)
                path([turn(x*side, y, a) for x, y in [(.84,6.8),(1.78,6.8),(1.78,6.12),
                      (11.8,6.12)]], .021, 128)
    return np.asarray(layer, dtype=np.float32)/255


def slabs(night):
    n = 2048
    u = np.linspace(-12, 12, n, endpoint=False, dtype=np.float32)
    x, y = np.meshgrid(u, u)
    r = np.hypot(x, y)
    angle = np.arctan2(y, x)
    a, b = (x+y)/2.21, (y-x)/2.21
    if not night:
        a, b = x/1.94+(np.floor(y/1.316)%2)*.5, y/1.316
    joint = lambda u: .5-np.abs(u%1-.5)
    keys = rng.uniform(-1, 1, (80, 80)).astype(np.float32)
    seam = np.minimum(joint(a), joint(b))*1.41
    tile = keys[np.int32(np.floor(a)), np.int32(np.floor(b))]
    radii = [1.32, 3.21, 4.91, 5.56] if night else [3.42, 4.424, 5.75]
    for i, radius in enumerate(radii):
        arc = angle*([7, 16, 20, 32][i] if night else [6, 10, 20][i])/pi
        inner = radii[i-1] if i>0 else 0
        mask = (r < radius) & (r >= inner)
        if i>0:
            seam = np.where(mask, joint(arc)*.914, seam)
            tile = np.where(mask, keys[i,np.int32(np.floor(arc))]*.88-.17, tile)
    for radius in radii:
        seam = np.minimum(seam, np.abs(r-radius))
    marble = fractal(n, 12, .62)
    wear = fractal(n, 76, .64, 5)
    grit = noise(n, 1214, 1)
    seam += .009*wear+.005*grit
    crack = sat(1.02-np.abs(fractal(n, 9, .51))*31)*sat(.58*wear+.31)
    chisel = sat((.023-seam)*66)
    rim = sat(1-np.abs(seam-.038)*39)
    scratch = sat(1-np.abs(fractal(n, 6, .59))**.61*1.52)
    shade = (77+9*tile+3.66*marble+1.82*wear+grit*2.7+16*scratch-28*crack+
              11*rim-52*chisel-21*sat((r-5.8)*.25))
    channels = [1.01,.773,1.226] if night else [.716,1.136,1.23]
    diffuse = np.stack([shade*s for s in channels], axis=-1)
    height = .51+.024*marble+.017*wear+.003*grit-.26*chisel-.046*crack-.115*sat(1-seam*12)
    inlay=medallion(n,night)
    edge=nd.maximum_filter(inlay, 7)
    part=inlay*sat(.94+wear*.15+grit*.13)*(1-.9*chisel)
    color=np.array((215,147,95) if night else (184,192,145), np.float32)
    diffuse=mix(diffuse*(1-edge[...,None]*.61),color+wear[...,None]*9,part)
    height+=-.062*edge+.092*part
    name="astral" if night else "lotus"
    save(name, diffuse)
    normal(name+"_n",height,1.5)


def fluids():
    n=1024
    # Warped Voronoi ridges and two moving caustic fields.
    u=np.linspace(0,1,n,endpoint=False,dtype=np.float32)
    x,y=np.meshgrid(u,u)
    a=16*x+fractal(n,4,.45)*.55
    b=16*y+fractal(n,3,.54)*.6
    f=np.full((n,n),30,dtype=np.float32)
    g=f.copy()
    sites=rng.uniform(.16,.84,(2,16,16)).astype(np.float32)
    for dx in (-1,0,1):
        for dy in (-1,0,1):
            p=np.int32(np.floor(a))+dx
            q=np.int32(np.floor(b))+dy
            d=np.hypot(a-p-sites[0,p%16,q%16],b-q-sites[1,p%16,q%16])
            g=np.minimum(g,np.maximum(d,f))
            f=np.minimum(d,f)
    edge=np.clip(g-f,0,1)
    sparkle=np.exp(-edge*24)
    soft=np.exp(-edge*4.3)
    swirl=fractal(n,5,.54)*.56
    water=sat(.49+swirl*.31+soft*.39)
    save('tide',mix(np.array([2,31,65]),np.array([9,154,158]),water)+
         np.array([53,75,92])*(sparkle*sat(swirl+.47))[...,None])
    save('caustic',(sparkle*sat(.61-swirl*.59)+.14*soft)[...,None]*np.array([55,142,163]))
    f=fractal(n,4,.64)
    nebula=sat(1-np.abs(f)*.72)**1.85
    dust=sat(fractal(n,7,.54)*.3+.38)
    dots=np.zeros_like(f)
    for i in range(872):
        dots[rng.integers(n),rng.integers(n)]=rng.random()
    stars=nd.gaussian_filter(dots,1.6)*6+nd.gaussian_filter(dots,.7)*2.6
    space=mix(np.array([18,7,45]),np.array([92,41,160]),sat(nebula*dust+.47*dust))
    save('heavens',space+stars[...,None]*np.array([235,194,228]))
    save('stardust',(stars+.27*nebula*dust)[...,None]*np.array([154,61,126]))


if __name__ == '__main__':
    fluids()
    slabs(False)
    slabs(True)
