"""The ash hound. Author long contours directly in the left profile, register
the second profile separately, and use the forward view for facial symmetry.
"""
from forms import *
from anatomy import lock,ribbon
from animation import pulse,value,q


def side(x,y,c=0):return V((c,y,314-x))
def path3(pts,s=1):return [mirror(s,side(*p)) for p in pts]


def charcoal(p,n,u,v,c):
    # Preserve the fire in the seams, excluding gold fur shadows and the
    # backdrop at the edge of the long muzzle.
    grey=np.mean(c,axis=2)
    amount=np.clip((grey-.456)*7.3,0,1)
    amount=np.maximum(amount,np.clip((c[:,:,0]-c[:,:,2]-.086)*5.3,0,1)*
                     np.clip((c[:,:,1]-.256)*7.13,0,1))
    base=c+(np.array([.197,.18,.214])[None,None,:]-c)*amount[...,None]
    # The shoulders are crushed cinder. Darken silvery studio reflections and
    # preserve the dim red light below the surface.
    heat=np.clip((c[:,:,0]-c[:,:,2]-.083)*4.1,0,1)*np.clip((.414-c[:,:,1])*5.6,0,1)
    heat=np.where(p[:,:,1]<204,0,heat)
    # The thermal cracks follow the surface continuously, even where an
    # individual muscle wraps out of the side camera's line of sight.
    x,y,z=p.transpose(2,0,1)
    trunk=314-z
    for axis,perp,trail in ((trunk,abs(x),[(197,44),(213,32),(234,23),(241,24),(255,19),(264,28),
                                 (273,26),(285,31),(293,19),(302,17),(312,11),(320,13),(337,9)]),
                            (y,trunk,[(216,205),(239,194),(258,195),(266,185),(281,186),(287,196),
                                    (295,193),(303,203),(316,206),(326,199)])):
        a,b=np.asarray(trail).T
        curve=np.interp(axis,a,b)
        stroke=np.abs(perp-curve-.73*np.sin(axis*.62+.4)-.473*np.sin(axis*1.35))
        spread=np.clip((axis-a[0])*.048,0,1)*np.clip((a[-1]-axis)*.059,0,1)
        if axis is y:spread=spread*np.clip((abs(x)-44)*.057,0,1)
        else:spread=spread*np.clip((265-y)*.047,0,1)
        heat=np.maximum(heat,spread*np.clip(2.49-.849*stroke,0,1))
    red=np.array([.996,.292,.041])
    return np.clip(base*.737+(red-base*.737)*np.square(heat[...,None]),0,1)


skin=Paint('basalt','lr',.980,1.17,1.056,filter=charcoal)
ruff=Paint('fur','all',.907,.91,1.179,filter=charcoal)
dark=Paint('fur','fb',.83,1.12,1.09,filter=charcoal)


def barrel(g):
    g.joint('Pelvis',side(411,270),'Root')
    g.joint('Spine',side(339,261),'Pelvis')
    g.joint('Chest',side(252,258),'Spine')
    g.joint('Neck',side(174,235),'Chest')
    g.joint('Head',side(119,187),'Neck',tail=side(36,201))
    g.joint('Jaw',side(99,212),'Head',tail=side(51,246))
    g.socket('Focus',side(68,184),'Head')
    g.socket('Breast',side(136,301),'Chest')
    with g.part('Ribcage',gradient(2,(-95,'Pelvis'),(-36,'Spine'),(26,'Spine'),
                                   (69,'Chest'),(125,'Chest'),(182,'Neck'))):
        surface=[(143,240,311,25),(151,214,328,41),(165,202,350,56),(184,197,362,59),
                 (204,196,368,65),(227,201,370,66.8),(249,208,369,64),(274,216,364,63.4),
                 (298,223,356,61),(317,225,349,55.8),(339,225,342,51),(358,226,340,48),
                 (374,225,342,49),(386,226,344,53),(405,230,346,56),(420,236,346,54),
                 (436,246,341,42),(449,257,327,28),(456,272,312,15)]
        def profile(j,i,t,u):
            dx,top,bottom,w=surface[j]
            a=tau*u
            ribs=1.69*sin(t*92+.63+5*cos(a))*step(.134,.26,t)*step(.733,.35,t)
            bulge=w*(1-.076*cos(a))-.12*w*max(0.,cos(a))**3
            return side(dx,blend(top,bottom,.5+.496*signed(cos(a),.966)),
                        (bulge+ribs)*signed(sin(a),.921))
        g.patch(len(surface),30,profile,skin)
        for j in range(10):
            x=255+j*16.5
            z=222+max(0,j-6)*2.1
            lock(g,path3([(x,z+18),(x+9,z+3),(x+31,z-1+sin(j*3.7)*3)]),
                 10.1,'fur',up=-D,twist=.26*sin(j*2.7),thick=.528,r=5,n=7)
        for s in SIDES:
            g.sweep(path3([(193,295,31),(239,292,47),(277,282,46),(316,271,39),(358,258,37)],s),
                    [16,36,37,29,11],skin,[18,22,21,17,13],up=X*s,r=13,n=14,power=.91)
            g.sweep(path3([(299,259,34),(342,258,37),(365,261,40),(396,265,38)],s),
                    [14,21,21,8],skin,[12,15,17,11],up=X*s,r=8,n=10)
        g.sweep(path3([(226,252),(183,234),(150,210),(123,193),(93,182)]),
                [54,68,61,51,32],Paint('fur','all',.907,1.06,1.187,filter=charcoal),
                [51,60,55,43,32],n=24,r=16,up=X)
        for j in range(9):
            x=232+6*j
            lock(g,[side(x,353-j),side(x+9,363-j),side(x+26,373-j*.95+sin(7*j)*4)],
                 9,'fur' if j%3 else 'slate',up=D,r=4)


def pads(g,k,s,hind):
    x=455 if hind else 201
    c=s*(79 if hind else 49)
    joint='Foot'+str(k)
    with g.part('Paws',joint,side(x,524,c),rot=ry(.068*s),scale=.912 if hind else 1):
        g.loft([(-30,12,12,-2),(-23,13,16,2),(-15,17,20,5),(-8,20,21,6),(-3,19,21,7),
                (1,18,19,7),(4,16,16,6)],Paint('fur','portrait',.91,.944,1.205,filter=charcoal),
               n=14,power=.779)
        for j in range(4):
            a=j-1.5
            z=23-3.1*abs(a)
            x=a*10.91
            with g.part(pos=(x,-7,z),rot=ry(.157*a)):
                g.loft([(-13,2.1,4,-4),(-11,5.3,9,-3),(-7,6.1,12,-1),(-1,6.37,12,0),
                        (6,6.1,11,0),(10,5.28,8,-2),(11,4.87,8,-2)],
                       dark,n=9,power=.78)
                g.sweep([(0,-4,8),(0,-1,12.7),(0,4,15),(0,10.6,16.3)],
                        [2.41,3.54,2.17,.169],'onyx',[3.7,5.2,2.7,.224],n=7,r=5,up=D)
        g.leaf([(-8*s,-46,-6),(-13*s,-38,-14),(-15*s,-26,-16)],4,'onyx',up=X,thick=.753)


def limbs(g):
    for k in range(4):
        hind=k>1
        s=SIDES[k%2]
        if hind:
            joints=[(405,270,49),(396,375,68),(471,444,75),(455,492,79),(431,521,80)]
            root='Pelvis'
        else:
            joints=[(204,268,48),(223,355,51),(204,467,45),(201,494,49),(176,522,50)]
            root='Chest'
        upper,lower,hock,foot=['Thigh'+str(k),'Shin'+str(k),'Hock'+str(k),'Foot'+str(k)]
        for name,a,b in zip((upper,lower,hock,foot),joints,joints[1:]):
            root=g.joint(name,mirror(s,side(*a)),root,tail=mirror(s,side(*b)))
        hip,knee,ankle,paw=[v[1] for v in joints[:4]]
        wt=gradient(1,(hip-27,'Pelvis' if hind else 'Chest'),(hip+27,upper),
                    (knee-21,upper),(knee+21,lower),(ankle-13,lower),(ankle+12,hock),
                    (paw-1,hock),(paw+15,foot))
        def compensate(name,p,u,v):
            x,y,z=p.transpose(2,0,1)
            if name in ('front','back'):return u,v
            # The far limbs in the drawings are deliberately offset at the
            # paws. Fit the nearer leg and remap the slightly shorter heels.
            if name=='right':
                u=u+np.interp(y,[260,375,458,518],[-5,1,4,7] if hind else [-2,-1,-1,1])
            return u,v
        coat=Paint('basalt','all',.977,1.057,1.223,sample=compensate,filter=charcoal)
        with g.part('Haunches' if hind else 'Forelegs',wt):
            if hind:
                line=[(397,251,39),(410,259,43),(411,276,51),(404,309,57),(400,336,62),
                      (398,359,65),(397,375,68),(410,387,70),(430,406,72),(450,425,73),
                      (467,439,74),(470,446,75),(466,459,76),(462,477,77),(454,498,79),(452,514,79)]
                radii=[21,35,43,46,39,29,24,24,22,18,16,16,13,12.4,12,16]
                cross=[16,23,29,29,25,21,18,19.5,20,16,13.3,12,11,10.5,11,14]
                masses=[([(383,266,47),(382,297,61),(387,336,65),(396,371,68)],[14,26,23,11]),
                        ([(417,263,51),(435,285,58),(433,322,62),(416,359,68)],[12,21,20,7]),
                        ([(398,367,67),(415,392,73),(448,415,73),(471,445,75)],[8,16,13,5])]
            else:
                line=[(198,223,38),(199,237,42),(196,263,48),(195,298,48),(201,324,49),
                      (211,343,50),(220,358,51),(216,376,51),(211,403,48),(207,430,45),
                      (205,454,44),(205,468,45),(203,479,45),(201,497,49),(200,514,49)]
                radii=[17,31,42,45,36,30,22,24,21,17,15,17,14.7,13,16]
                cross=[14,23,28,30,26,22,19,21,18,15,13,14,12.1,12,14]
                masses=[([(225,228,43),(213,263,54),(183,300,59),(189,326,48)],[14,25,25,7]),
                       ([(226,278,44),(225,308,58),(214,333,59),(213,353,49)],[18,23,18,9]),
                       ([(222,355,55),(212,382,62),(206,416,56),(201,473,46)],[9,17,12,7])]
            g.sweep(path3(line,s),radii,coat,cross,up=X*s,n=18,r=len(line)*2,power=.901)
            for curve,r in masses:
                g.sweep(path3(curve,s),r,coat,[a*.759 for a in r],n=12,r=8,up=X*s,power=.881)
            for j in range(4):
                x=(437 if hind else 235)-j*3.1
                y=(326 if hind else 364)+j*8.6
                c=(66 if hind else 52)
                lock(g,path3([(x-9,y-14,c),(x-2,y,c+6),(x+18-2*j,y-9,c+7)],s),7.11,
                     ('fur','ash','slate','fur')[j],up=X*s,n=6,r=4,edge='slate')
        pads(g,k,s,hind)

def mask(g):
    g.joint('Ear0',side(126,172,-38),'Head',tail=side(137,127,-61))
    g.joint('Ear1',side(126,172,38),'Head',tail=side(137,127,61))
    with g.part('Mask','Head'):
        g.loft([(127,13,16,202),(138,29,25,204),(148,37,35,206),(163,43,43,207),
                (175,44,47,208),(182,42,49,208),(191,41,46,207),(201,39,42,207),
                (209,36,39,204),(226,30,30,204),(233,19,18,202)],dark,n=24,power=.91)
        # Bridge, flews and curled lip. The nose projects well beyond the
        # plane of the open mouth in the side views.
        g.sweep(path3([(94,185),(80,193),(65,202),(53,208),(44,214),(36,216)]),
                [20,18,13,13,11.4,8],Paint('fur','all',.936,1.9,1.159,filter=charcoal),
                [25,23,20,19,16,12],n=20,r=16,up=X,power=.839)
        g.loft([(204,6,6,277),(206,10,7,278),(209,12,8,279),
                (214,10,8,280),(221,7,6,278),(223,4,4,276)],
               Paint('onyx','front',.74,2,1.172),n=14,power=.784)
        for i,s in enumerate(SIDES):
            g.oval(side(28,212,s*5.7),(3.1,2.13,1.4),'void',9,5,rot=ry(.441*s)@rz(-.297*s))
            g.sweep(path3([(94,201,22),(77,199,26),(62,207,21),
                          (50,214,16),(40,219,11)],s),[12,11,8.5,9,6.1],dark,
                    [8.14,9.96,9,8,5.5],n=12,r=11,up=X*s)
            g.sweep(path3([(96,211,25),(80,204,27),(65,208,23),(54,216,20),(46,222,16),
                          (37,223,6)],s),[2,3.8,4,3.41,2.47,1.81],'onyx',n=8,r=14)
            g.sweep(path3([(57,196,16),(65,195,24),(72,195,31),(96,200,43)],s),
                    [2.4,5.2,6.1,.74],dark,[5,6.6,7.3,1.2],n=9,r=7)
            g.sweep(path3([(57,188,9),(64,175,15),(78,163,26),(103,150,33)],s),
                    [2.7,5.68,6.4,.74],dark,[3.19,7.54,8.2,.9],n=10,r=8)
            # Malar plate and the corner of the eye socket.
            g.sweep(path3([(63,188,16),(73,192,28),(91,194,38),(121,190,43)],s),
                    [6,12.8,14,7],dark,[5,9,12,7],n=11,r=9)
            m=ry(.442*s)@rz(-.449*s)
            center=side(65.3,185.8,20.36*s)
            g.oval(center,(11.97,6.6,6.58),'onyx',12,7,rot=m)
            g.oval(center+m@Z*5.21,(7.7,3.8,3.9),'ember',12,6,rot=m)
            g.oval(center+m@Z*7.26,(5.25,2.667,3.1),'flame',10,6,rot=m)
            g.oval(center+m@Z*9.39,(1.27,2.17,1.22),'bright',8,5,rot=m)
            g.sweep(path3([(57,186,5),(60,177,16),(70,168,26),(91,166,35),(118,167,42)],s),
                    [5,9,11.3,9,.5],dark,[4,8,11,11,.5],n=10,r=11)
            for j in range(3):
                x=94+j*3
                lock(g,path3([(x-7,184+j*7.76,33),(x+6,186+j*7.6,44),
                              (x+24+sin(j)*7,192+j*9,55-j*3.1)],s),9,
                     'ash' if j==1 else 'fur',edge='slate',up=X*s,twist=.279*s,n=8,r=6)
            # Ear silhouette leans forward at the root and back at the tip.
            with g.part('Ears','Ear'+str(i)):
                g.sweep(path3([(116,186,29),(121,169,38),(126,156,46),
                              (134,143,54),(143,126,62)],s),
                        [9,15.2,12.6,6.9,.61],dark,[9,14,11,6,.47],
                        n=12,r=10,up=X*s,shape=lambda x,z,t,a:(x,z+.34*sin(3*a)*sin(pi*t)))
                g.sweep(path3([(113,174,42),(118,162,50),(125,148,55),(140,129,61)],s),
                        [5,9,6,.44],'mouth',[6,5.5,3.2,.11],n=8,r=8,up=X*s)
                g.line(path3([(111,174,49),(118,161,54),(124,148,58),(141,128,62)],s),
                       [.7,2.4,1.9,.04],'ash',r=6)
        g.sweep(path3([(90,212),(71,215),(53,223),(46,227)]),[7,6,3,1.3],'mouth',
                [23,21,17,14],up=X,n=13,r=7)
        for s in SIDES:
            # Ivory canines and seven unequal premolars follow the lip.
            for j in range(7):
                x=47+6*j
                y=223-12*sin(j*.349)
                c=16+1.414*j
                length=(14,6,5,7,6,5,4)[j]
                g.sweep(path3([(x,y-6,c),(x-.66,y,c),(x+1,y+length*.56,c-1),
                               (x+length*.21,y+length,c-2)],s),
                        [4,4.14,2.6,.18] if j==0 else [2.91,2.59,1.84,.11],
                        'teeth',n=8 if not j else 6,r=4,power=.84)
            for j in range(3):
                g.sweep(path3([(43,222,j*4.86+2.41),(42,226,j*4.79+2.28),(44,231,j*4.81+2.21)],s),
                        [3.1,2.6,.65],'teeth',n=6,r=3)
    with g.part('Jaws','Jaw'):
        g.sweep(path3([(107,211),(90,224),(77,232),(64,242),(50,246)]),
                [11.53,9.01,8.24,6.31,5.61],dark,[26,27,22,18,14],up=X,n=16,r=11)
        g.sweep(path3([(98,213),(81,223),(68,233),(55,240)]),[6,5,4,2],
                'mouth',[23,21,18,14],up=X,n=12,r=8)
        g.sweep(path3([(91,221),(74,232),(59,239)]),[4,4,2],'wine',[18,14,11],up=X,n=9,r=5)
        g.sweep(path3([(66,242),(55,247),(49,245),(47,243)]),
                [6.8,6.04,5.83,3.8],dark,[19.14,17,14.4,11.63],n=14,r=7,up=X)
        g.sweep([side(54,245,-17),side(47,243,-12),side(44,241,0),side(47,243,12),side(54,245,17)],
                [2.24,2.7,3.63,2.7,2.24],'onyx',up=D,n=7,r=9)
        for j in range(-2,3):
            g.sweep([(j*4.29,242,267),(j*4.07,239.7,267),(j*3.72,237,267)],
                    [2.43,2.16,.65],'teeth',n=6,r=3)
        for s in SIDES:
            g.line(path3([(101,209,22),(93,218,25),(82,224,25),(67,236,20),(51,244,10)],s),
                   [2.4,3.66,3.1,1.52],'onyx',r=8)
            for j in range(7):
                x=52+j*5.1
                y=242-3.49*j
                c=(13.51+10*sin(j*.267))
                w=4.2 if j==0 else 2.71
                g.sweep(path3([(x,y+3,c),(x-1,y,c),(x-1.42,y-2*w,c-1)],s),[w,w*.876,.162],
                        'teeth',n=6,r=4)
            for j in range(3):
                lock(g,path3([(54+j*4,239,j*4),(59+j*4,250,j*6),
                              (65+j*5,259-j*2,j*7)],s),6.2,'fur',r=4,n=6)

def horns(g):
    with g.part('Crescents','Head'):
        for s in SIDES:
            # One spiral sweeps forward, then folds over and away from the head.
            pts=path3([(102,159,18),(100,143,25),(105,126,31),
                      (126,111,46),(145,100,52),(155,86,47),(155,72,35)],s)
            radii=[13,14,13.2,12.4,8.5,4.7,.095]
            def stain(p,n,u,v,c):
                high=np.clip((108-p[:,:,1])/29,0,1)
                return c+(np.array([.073,.066,.094])-c)*high[...,None]**1.48
            g.sweep(pts,radii,Paint('bone','fb',.946,1.398,1.047,filter=stain),n=18,r=28,up=X*s,
                    shape=lambda x,z,t,a:(x*(1+.022*sin(13*a)),z*(1+.014*cos(9*a+3*t))))
            for t in (.11,.163,.196,.269,.306,.437,.461,.619,.66,.738):
                g.ring(path(pts,t),lerpkeys(radii,t),.48,'bone' if t<.69 else 'onyx',
                       n=14,k=4,normal=path(pts,t+.011)-path(pts,t-.011))
            g.sweep([path(pts,t) for t in (.279,.312,.35,.38)],[14.5,15,14.9,14.65],'bronze',n=18,r=7)
            for t in (.285,.333,.374):
                g.ring(path(pts,t),lerpkeys(radii,t),
                       (2.12,3.98) if t==.333 else (3,1.89),'brass' if t==.333 else 'gold',
                       n=18,k=6,normal=path(pts,t+.011)-path(pts,t-.011))


def mane(g):
    with g.part('Hackles',gradient(2,(53,'Chest'),(141,'Neck'),(169,'Neck'),(211,'Head'))):
        # A parted forelock bridges the brow and the ridge at the nape.
        for k in range(-3,4):
            x=k*6.86
            y=135+1.052*k*k
            for j in range(3):
                dx=j*9.41
                lock(g,path3([(73+dx,y+24,x*.77),(88+dx,y-1,x),
                              (102+dx,y-14.79+4.98*sin(k*7.61+j),x*1.36)]),8.36,
                     ('fur','ash','slate','fur','slate')[(k+j)%5],up=-D,
                     edge='fur',twist=k*.172,n=7,r=6)
        for s in SIDES:
            for j in range(7):
                x=102+8.37*j
                for d in range(2):
                    y=166+18*d+2.17*j
                    lock(g,path3([(x-8,y+7,27+2*j),(x+9,y+6,44+2.6*j),
                                  (x+21,y+12+j*4,61+1.99*j-d*8)],s),
                         9.346,'ash' if j%3==0 else 'fur',edge='slate',up=X*s,r=5,n=7)
        # The raised ridge follows the neck through the dip behind the head
        # and tapers into shorter hackles on the shoulder blades.
        for j in range(10):
            x=89+j*17.53
            y=(141,134,137,141,148,158,179,187,203,214)[j]
            for k in range(-2,3):
                p=V((k*13,0,0))
                d=(k*.6+sin(k*3+j))*.12
                m=4.47*abs(k)
                lock(g,[p+side(x-12,y+23+m),p*1.14+side(x+11,y+4+m),
                        p*1.322+side(x+31+d*16,y-7-8*cos(k*8.15+j*21.23)+m)],
                     11.84-abs(k)*.73,'fur' if (j+k)%4 else 'ash',
                     up=-D,twist=d*3,n=7,r=6,thick=.647,edge='slate' if k%2==0 else None)
        for s in SIDES:
            for j in range(5):
                x=114+j*22
                y=181+7*j
                for k in range(5-j//2):
                    a=k*.52-.961
                    c=cos(a)*(.923+.076*sin(k*2.71))
                    v=V((s*c,sin(a),.127))
                    p=side(x,y+3*k)+v*(49+j*2)
                    lock(g,[p-v*19+Z*14,p+v*5-Z*5,
                            p+v*(21+6*sin(4.18*k+j*3))-Z*32+D*(8-4*j)],
                         12.21,ruff if j==1 else ('fur','ash','slate','fur','fur')[(k+j)%5],
                         up=v,twist=.419*s+sin(k*2)*.31,thick=.62,edge='slate' if (k+j)%2 else None,n=7,r=6)
            # Fine, forked cheek barbs to break up the jaw silhouette.
            for j in range(8):
                x=87+4.3*j
                y=179+6*j
                c=41-2.6*max(0,j-4)
                lock(g,path3([(x-4,y,c-6),(x+14,y+3,c+5.4),(x+28,y+4+j*3,c+17.6)],s),
                     7.79,'fur' if j%2==0 else 'slate',up=X*s,edge='ash',n=6,r=4)
        for j in range(3):
            for k in range(-3,4):
                x=114+j*22
                y=245+j*21-5*abs(k)
                lock(g,path3([(x,y-24,12*k),(x+1,y+4,15*k),
                              (x+4+5*abs(k),y+41+7.13*sin(3*j+7*k),17*k)]),
                     11.77,'fur' if j%3 else 'slate',up=Z,twist=k*.23,n=6,r=5)


def plume(g):
    pts=path3([(415,263),(466,275),(489,315),(496,370),(521,409),(566,451)])
    bones=[]
    parent='Pelvis'
    for k in range(5):
        parent=g.joint('Tail'+str(k),pts[k],parent,tail=pts[k+1])
        bones.append(parent)
    with g.part('Brush',lambda t,_:chain(bones,t*1.247+.009)):
        g.sweep(pts,[18,21,21.5,23,26,21,.11],Paint('fur','lr',.832,1.03,1.077,filter=charcoal),
                n=14,r=26,up=X)
        for j in range(7):
            t=.079+j*.109
            a=path(pts,t+.02)-path(pts,t-.02)
            basis=axis(a,X)
            for k,v in around(7,.427*j):
                normal=basis@v
                u=t+.022*sin(k*3.93+j*5.7)
                w=1-step(.548,.99,u)*.511
                tuft=[path(pts,u)+normal*(13*w),
                      path(pts,u+.092)+normal*(22*w),
                      path(pts,u+.166)+normal*(30*w)]
                lock(g,tuft,11.44*w,'fur' if (j+k)%3 else 'ash',
                     wt=lambda f,_:chain(bones,(u+f*.166)*1.25),up=normal,n=6,r=5,
                     twist=.573,thick=.759,edge='slate' if k%4==0 else None)


def chainmail(g):
    # A catenary of square brass links, a cooling brand, one broken link.
    g.joint('Medal',side(126,280),'Neck',tail=side(121,330))
    g.joint('Ribbon',side(126,271,30),'Neck',tail=side(132,320,31))
    with g.part('Collar','Neck'):
        pts=[side(159-40*cos(a),222+57*cos(a),63*sin(a)) for a in np.linspace(0,tau,22)]
        g.chain(pts,30,6.136,'brass',twist=.31)
        with g.part(weight='Medal',pos=side(123,303),rot=rx(-.093)):
            m=axis(Z,D)
            with g.part(rot=m):
                g.loft([(-8,18,18),(-4,22,22),(1,23,23),(5,20,20),(6,15,15)],'onyx',13)
            g.ring(Z*2,20,1.29,'bronze',normal=Z,n=14,k=5)
            g.oval(Z*6,(9.34,9.34,4),'ember',10,5)
            g.oval(Z*7,(6.84,7.44,4),'slate',10,5)
            for j in range(8):
                v=rz(j*pi/4)@X
                g.leaf([v*6+Z*8.12,v*11+Z*7,v*20+Z*5.24],1.84,'flame' if j%2 else 'ember',n=5,r=4)
            g.chain([(0,17,3),(0,31,2),(0,47,-2)],2,6,'brass',twist=.2)
            g.ring((0,-20,4),(5,10),2.69,'gold',normal=X,n=12,k=5)
        with g.part(weight='Ribbon'):
            ribbon(g,path3([(125,267,22),(124,279,25),(124,301,26),(128,320,29)]),
                   [7,5.7,7,5.3],4,'crimson',n=14,r=9,rag=9.82)
            g.ring(side(126,273,25),(6.1,7.9),3.7,'wine',normal=X,n=11,k=5)

def perform(p,t,clip):
    # Diagonal pairs carry the trot. Compress the front as the head drops,
    # then transfer the weight from the hind paws to the landing forepaws.
    move=clip=='Move'
    bite=clip=='Bite'
    a=tau*t
    enter=clip=='Arrive'
    bound=enter*step(.48,.263,t)
    settle=enter*pulse(t,.33,.496,.722)
    call=enter*pulse(t,.47,.647,.861)
    air=bite*pulse(t,.383,.592,.754)
    coil=bite*pulse(t,.042,.328,.476)
    launch=bite*pulse(t,.345,.49,.637)
    land=bite*pulse(t,.648,.761,.995)+settle
    stride=move*cos(a)
    up=sin(2*a-1.11)*move
    pant=sin(a)*float(clip=='Idle')
    fall=step(.02,.93,t)*float(clip=='Fall')
    p.set('Pelvis',-1.16*up+1.6*pant-6*launch+5*air+4*coil+4.49*land+8*fall+4.5*bound,
          3.47*stride,-2.61*stride+26*fall,
          p=(.026*stride,-.036+.017*up+.079*air-.044*coil-.052*land-.256*fall-.061*settle,
             -.013*up-.053*coil+.066*land))
    p.set('Spine',.76*up+2.6*coil+1.4*launch-3*air-3*land+9*fall,
          -6.5*stride,2.1*stride+6.6*fall)
    p.set('Chest',2.04*up-.688*pant+7.61*coil-4*launch-5*land,
          4.7*stride-4*fall,2.388*stride)
    p.set('Neck',-1.76*up-1.66*pant-6.02*coil-4.77*launch-5.62*air+5.23*land-6*fall,
          -1.86*stride-3*coil+2*land+5.7*fall,3.8*pant-6*coil+2*launch)
    p.set('Head',-.618*pant-5*coil-4.8*launch+8.94*air+4.1*land+6.2*fall,
          2.71*pant-1.71*stride-5*land+3*fall,3.1*coil-6.67*land-11*fall)
    if enter:
        p.set('Root',p=(0,.588*(1-clamp(t/.428)**2),0))
        p.add('Neck',-8*call+4*settle+6*bound)
        p.add('Head',-7*call+3*settle)
    p.set('Jaw',4+12.6*call+3.46*pant+3*move+4*coil+16*launch+9*air-3.1*land+6.14*fall)
    for i,s in enumerate(SIDES):
        twitch=pulse(t,.31,.37,.45)*float(clip=='Idle' and i==1)
        p.set('Ear'+str(i),-5*move-22*coil-23*air-14*launch+5*twitch+2*up,
              s*(12*twitch-3*pant),s*(7*coil-21*twitch-7*air-22*fall-14*bound+6*call))
    for j in range(5):
        wave=sin(a-.791*j)
        p.set('Tail'+str(j),(.9 if not move else 3.1)*wave+3.4*coil+6.34*launch+6*air-4*land,
              3.471*wave+4.621+(1+j)*1.71*coil,-1.77*stride)
    p.set('Medal',5+1.2*pant+9.3*stride-4*coil+12*launch+7*air-9*land+8*bound,
          3.8*stride,5*stride)
    p.set('Ribbon',14+6*sin(2*a)+17*move+14*air,7*stride,5.7*pant+14*launch)
    for k in range(4):
        front=k<2
        s=SIDES[k%2]
        upper,lower,hock,foot=['Thigh'+str(k),'Shin'+str(k),'Hock'+str(k),'Foot'+str(k)]
        ph=sin(a)*(1 if k in (0,3) else -1)
        rising=max(0,ph)*move
        his=air*(1 if front else -1)
        strideZ=-.174*cos(a)*(1 if k in (0,3) else -1)*move
        ankle=p.bind(hock)-p.bind(foot)
        target=p.bind(foot)+V((s*.009,rising*.136+air*.178+.35*launch if front else rising*.126+air*.161,
                              strideZ+.225*his+(.075 if front else -.084)*launch))
        angle=rising*(18 if front else -16)+his*16
        if enter:
            target+=V((0,.588*(1-clamp(t/.428)**2)+bound*(.133 if front else .094),
                       bound*(.146 if front else -.151)))
            angle+=bound*(19 if front else -11)
        pt=target+q(angle)@ankle
        p.two(upper,lower,hock,pt,(s*.186,0,-1 if front else 1))
        p.place(hock,rotation=q(angle))
        p.place(foot,rotation=q(-.344*angle-7*his,s*3))


def make():
    g=Studio('hound',590,72,528,1.55,68000)
    g.radius=.49
    g.capsule_height=1.09
    g.view['front']=g.view['back']=(295,1/.837,-51/.837)
    g.view['left']=(314,1.,0.)
    g.view['right']=(276,1.1,-31.,1.001)
    barrel(g)
    limbs(g)
    mask(g)
    horns(g)
    mane(g)
    plume(g)
    chainmail(g)
    for name,length in (('Idle',2.73),('Arrive',.78),('Move',.57),('Bite',1.31),('Fall',.61)):
        g.clips[name]=length,lambda p,t,name=name:perform(p,t,name)
    return g
