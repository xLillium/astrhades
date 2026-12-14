"""Ione. The maker of stars, with a bright work-worn apron,
red ringlets and a miniature of the forge in the palm of her hand.
"""
from forms import *
from anatomy import *
from animation import pulse, value, q
from enamel import Relief
import locks


def base():
    g=Studio('ione',781,31,760,2.12,100000,atlas=3072)
    g.view['left']=(396,1,0)
    g.view['right']=(395,1,0)
    g.radius=.328
    g.capsule_height=1.938
    trunk(g,(0,399,0),(0,328,4),(0,252,11),(0,186,3),(0,155,8),(0,124,44))
    g.socket('Breast',(0,274,77),'Chest')
    return g


def skin(p,n,u,v,c):
    energy=np.clip(c.mean(axis=2)*1.77,.483,1.3)
    bias=np.clip((c[...,0]-c[...,2]-.063)*6.14,0,1)
    warm=np.array([.754,.44,.28])
    return warm*((1-bias)+bias*(.612+.436*energy))[...,None]


def bronze(p,n,u,v,c):
    # Broad shadow of the diadem, iron-red flush around both eyes.
    x,y,z=p.transpose(2,0,1)
    f=np.clip((c[...,0]-.29)*2.437,0,1)*np.clip((c[...,0]-c[...,2]-.097)*5.618,0,1)
    burn=np.exp(-((y-132.6)/5.7)**2)*np.exp(-((abs(x)-19.1)/11.37)**2)
    liner=np.exp(-((y-121.37)/5.71)**2-((abs(x)-16.5)/9.294)**2)
    bone=np.exp(-((y-135)/9.)**2-((abs(x)-10)/11.127)**2)
    shade=np.clip((104-y)/12.6,0,1)*.233
    light=.887+.136*f-shade-.27*liner
    color=np.array([.672,.373,.241])*light[...,None]
    color+=burn[...,None]*np.array([.11,-.071,-.081])
    color+=bone[...,None]*np.array([.023,.022,.031])
    # Scatter the freckles in physical space. Their shape does not
    # depend on UV packing, resolution or the active camera.
    rng=np.random.default_rng(9071)
    flecks=np.zeros_like(x)
    for step_ in (3.176,4.728,8.721):
        u0=(x+.384*y)/step_
        v0=(y-.384*x)/step_
        grid=rng.uniform(size=(64,64,5))
        spot=grid[np.floor(v0).astype(int)%64,np.floor(u0).astype(int)%64]
        dx=(u0%1-.1-spot[...,0]*.788)
        dy=(v0%1-.1-spot[...,1]*.788)
        sz=(.16+.513*spot[...,2])/step_
        dots=np.clip(1.-(dx*dx+dy*dy)/sz**2,0,1)**.616
        flecks=np.maximum(flecks,dots*(.446+.548*spot[...,3])*(spot[...,4]>.18))
    freckle=burn*.72+bone*.591
    return color*(1-freckle*flecks*.519)[...,None]


def sun(g,r,petals,oxy='gold',shard='brass',*,wavy=False):
    for j in range(petals):
        with g.part(rot=rz(j*tau/petals)):
            arc=-1 if j%2 else 1
            shape=1. if wavy else .16
            tip=1. if j%2==0 else .914
            g.sweep([(.0,-r*.31,0),(.049*shape*r,-.51*r,.031*r),(-.017*shape*r,-.683*r,.017*r),
                     (.036*shape*r,-.836*r,0),(.02*r*arc,-tip*r,-.016*r)],
                    [r*.067,r*.055,r*.041,.031*r,.066],
                    shard if j%2 else oxy,[.031*r,.05*r,.044*r,.021*r,.061],n=5,r=7 if wavy else 4,
                    smooth=False)
    g.ring((0,0,r*.046),r*.361,.043*r,shard,n=18 if wavy else 12,k=6 if wavy else 5,normal=Z)
    g.oval((0,0,r*.041),(r*.364,r*.364,r*.142),oxy,n=16 if wavy else 10,r=8 if wavy else 5)


def face(g):
    center=(0,123.4,43.74)
    scale=(1.376,1.218,1.419)
    facepaint=Paint('skin','front',.91,4.267,1.12,filter=bronze,detail=.491)
    def lip(p,n,u,v,c):
        lower=np.clip((p[...,1]-151.71)/3.,0,1)
        return np.array([.424,.181,.144])+np.array([.16,.093,.092])*lower[...,None]
    makeup=Paint('wine','none',density=3.116,filter=lip,detail=.23)
    front=countenance(g,center,scale,facepaint,'ivory',lips=makeup,animated=True,smile=2.022,
                      fullness=.349,nose_width=.942,jaw=.131)
    Eyelids(g,center,scale,front,facepaint,depth=.993)
    skincoat=Paint('skin','portrait',.918,1.655,1.051,filter=skin,detail=.54)
    ember=locks.silk((.116,.02,.031),(.316,.083,.051),period=5,density=2.178)
    for i,s in enumerate(SIDES):
        k=str(i)
        def core(p,n,u,v,c):
            h=np.clip((p[...,1]-120.14)*.19,0,1)**1.421
            return np.array([.284,.146,.069])+h[...,None]*np.array([.764,.656,.217])
        iris_glass(g,front,center,scale,s,'mouth',Paint('brass','none',density=7.1,filter=core,detail=.186),
                   'bright',radius=3.173,height=3.14)
        g.socket('Eye'+k,mirror(s,(14.24,123,45)),'Head')
        with g.part('Brows','Brow'+k,center,scale=scale):
            points=[(3.43,-3.16),(5.14,-4.88),(10.17,-6.49),(14.6,-8.77),
                    (17.43,-8.46),(19.43,-6.846)]
            brow=[front(s*x,y+s*.314,.766) for x,y in points]
            g.sweep(brow,[.24,1.646,1.573,1.354,1.233,.77,.081],ember,[.36,.896,.687,.941,.486],
                    n=8,r=12,power=.793)
            g.line([brow[j]+Z*.613-D*(.261*j) for j in range(4)],
                   [.097,.397,.38,.081],'mouth',n=5,r=7)
        with g.part('Ears','Head',scale=(s,1,1)):
            g.oval((30.14,129.16,4.48),(5.871,12.631,6.42),skincoat,12,8,rot=rz(.246))
            g.oval((32.786,128.71,7.36),(4.13,8.249,3.54),makeup,10,7,rot=rz(.278))
            g.line([(30,134,10),(34.1,131,12.131),(36,124,8.43),(34,117,6),(29,120,7)],
                   [1.32,1.842,1.438,1.72,.34],skincoat,n=6,r=11)
        g.joint('Sun'+k,(s*31.21,137,10.37),'Head')
        with g.part('SunDrops','Sun'+k,(s*31.24,155,12.41),rot=ry(.387*s)):
            g.jewel((0,-17.614,-1.23),2.66,'brass',n=7)
            g.ring((0,-12.1,.231),(1.376,4.776),.739,'gold',normal=Z,n=10,k=5)
            g.ring((0,-7.016,.26),1.81,.68,'brass',normal=X,n=9,k=5)
            g.ring(O,(4.346,6.08),.891,'gold',normal=Z,n=14,k=6)
            for k in range(9):
                a=(k-4)*.521
                radius=8.71+3.517*cos(a)**2
                g.leaf([(sin(a)*4.12,cos(a)*5.74,0),(sin(a)*6,cos(a)*7,0),
                        (sin(a)*radius*.831,cos(a)*radius,0)],1.128,'brass',r=3,n=4)
    with g.part('Neck','Neck'):
        g.loft([(134,16,19,11),(151,20.36,23,10),(162,19,21,5),(173,21,21.4,3),
                (183,22.17,21.1,3),(194,28,21,4),(203,34,27,6)],skincoat,n=26,
               wt=gradient(1,(148,'Head'),(172,'Neck'),(188,'Neck'),(207,'Chest')))
        g.loft([(161,19,21,3),(163,21,23,3),(171,22,24,3),(179,22,23,2),
                (189,28,25,3),(197,36,31,6),(203,43,33,6)],'slate',n=20,power=.839,
               warp=lambda p,t,a:p+D*(4.161*cos(a)+1.591*sin(a*7)),
               wt=gradient(1,(179,'Neck'),(204,'Chest')))



def ringlet(g,control,r,brush,*,wt=None,twist=.0,flute=.21,work=15,n=8,depth=.84,up=Z):
    def curl(x,z,t,a):
        # A shallow groove divides the thickest roll into two waved lobes.
        part=.416*cos(t*pi+twist)-.116*sin(3*t+twist)
        cut=1.-flute*exp(-((x-part)/.21)**2)
        return x*(1+.116*z),z*cut*(1+.146*cos(4*a+twist))+.087*sin(a*3+twist)
    def girth(t):
        return r*lerpkeys([.497,.867,1.,.817,.96,.734,.417,.044],t)
    g.sweep(control,girth,brush,lambda t:depth*girth(t),power=.873,n=n,r=work,
            twist=twist,shape=curl,up=up,wt=wt)


def hair(g):
    wine=locks.silk((.137,.026,.057),(.551,.093,.132),amount=.44,density=1.173)
    fire=locks.silk((.32,.014,.042),(1.,.19,.119),period=5,density=1.487,amount=.417)
    ox=locks.silk((.191,.019,.066),(.849,.117,.093),period=7,density=1.454,amount=.362)
    # Back contour. The three main locks continue down from the skull,
    # with delayed, different lift in the centre and on either flank.
    g.joint('Curl',(0,98,-33),'Head')
    g.joint('Fall',(0,173,-64),'Curl')
    g.joint('Tips',(0,227,-64),'Fall')
    long=gradient(1,(89,'Head'),(148,'Curl'),(215,'Fall'),(271,'Tips'))
    with g.part('Mane',long):
        mass=[(47,7,9,-9),(57,26,25,-4),(68,41,38,-3),(83,42,38,-3),
              (104,49,46,-7),(128,58,39,-24),(152,63,38,-36),
              (167,70,37,-49),(180,80,40,-62),(201,72,41,-65),
              (218,67,34,-74),(242,54,26,-76),(264,29,24,-74),(279,7,6,-73)]
        def shape(p,t,a):
            wave=2.26*sin(11*a+t*31)+3.71*sin(6.18*a-t*32)+.973*sin(22*a+t*13.8)
            p+=V((sin(a),0,cos(a)))*wave
            if cos(a)>.0 and p.y<166:
                p.z-=step(73,98,p.y)*13.31*step(43,24,abs(p.x))*cos(a)
            return p
        g.loft(mass,wine,n=37,warp=shape)
        # Wide, curving locks on the back of the head. Vary crest height
        # and path length without a mirrored noise pattern.
        for j in range(11):
            f=(j-5)/5
            d=abs(f)
            s=1 if f>=0 else -1
            r=12.6+5.4*sin(j*2.15)**2
            z=(1.-d**2)**.661
            height=279.-17.6*d+16.9*cos(j*2.92)
            p=[]
            for n,(y,x,w,a) in enumerate(((47,25,26,-3),(61,48,53,3),(94,66,61,-4),
                    (118,78,67,-25),(145,87,66,-33),(166,99,69,-46),
                    (189,101,63,-55),(207,95,60,-54),(227,82,55,-61),
                    (height-21,55,47,-59),(height-7,37,42,-52),(height,22,32,-48))):
                offset=sin(n*2.614+j*1.713)
                p.append((f*x+offset*(5.2+4*d),y+cos(j*2.63+n*.34)*4.17,a-w*z-offset*5.87))
            ringlet(g,p,r,(ox,wine,fire,ox)[j%4],work=39,n=7,up=-Z,twist=f*1.441)
        for j in range(7):
            x=(j-3)*14
            f=x/49
            z=cos(f*1.31)
            p=[(x*.41,55,-12),(x*.791,58,-32*z),(x*1.31+5,73,-46*z),
               (x*1.419-6,86,-57*z),(x*1.48+4,98,-68*z),(x*1.61,101,-71*z)]
            ringlet(g,p,9.767,(fire,ox,ox)[j%3],up=-Z,n=7,work=12,twist=f*.479)
    for i,s in enumerate(SIDES):
        k=str(i)
        g.joint('Flank'+k,(s*56,109,-14),'Head')
        g.joint('Wave'+k,(s*72,169,-31),'Flank'+k)
        g.joint('Spray'+k,(s*82,222,-39),'Wave'+k)
        g.joint('Spiral'+k,(s*28,119,38),'Head')
        wt=gradient(1,(107,'Head'),(144,'Flank'+k),(189,'Wave'+k),(246,'Spray'+k))
        with g.part('Waves',wt,scale=(s,1,1)):
            for j in range(5):
                x=47+j*4.616
                z=8-j*13.47
                f=.7*s+j*1.89
                points=[]
                for b,(dx,y) in enumerate(((0,77),(2,90),(14,106),(9,127),(22,144),
                        (20,158),(32,176),(28,191),(38,209),(37,226),
                        (31,244),(32,256),(24,271),(25,286),(13,302))):
                    points.append((x+dx+4.621*cos(f+b*1.623),y+(3+cos(b+f))*sin(f)+
                                   max(0,b-10)*5.31*cos(j*2.88+s),z+sin(f+1.677*b)*8-b*4.18))
                ringlet(g,points,14.2+2.1*sin(f),(ox,wine,ox,fire,ox)[j],work=48,
                        twist=s*.816-j*.45,n=7,up=X)
            # Fine curls break the silhouette intermittently. Their roots
            # follow the same joints as the wave from which they separate.
            for j in range(6):
                x=(54,69,74,86,87,83)[j]+sin(j+s)*2.56
                y=(82,109,141,175,219,251)[j]+s*cos(j*4)*7.814
                z=1.1-9.17*j-(24.9 if i==0 and j==3 else 0)
                r=3.927+1.373*sin(j*2.41+s)
                points=[(x-12,y-19,z-4),(x-4,y-8,z),(x+3,y,z),(x+14,y+3,z+2),
                        (x+19+2*sin(j),y+9+2*j,z+6),(x+17,y+17+j,z+6),(x+11+j,y+14+j,z+6)]
                if j%2==0:
                    points=[(px,y-(py-y)*.77,pz+8.14) for px,py,pz in points]
                ringlet(g,points,r,fire if j%3==0 else ox,n=6,work=18,twist=-.81)
        with g.part('Forelock','Head',scale=(s,1,1)):
            # High crest, central part and two sculpted counter-curls.
            for j in range(5):
                end=28+j*7.14
                pts=[(2.42,89,45-j*2.7),(6+j*2.19,64-j*1.17,52-j*6),
                     (18+j*4.09,53-j*1.71,38-j*8.76),(27+j*3,54,25-j*12.44),
                     (end,66+j*1.81,10-j*13.49),(end+3,75+j*1.37,7-j*10.4)]
                ringlet(g,pts,11.741-j*.653,(fire,ox,fire,ox,wine)[j],
                        work=16,twist=.83,n=7)
            pts=[(2.4,64,4),(1.2,45,11),(13,38.67+2.21*s,16),(22,42,18),(33,46,16),
                 (39,38-4*s,10),(35,33-2*s,11)]
            ringlet(g,pts,5.61,fire,work=17,n=7,twist=.848)
            for j in range(3):
                x=4.83*j
                z=-6*j
                pts=[(22+x,73,28+z),(33+x,74,37+z),(39+x,88,31+z),(37+x,100,24+z),
                     (44+x,113,21+z),(43+x,131,15+z),(49+x,144,14+z),
                     (58+x,154,8+z),(56+x,171,2+z),(64+x,189,4+z)]
                # Break the wave on a different beat on each side.
                pts=[(px+1.94*sin(1.896*b+j),py+(j-1)*min(9,b*1.41)+s*2.613*sin(b+j),
                      pz+3.113*sin(j*2.217+b*.917)) for b,(px,py,pz) in enumerate(pts)]
                pts[-2:]=[(56+x,167+j*6,7+z),(58+x-7*j,175+j*9,11+z),(54+x-3*j,181+j*9,7+z)]
                ringlet(g,pts,11.447,(ox,fire,ox)[j],work=37,twist=-.786-j*.281,n=8)
            for j in range(3):
                x=6*j
                z=-11*j
                pts=[(21+x,65,41+z),(33+x,68,31+z),(51+x,73,28+z),
                     (57+x,83,16+z),(52+x,95,13+z),(58+x,105,4+z),
                     (70+x,115,7+z),(75+x,133,2+z),(70+x,144,6+z)]
                ringlet(g,pts,7.1+j*.97,fire if j==0 else ox,work=25,n=7,twist=.631)
            # S-shaped flyaway over the forehead and thin tendril outside
            # the eye. Only the free end can lag when she turns to look.
            strand=gradient(1,(117,'Head'),(145,'Spiral'+k))
            pts=[(.42,89,44),(11,83,47),(21,88,48),(23,98,43),(28,106,38),
                 (33,113,33),(32,122,31),(28,128,34),(27,136,35),(32,143,36),
                 (34,149,35),(31,157,31)]
            if i==0:pts=pts[:8]+[(25,136,37),(31,147,36),(29,154,33)]
            ringlet(g,pts,5.214,fire,work=36,twist=.826,n=8,wt=strand)
            pts=[(11,84,43),(16,91,46),(14,99,49),(11,103,48),(13,108,49),(17,108,49)]
            if i==0:pts=pts[:2]+[(16,99,53),(10,103,56),(10,108,59),(13,110,57)]
            ringlet(g,pts,3.682,ox,work=16,n=7)
            if i==0:
                pts=[(49,102,24),(41,132,22),(49,149,18),(56,163,16),
                     (49,181,28),(39,191,40),(39,206,47),(42,213,50),(38,224,53)]
                ringlet(g,pts,5.46,fire,work=29,n=7,wt=strand)


def diadem(g):
    with g.part('Solstice','Head'):
        for s in SIDES:
            pts=sx(s,[(0,75,58),(14,78,55),(26,84,47),(35,92,34),(43,103,20),(46,115,2),(45,118,-19)])
            g.sweep(pts,[6,6.36,5.814,5.1,4.8,3.6,.426],'brass',2.24,n=8,r=14,power=.489)
            for h in (-1,1):
                g.line([p+V((.47*s,h*4.236,1.74)) for p in pts[:-1]],[1.181,.943,.52],'gold',n=5,r=12)
            g.leaf(sx(s,[(15,78,54),(27,80,54),(35,75,53)]),2.64,'gold',n=6,r=6)
        for j in range(5):
            a=(j-2)*.713
            with g.part(pos=(0,75,57),rot=rz(a)):
                h=(34.1,30.54,39.46,30.54,34.1)[j]
                g.sweep([(0,-3,1),(0,-9,3),(0,-h*.67,2),(0,-h,-3)],
                        [2.78,4.771,3.611,1.666,.1],'gold',[3,3.483,2.412,.51,.12],
                        power=1.18,r=6,n=6,smooth=False)
        g.jewel((0,75,60),10.187,'gold',n=16,depth=.39)
        g.oval((0,75,64),(7.22,7.23,2.731),'gilt',14,7)



def oxblood(p,n,u,v,c):
    x,y,z=p.transpose(2,0,1)
    red,green,blue=c.transpose(2,0,1)
    gold=np.clip((green-blue-.036)*6.7,0,1)
    dark=np.clip((red-.19)*2.11,0.,1.)
    scuff=np.clip((y-441)/67,0,1)
    f=.832+.287*dark+.058*np.cos(28*u+3.1*v)
    value=f[...,None]*np.array([.461,.153,.17])
    return value+(c-value)*(.34-.33*gold)[...,None]+scuff[...,None]*np.array([.042,.057,.032])


def black(p,n,u,v,c):
    a=np.clip(c.mean(axis=2)*1.1,.088,.273)
    return (a*.617+.048)[...,None]*np.array([.913,.816,.869])


def patina(p,n,u,v,c):
    a=np.clip(.203+.441*c[...,0]+.59*c[...,1],.396,1.)
    return np.stack((a,a*.783,a*.512-.068),axis=2)


def buckle(g,p,w,h,rot=None,metal='brass',hook=False):
    with g.part(pos=p,rot=rot):
        def loop(j,i,t,u):
            a=t*tau
            b=u*tau
            q,d=signed(sin(a),.391),signed(cos(a),.391)
            return V(((w+1.86*cos(b))*q,(h+1.86*cos(b))*d,1.77*sin(b)))
        g.patch(16,6,loop,metal,loop=True)
        if hook:
            g.line([(w,0,0),(.36*w,0,3.717),(-w,0,.81)],1.26,'gold',n=6,r=4)


def shroud(g):
    wt=gradient(1,(258,'Chest'),(314,'Spine'),(371,'Pelvis'))
    hide=Paint('wine','portrait',.931,1.261,1.147,filter=oxblood)
    vest=Paint('slate','all',.936,1.049,1.071,filter=black)
    with g.part('Smock',wt):
        g.loft([(170,19.87,20.11,5),(181,26,24,3),(191,41,29,5),(196,56,31,6),
                (205,69,32,7),(212,72,37,8),(228,68,44,8),(244,69,51,9),
                (259,69,55,9),(270,68,55,9),(284,63,50,8),
                (305,54,39,5),(319,50,36,5),(336,50,36,3),(351,49,38,3),(361,48,37,2)],
               vest,n=32,power=.91,
               warp=lambda p,t,a:p+V((sin(a),0,cos(a)))*(sin(13*a+4*t)*1.17+1.313*sin(t*21+a*6)))
        for s in SIDES:
            g.line(sx(s,[(4,207,40),(24,198,36),(47,196,26),(61,199,21)]),
                   [.61,2.1,1.74,.23],'slate',r=6)
        g.sweep([(0,193,-24),(0,203,-27),(0,229,-32)],9.4,vest,3.,n=8,r=6)
    with g.part('Apron',wt):
        profile=[(227,68,47,10),(231,70,49,10),(242,72,54,11),(257,72,58,11),
                 (268,71,59,12),(280,68,59,11),(291,67,57,9),(308,61,51,5),
                 (318,59,49,5),(329,62,47,4),(339,58,47,3),(352,62,47,3),(361,59,47,1)]
        def cloth(p,t,k,a):
            p.y+=step(.635,0,t)*(step(.71,1.81,abs(a))*69.+step(1.524,2.871,abs(a))*6.13)
            p.z+=max(0.,cos(a))**4*(1.17*sin(5*t+a*7.31)-1.941*exp(-(p.x/10)**2))
            p.x+=1.17*sin(7*k+9*t)*sin(a)
            return p
        shape=drape(g,profile,-pi,pi,hide,n=43,r=18,wt=wt,warp=cloth,depth=2.,thickness=3.12,
                    folds=12,edge=('leather',.817),fitted=True)
        def strap(j,i,t,u):
            a=.036+.041*signed(cos(tau*u),.383)
            return shape(a,t,-.437+.46*sin(tau*u))
        g.patch(44,8,strap,hide,wt=wt)
        for t in (0.,.069):
            g.line([shape(t,j/43,-.471) for j in range(44)],.843,'leather',n=5)
        for s in SIDES:
            u=.5+s*.113
            g.line([shape(j/18,u,-.473) for j in range(19)],1.113,'leather',n=5)
            g.line([shape(j/18,u+s*.009,-.241) for j in range(19)],.514,'wine',n=4)
        # Raised rays follow the front of the smock, also when the
        # rib cage lifts. Do not let the disc float above a curved chest.
        source=Relief(g.groups['Apron'][0])
        with g.part('Sun','Chest',pos=(0,274,72)):
            sun(g,37.31,12,'gold','brass',wavy=True)
        for strip in g.groups['Sun']:
            for row in strip.points:
                for v in row:
                    v[2]=source.pin(v)[2]+v[2]-70.81
    with g.part('Harness',wt):
        for i,s in enumerate(SIDES):
            with g.part(scale=(s,1,1)):
                path_=[(43,243,58),(43,229,51),(42,211,39),(40,198,33),
                       (36,184,19),(31,178,4),(27,185,-15),(25,203,-29),(18,224,-38),
                       (0,251,-46),(-19,276,-44),(-36,295,-35),(-49,311,-32)]
                g.sweep(path_,[8.3,7.88,7.161,7.86,8.314,8.464],hide,
                        [3.121,2.637,2.967,2.676],power=.431,n=10,r=27)
                for side in (-1,1):
                    g.line([V(u)+X*6.96*side+Z*2.186 for u in path_[:5]],.818,'leather',n=5,r=12)
                buckle(g,(42,218,49),8,6,rot=ry(.113)@rx(.431))
                buckle(g,(-34,289,-39),7,5,rot=ry(pi-.249)@rz(.63))
                g.jewel((43,236,57),3.614,'gold',n=6)
                g.oval((43,242,55),(6.787,4.417,3.531),'wine',n=9,r=4)



def sinew(g):
    skincoat=Paint('skin','fb',.981,1.58,1.09,filter=skin,detail=.712)
    gold=Paint('brass','fb',.937,1.732,1.11,filter=patina)
    for i,s in enumerate(SIDES):
        k=str(i)
        names=arms(g,i,(22,202,5),(77,215,5),(154,225,0),(253,225,2),(283,225,1))
        muscle=rolling_arm(g,i,names,22)
        with g.part('Arms',muscle,scale=(s,1,1)):
            # An uninterrupted cross section from shoulder to carpus.
            # Deltoid, biceps, triceps and elbow have different peaks.
            profile=[(36,13,16,6,9),(46,21,24,7,10),(57,26,28,5,11),
                (68,28,30,4,10),(80,27,30,4,9),(91,25,27,4,6),(102,23.14,25,3,3),
                (113,22.4,25,2,1.4),(128,21.737,25,1,.46),(140,19,21,.14,.4),
                (148,17.4,19,.3,.04),(156,18.3,18.71,.4,-.17),(169,20.71,21.19,1,.27),
                (182,21.1,21.36,1,.61),(193,19,19,1,.2),(211,16.56,16,2,0),
                (239,13.13,13.36,2,0),(250,11.02,13.7,2,0),(258,10.17,13.86,2,0)]
            def form(p,t,a):
                u=p.y
                tone=(2.76*exp(-((u-81)/18)**2)*cos(3*a+.6)
                      +2.44*exp(-((u-118)/26)**2)*cos(3*a+1.837)
                      +1.71*exp(-((u-174)/22)**2)*cos(3*a-.914))
                return p+V((sin(a),0,cos(a)))*tone
            with g.part(pos=(0,225,0),rot=rz(-pi/2)):
                g.loft(profile,skincoat,n=22,warp=form)
            # Round the inside of a highly flexed elbow.
            g.oval((156,225,-4),(17.16,18.169,15.42),skincoat,14,7,
                   wt=bind(names[1],'Pronator'+k,.536))
        with g.part('Gauntlet',names[2],pos=(0,225,2),scale=(s,1,1)):
            with g.part(rot=rz(-pi/2)):
                g.loft([(193,20,20),(196,21.7,21.7),(202,20,20),(219,17.8,17.8),
                        (241,15.17,15.17),(250,15,15),(253,13.33,13.33)],gold,n=22,phi=pi*.34)
                for x,r,shade in ((195,21,'gold'),(200,20.1,'bronze'),(247,14.986,'bronze'),(251,14.87,'gold')):
                    g.ring((0,x,0),r,1.581,shade,n=18,k=5,normal=D)
                # Raised paths twist around the sides of each gilt cuff.
                for j in range(5):
                    a=tau*j/5
                    path_=[]
                    for x,dx,r in ((200,-.23,20.89),(213,.16,18.79),(231,.36,16.63),
                                   (239,.21,15.91),(241,.03,15.76),(233,-.06,16.37),(229,.09,16.88)):
                        path_.append((sin(a+dx)*r,x,cos(a+dx)*r))
                    g.sweep(path_,[.7,2.117,1.36,1.16,.437],'gold',n=5,r=12)
        hand(g,i,76.68,34.417,22.231,skincoat,skincoat,nail='wine',rich=True)
    # Compress the fleshy base of the gripping thumb under the handle.
    pad=g.groups['Hands'][1].points
    pad[...,1]=225+(pad[...,1]-225)*.87
    g.socket('Light',(288,265,1),'Palm1')



def lower(g):
    trousers=Paint('slate','all',.936,1.128,1.131,filter=black)
    hide=Paint('wine','portrait',.981,1.268,1.127,filter=oxblood)
    with g.part('Trousers','Pelvis'):
        g.loft([(346,53,43,1),(365,61,45,1),(384,67,48,1),(410,70,50,-2),(428,56,47,-2),
                (439,32,33,1),(444,17,20,3)],trousers,n=23,power=.821)
        for i,s in enumerate(SIDES):
            names=legs(g,i,(38,399,0),(50,559,6),(62,706,0),(65,748,57))
            wt=gradient(1,(386,'Pelvis'),(441,names[0]),(532,names[0]),(580,names[1]))
            with g.part(weight=wt,scale=(s,1,1)):
                def folds(p,t,a):
                    strength=step(485,557,p.y)
                    p.y+=strength*(sin(2*a+t*18.13)*6.391+sin(5*a-t*13)*2.917)
                    p.x+=strength*sin(a*7+t*23.89)*1.967
                    p.z+=strength*cos(a*7+t*23.89)*2.397
                    return p
                g.loft([(386,29,38,0,33),(415,36,47,1,39),(449,38,47,2,41),
                        (467,40,44,2,42),(499,38,41,4,43),(519,34,41,5,45),
                        (535,33,39,4,48),(544,32,36,4,49),(554,35,37,5,50),
                        (562,29,32,5,51),(571,32,33,3,51),(578,29,32,3,52),
                        (588,34,34,3,53),(595,33,36,4,54),(603,29,33,3,55),
                        (611,22,25,3,55),(620,21,23,2,55)],
                       trousers,n=20,warp=folds,power=.886)
    for i,s in enumerate(SIDES):
        k=str(i)
        g.joint('Tail'+k,(s*42,396,0),'Pelvis')
        robe=gradient(1,(391,'Pelvis'),(515,'Tail'+k))
        with g.part('Leathers',robe,scale=(s,1,1)):
            for f in (-1,1):
                profile=[(351,61,47,2),(375,72,54,1),(399,81,61,0),
                         (424,86,67,-1),(458,92,68,-3),(498,99,69,-4),(538,108,71,-5)]
                def tailoring(p,t,k,a):
                    p.z*=f
                    p.x+=4.*sin(2*a)*t
                    p.y-=26.*sin(a)**1.691*step(.48,1,t)
                    if f<0:p.y-=12.18*t
                    return p
                shape=drape(g,profile,[.002,.01,.049,.084,.122,.184,.236],1.491,
                            hide,n=14,r=10,wt=robe,thickness=3.76,depth=2.3,folds=3,
                            trim=('leather',1.22),edge=('leather',.936),warp=tailoring,fitted=True)
                # The double row of darker piping wraps both edges of the split.
                g.line([shape(.937,j/14,-.161) for j in range(15)],.81,'leather',n=5)
                for a in (.086,.94):
                    g.line([shape(j*.937/13,a,-.16) for j in range(14)],.811,'leather',n=5)
                g.jewel(shape(.951,.054,-.62),2.436,'brass',n=7,depth=.761)


def saddle(p,n,u,v,c):
    energy=np.clip(c[...,0]*.643+c[...,1]*1.147,.231,1)
    tone=.737+.412*energy+.034*np.sin(58*v+1.964*np.sin(4*u))
    return np.array([.406,.24,.174])*tone[...,None]


def straps(g):
    pigment=Paint('leather','all',.943,1.346,1.12,filter=saddle)
    with g.part('Belts','Pelvis'):
        for j,(row,w,d,slope) in enumerate(((354,66,54,-7.),(362,69,59,9.),(382,77,64,9.94))):
            def band(jj,i,t,u):
                a=t*tau
                h=cos(u*tau)
                radial=3.711*signed(sin(u*tau),.47)+.294*9.416*signed(h,.421)
                return V((sin(a)*(w+radial),row+sin(a)*slope+9.914*signed(h,.42),
                          (d+radial)*cos(a)+2))
            g.patch(30,8,band,pigment,loop=True)
            if j:
                for u in (.079,.414):
                    g.line([band(0,0,k/32,u) for k in range(33)],.98,'leather',n=5)
            if j==1:
                buckle(g,(-5,row,66),11,9,hook=True,rot=rz(.14))
                g.sweep([(11,row+1,65),(28,row+4,62),(42,row+6,53),(51,row+7,46)],
                        [9,9,8,7.8,4,.72],pigment,3.44,n=8,r=9,power=.491)
                buckle(g,(22,row+3,64),4.186,9.96,rot=ry(.307)@rz(.134),metal='bronze')
                g.jewel((22,365.3,67.26),4.381,'brass',n=6)
            elif j==2:
                buckle(g,(21,row+3,68),10.216,10.891,hook=True,rot=ry(.241)@rz(.123))
                buckle(g,(-29,row-4,-62),10,10.861,rot=ry(pi-.47)@rz(-.1))
            for u in ((-.794,-.549,-.398,-.236,.081,.224,.631,.82,1.017,1.211) if j==2 else
                      (-.787,-.497,-.326,.054,.327,.614,.837,1.117)):
                p=band(0,0,u/tau,.25)
                g.oval(p,(1.611,1.716,1.487),'mouth',6,3)
        for j,(x,y,z,phi,depth) in enumerate(((31,390,63,.377,23),(66,392,43,.981,43),
                                               (29,390,-63,2.77,29))):
            with g.part(pos=(x,y,z),rot=ry(phi)@rz(-.121)):
                g.sweep([(0,-8,-3),(0,-11,6),(0,-7,11),(0,depth-4,9),(0,depth,6),
                         (0,depth-3,3),(0,depth-10,4)],6.331,pigment,3.63,n=8,r=14,power=.42)
                g.jewel((0,depth-11,13),2.146,'gold',n=6)
                strand=g.joint('Ring'+str(j),(0,depth-2,6),'Pelvis')
                with g.part(weight=strand):
                    buckle(g,(0,depth+6,6),7.37,8.17)
        g.sweep([(47,396,56),(63,418,53),(83,430,33),(93,435,2),(84,430,-31),
                 (55,411,-58),(38,397,-63)],7.78,pigment,2.41,n=8,r=17,power=.516)
    ochre=Paint('crimson','fb',.782,1.3,1.08,
        filter=lambda p,n,u,v,c:np.array([.862,.527,.19])*
                   np.clip(.46+c[...,0]*.81+.12*np.sin(v*18+17*u),.579,1.117)[...,None])
    # Ochre cloth runs down from the belt on her right and back into
    # a hitch. Two tails differ in length, cloth weight and timing.
    with g.part('Kerchief','Pelvis'):
        ribbon(g,[(-34,354,58),(-63,389,56),(-87,409,31),(-94,412,3),(-88,404,-31),
                  (-68,387,-53),(-41,357,-56)], [8,14,21,22,17,8],[6,9,11,8],ochre,
               rag=3,n=16,r=20,tilt=.291)
        g.oval((-42,358,58),(14,15,12),ochre,n=14,r=8,rot=rz(-.58))
        g.sweep([(-49,368,60),(-43,358,68),(-39,347,65),(-35,347,55)],
                [6.8,9,8.4,6],ochre,[4,6.3,5],power=.782,n=10,r=9)
        for i in range(2):
            name=g.joint('Lappet'+str(i),(-43,357,64),'Pelvis')
            pts=([(-44,359,63),(-57,387,61),(-61,422,56),(-65,442,55),(-68,458,57)] if i==0
                 else [(-41,356,64),(-43,367,74),(-45,395,76),(-42,408,79)])
            ribbon(g,pts,[4.961,11.347,15.637,17.713] if i==0 else [5.121,9.716,11.6],
                   [5,7.147,7.94],ochre,n=17,r=13,folds=3,tilt=.31 if i else -.471,rag=5,
                   wt=lambda t,p:bind('Pelvis',name,step(.03,.61,t)))



def boots(g):
    buff=Paint('leather','all',.958,1.128,1.061,filter=lambda p,n,u,v,c:saddle(p,n,u,v,c)*.692)
    guard=Paint('brass','front',.889,1.424,1.169,filter=patina)
    for i,s in enumerate(SIDES):
        k=str(i)
        wt=gradient(1,(681,'Shin'+k),(716,'Foot'+k))
        with g.part('Boots',wt,scale=(s,1,1)):
            def crinkle(p,t,a):
                p.y+=step(.3,.62,t)*step(1.,.79,t)*(4.73*cos(2*a+t*14)+1.61*sin(a*7-t*14))
                return p
            g.loft([(602,24,27,2,55),(610,29.3,31,2,56),(625,30,31,2,57),
                    (643,26,28,2,58),(661,23,26,2,60),(679,19,21,1,61),
                    (686,21,23,1,61),(691,18.3,19.5,1,62),(697,21,23,2,62),
                    (702,19,21,2,62),(708,19,23,4,62),(719,20,26,6,63),(730,21,28,7,64),
                    (742,20,26,7,64),(750,18,24,7,64)],buff,n=16,warp=crinkle,power=.886)
            g.loft([(600,30,33,1,55),(603,32,35,1,55),(608,33,34,2,56),(624,35,35,2,57),
                    (630,35,35,2,57),(634,33,34,2,57)],
                   Paint('leather','all',.983,1.237,1.1,filter=saddle),n=18,power=.912,
                   warp=lambda p,t,a:p+D*(4.161*cos(a-.1)+2.17*cos(a*3+1.6*t)))
            g.ring((57,628,2),(35.2,36.64),1.338,'leather',n=20,k=5)
            g.loft([(607,11,3,36,55),(610,14,4,37,55),(632,11,5,38,57),
                    (638,9,3,37,58),(646,1,2,35,59)],guard,n=12,power=.543)
            for d in SIDES:
                g.line([(55+d*12,611,40),(57+d*9,636,41),(59,645,36)],
                       [1.73,1.486,.711],'gold',n=5,r=6)
                g.leaf([(58,636,43.06),(54,625,43.3),(58+d*7,615,43)],
                       1.961,'gold',n=5,r=5)
                g.line([(57+d*27,634,5),(60+d*22,671,5),(62+d*20,689,4),
                        (62+d*21,705,3),(64+d*20,737,3)],1.41,'leather',n=5,r=8)
        with g.part('Boots','Foot'+k,(s*62,706,0),scale=(s,1,1),rot=ry(s*.179)):
            g.sweep([(0,28,-24),(0,23,-15),(0,19,-2),(0,20,14),(0,25,26),(0,30,41),
                     (0,35,55),(0,37,65)], [14,19,20,21,21.5,23,22,12],buff,
                    [12.4,19.1,24.51,22.17,17.386,13,9,7],up=D,r=13,n=16,power=.679)
            g.loft([(37,18,20,-4),(44,20,21,-4),(53.71,19,20,-4)],'onyx',n=14,power=.648)
            g.sweep([(0,42,-25),(0,42,-16),(0,42,3),(0,42,23),(0,45,36),
                     (0,49,53),(0,49,63),(0,47,70)],[11,20,20.8,20.7,23.7,24,21,9],
                    'onyx',5.067,up=D,r=15,n=14,power=.537)
            g.sweep([(0,32,41),(0,33,45),(0,34,53),(0,35,61),(0,36,65),(0,39,69)],
                    [22.38,23.61,23.95,21.86,17.31,9.21],guard,[14.68,15.93,13.97,11.343,10.36,6.17],
                    up=D,r=9,n=14,power=.746)
            g.sweep([(-20,41,23),(-21,18,21),(-16,6,21),(0,-.8,22),(16,6,21),(21,18,21),
                     (20,41,23)],3.142,guard,10.,r=15,n=10,power=.582,up=Z)
            for d in SIDES:g.jewel((d*18.54,6.7,29.3),2.19,'gold',n=6)



# Local coordinates of the cross-section centred in her closed hand.
CLASP=V((-22,17.16,0))
RADIUS=6.171
CROWN=226


def forge(g):
    point=g.bones['Palm0'][0]+CLASP
    g.joint('Forge',point,'Palm0')
    g.socket('Forge',(point.x,point.y,point.z+CROWN),'Forge')
    with g.part('Haft','Forge',point):
        g.sweep([(0,0,-66),(0,0,-44),(0,0,-23),(0,0,0),(0,0,23),(0,0,63),
                 (0,0,116),(0,0,181),(0,0,218)],
                [8.14,8.36,RADIUS,RADIUS,RADIUS,9.361,10.184,10.931,9.413],
                'leather',n=14,r=22,up=D)
        for z,r,h in ((-59,8.,6),(-49,8.,3),(-26,7.,1.4),(28,7.,1.7),(47,8.,4),
                      (74,9.,2),(116,10.,5),(177,10.4,6),(188,12.,4)):
            g.ring((0,0,z),r,(1.89,h),'brass',normal=Z,k=5,n=10,power=.642)
        for j in range(3):
            with g.part(rot=rz(tau*j/3)):
                g.line([(0,8.44,78),(5.4,8.33,91),(1.2,9.5,102),(.7,10,110)],
                       [2.28,1.97,1.28,.37],'gold',n=6,r=8)
                for e in SIDES:
                    g.sweep([(0,10,120),(6.1*e,8.6,144),(0,10.74,167)],
                            [.713,2.117,1.71,.56],'brass',n=5,r=6)
        g.jewel((0,0,-66),10.137,'gold',n=9,depth=1.28)
    with g.part('Anvil','Forge',point+Z*CROWN,rot=ry(-pi/2)):
        # Blued steel with two bright wrapped ends. The sun's relief
        # echoes the crest, the earring and the maker's leather apron.
        g.loft([(-68,21,24),(-65,31,34),(-61,33,36),(-54,34,37),
                (-45,32,35),(-21,32,35),(0,33,35),(21,32,35),(45,32,35),
                (54,34,37),(61,33,36),(65,31,34),(68,21,24)],
               'steel',n=16,power=.31)
        for s in SIDES:
            with g.part(scale=(1,s,1)):
                g.loft([(43,33,36),(47,35,38),(53,34,37),(60,35,38),
                        (65,32,35),(69,29,30),(70,23,24)],
                       'brass',n=16,power=.344)
                g.loft([(68,24,24),(69,27,28),(73,24,25)],'onyx',n=12,power=.329)
                g.loft([(48,34,37),(51,36,39),(59,36,39),(61,34,37)],
                       'bronze',n=12,power=.429)
            with g.part(rot=ry(0 if s==1 else pi)):
                with g.part(pos=(0,0,35)):
                    sun(g,32.96,12,'gold','brass')
                    g.jewel((0,0,6.1),5.11,'flame',n=10)
                for r in SIDES:
                    g.line([(28*r,-53,33),(28*r,-41,34),(27*r,0,34),
                            (28*r,41,34),(28*r,53,33)],3.16,'gold',n=6,r=6)
                    for h in SIDES:
                        g.leaf([(0,43*h,36),(15*r,38*h,36),(27*r,29*h,34)],3.91,
                               'gold',n=5,r=4)
                        g.jewel((21*r,55*h,39),3.347,'gold',n=5)
                for v in (-1,1):
                    g.line([(-24,43*v,34),(-12,39*v,36),(0,36*v,36),(12,39*v,36),
                            (24,43*v,34)],1.911,'brass',n=6,r=8)
                g.line([(33,-45,0),(35,-25,-22),(34,0,-27),
                        (35,25,-22),(33,45,0)],2.231,'brass',n=6,r=8)



def balance(p,tilt,turn,lean):
    # Solve the grip from the resting point just above the shoulder.
    # Roll goes into the forearm, leaving the wrist free to hinge.
    R=q(10.21+tilt,37.71+turn)
    shaft=R@(-Z)
    finger=(D-shaft*shaft.y).normalized()
    palm=axes(-finger,shaft.cross(-finger),shaft).to_quaternion()@q(z=-2.41+lean)
    h=V((-24,27.7,10))
    wrist=h-shaft*68.-palm@V((CLASP.x,-CLASP.y,CLASP.z))
    target=mirror(-1,wrist/176.89)
    pole=(.421,-1.,-.24)
    p.arm(0,target,pole)
    goal=p.world('Clav0')[0]@palm
    roll=(p.world('Palm0')[0].inverted()@goal).to_swing_twist('X')[1]
    p.arm(0,target,pole,roll*180/pi)
    p.place('Palm0',rotation=goal)
    p.set('Forge',z=86.)
    for j in range(4):
        p.set('Digit0_'+str(j),y=-(j-1.42)*1.5,z=57.31-j*1.737)
        p.set('Digit0_'+str(j)+'End',z=81.683-j*.137)
    thumb=V((-.409*76.68,-.254*22.231,.239*34.417))
    p.set('Thumb0',rot=thumb.rotation_difference(V((-31.84,-7.41,9.7))))


def perform(p,t,clip):
    a=tau*t
    idle=float(clip=='Idle')
    gift=float(clip=='Gift')
    breath=sin(a)*idle
    rise=cos(a)*idle
    beat=sin(2*a+.13)*idle
    lift=gift*step(.089,.492,t)*step(.972,.658,t)
    regard=gift*step(.024,.27,t)*step(.574,.354,t)
    draw=gift*pulse(t,.024,.167,.331)
    nod=gift*pulse(t,.459,.62,.771)
    cast=gift*pulse(t,.286,.41,.534)
    back=gift*pulse(t,.644,.812,.973)
    grin=pulse(t,.27,.39,.631)*idle
    p.set('Pelvis',-.211-.427*breath,6.61-1.616*rise-3.98*lift,
          2.71-.437*breath-1.836*lift,p=(-.013+.011*rise+.017*lift,-.006-.007*draw+.004*breath,.006*lift))
    p.set('Spine',-1.133+.74*rise+2.661*draw+1.663*lift,-1.617+1.041*breath-4.01*lift,
          -1.216+.475*beat+1.61*lift)
    p.set('Chest',-2.321-1.04*breath-4.117*cast+1.217*nod,3.376+1.77*rise-6.342*lift+2.343*regard,
          2.714+1.13*rise-2.723*lift)
    p.legs(dx=.016,dz=.041)
    p.set('Neck',-1.17+.77*beat+3.513*regard+2.121*nod,-4.631+1.92*beat+6.84*regard+6.136*lift,
          -1.691+1.027*rise)
    p.set('Head',-3.737+1.714*breath+1.61*grin+9.34*regard+3.346*nod-3.461*cast+2*back,
          -4.113+3.771*beat+8.171*grin+12.483*regard+3.171*lift-3.913*cast+4.481*back,
          -6.841-.927*rise-2.316*grin+5.537*lift+1.837*regard-2.217*back)
    wink=idle*(pulse(t,.029,.047,.079)+pulse(t,.598,.614,.646))
    blink(p,wink+gift*(pulse(t,.062,.093,.149)+pulse(t,.581,.614,.683)),4.127)
    for i,s in enumerate(SIDES):
        k=str(i)
        p.set('Brow'+k,z=s*(1.17+2.414*grin+3.1*draw+3.79*cast),
              p=(0,.00037*rise+.00178*grin+.001236*cast+.001816*lift*i,0))
        p.set('Sun'+k,3.41*beat+3.613*grin-6.371*lift+4.786*regard-3.896*nod,
              -3.482*beat+4*s*breath+3.417*cast,2.733*beat+4.253*lift-5.478*regard)
        p.set('Spiral'+k,-1.771*beat+2.137*breath-3.843*regard-2.391*nod,
              1.73*breath+1.31*rise+3.947*lift,s*(1.736*rise+2.351*grin))
    p.set('Lip',.481*breath+2.18*grin+1.622*cast,p=(0,.000273*beat+.000497*lift,.00018*lift))
    # Carry the curls with the shoulders and let the loose ends lag.
    p.place('Curl',rotation=p.world('Chest')[0]@q(1.37*beat-2.31*draw+2.31*cast,-1.57*rise,-1.179*beat))
    p.set('Fall',1.437*breath-3.614*cast+2.417*back,-2.61*beat+3.611*lift,1.617*rise+3.1*draw)
    p.set('Tips',2.241*rise+3.147*lift-4.44*back,2.17*breath+2.48*back,2.217*beat-3.11*cast)
    for i,s in enumerate(SIDES):
        k=str(i)
        p.place('Flank'+k,rotation=p.world('Chest')[0]@q(2.17*beat-2.71*lift,1.339*rise+1.94*regard,
                                                          1.429*breath+.716*draw))
        p.set('Wave'+k,2.13*breath+1.19*s*beat+2.787*regard-2.381*nod,1.347*beat+3.18*cast,
              s*(1.397*beat+2.31*lift))
        p.set('Spray'+k,2.617*rise+2.317*beat-3.441*regard+3.81*lift,2.11*rise-2.891*cast,
              s*(2.341*breath-3.71*draw+1.799*back))
        p.set('Lappet'+k,-1.36*rise-2.13*lift-1.67*back,3.47*beat-4.32*lift,
              1.34*breath+2.71*cast+1.899*draw)
        p.set('Tail'+k,.587*rise-1.11*lift,.791*beat-1.51*cast,s*(1.31+.51*breath+1.19*draw))
    for j in range(3):
        p.set('Ring'+str(j),2.531*beat+3.986*cast-6.016*nod,
              -.931*breath+3.221*draw,2.27*rise+2.58*lift+3.97*draw)
    p.set('Clav0',-1.117-.737*lift,2.836+1.491*rise+1.998*lift,-4.717-.931*breath-2.831*lift)
    balance(p,1.096*rise+2.17*lift-1.791*nod,1.491*breath-3.11*regard+3.86*cast,
            1.861*beat+1.91*back)
    p.set('Clav1',1.481*breath+1.837*lift,-1.171-1.416*beat-7.681*lift,.931+1.727*breath+2.537*lift)
    p.arm(1,(.22+.041*beat-.154*lift-.164*regard+.119*cast,
             -.669+.021*rise+.468*lift-.046*draw+.033*cast,
             .443+.041*breath+.369*lift-.099*regard+.073*cast+.044*grin),
          (.791,-.641,-.34),-47.6-56.77*lift-17.41*regard+7.61*grin,
          (-2.67+2.48*breath,-3.47-14.44*lift,4.31+2.13*beat+7.41*regard+7.37*cast))
    p.grip(1,.304+.069*beat+.297*draw+.071*grin-.197*lift-.121*cast,3.37+3.19*lift+2.53*cast)


def make():
    g=base()
    face(g)
    hair(g)
    diadem(g)
    shroud(g)
    sinew(g)
    lower(g)
    straps(g)
    boots(g)
    forge(g)
    for name,length in (('Idle',4.6),('Gift',2.8)):
        g.clips[name]=length,lambda p,t,name=name:perform(p,t,name)
    return g
