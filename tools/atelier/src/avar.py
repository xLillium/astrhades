"""Avar, the Sun Eater. The sweeping wing line of a hieroglyph and the
profile of the jackal in the eclipse triptych. Everything is articulated in
the same space as the other guardians. Release falls at the half-beat.
"""
from forms import *
from anatomy import *
from animation import pulse, value, q


def sable(p,n,u,v,c):
    # Bronze and linen cross the upper arm in the source paintings.
    # Give a dark umber undertone to the thinner planes of the skin.
    hue=c[:,:,0]-c[:,:,2]
    black=np.clip(c.mean(axis=2),.061,.342)
    blue=black[...,None]*np.array([.903,.887,1.022])
    k=np.clip((.118-hue)*14,0,.81)[...,None]
    return (blue+(np.minimum(c,.346)-blue)*k)*(1.-np.clip((hue-.066)*1.76,0,.49)[...,None])


def amber(p,n,u,v,c):
    v=np.clip(.43*c[:,:,1]+.5*c[:,:,0]+.12,.286,.991)
    return np.stack((v,np.clip(v*1.013-.144,.192,.884),v*.64-.118),axis=2)


def base():
    g=Studio('avar',800,31,785,3.2,100000,atlas=3072)
    g.view['left']=(408,1,0)
    g.view['right']=(392,1,0)
    g.radius=.604
    g.capsule_height=3.
    trunk(g,(0,437,0),(0,379,-4),(0,314,-5),(0,252,-2),(0,191,9),(0,176,35))
    g.socket('Breast',(0,296,77),'Chest')
    g.socket('Sun',(0,122,55),'Head')
    return g


def face(g):
    # The outer planes break below the temple. The lower jaw pivots
    # beneath the zygoma, independently of the long, tapering bridge.
    silk=Paint('slate','all',.936,1.884,1.23,filter=sable)
    muzzle=Paint('slate','lr',.963,1.843,1.216,filter=sable)
    with g.part('Effigy','Head'):
        def sculpt(v,t,a):
            x=abs(v.x)
            eye=exp(-((x-17)/8.33)**2-((v.y-176)/6)**2)
            stop=exp(-((v.y-166)/9.3)**2)
            v.z+=max(0,cos(a))*(3.25*stop-4.1*eye+.753*cos(a*7))
            return v
        g.loft([(142,7,18,14),(145,18,29,14),(150,24,33,16),
                (157,28.76,35.27,19),(164,31,37.83,20),
                (170,31.7,36.73,21.64),(175,30.54,34.21,21.02),
                (180,30.82,34.46,21),(185,31.047,34.71,22.69),
                (191,29.45,35.83,20.36),(197,28.6,32.36,20.08),
                (205,24.76,27.47,20.06),(211,19.84,20.67,22.58),
                (214,10.05,14.61,21.74)],silk,n=36,warp=sculpt,power=.911)
        with g.part('Muzzle',pos=(0,0,0),rot=axes(X,Z,-D)):
            g.loft([(34,21,15.3,-191.4),(43,21.8,16.9,-192),
                    (52,19.9,17.33,-191.37),(58,17.26,16.63,-191.52),
                    (64,15.05,15.18,-192.31),(71,13.43,13.8,-194.92),
                    (78,12.58,12.49,-198.14),(84,12.94,11.38,-201.27),
                    (91,12.36,9.49,-204.28),(96,9.42,7.77,-204.78),
                    (101,6.17,4.27,-204)],muzzle,n=24,power=.859)
            g.loft([(94,7.16,4.46,-204.02),(96.8,9.39,5.51,-203.38),
                    (100,8.29,5.53,-203.74),(102.8,6.04,4.17,-203.22),
                    (103.52,4.14,2.77,-202.28)],'onyx',n=16,power=.797)
        g.joint('Jaw',(0,201,23),'Head',tail=(0,216,90))
        g.socket('Howl',(0,215,97),'Head')
        with g.part('Muzzle','Jaw',rot=axes(X,Z,-D)):
            g.loft([(24,15,7.21,-203),(35,18.3,9.59,-204.1),(49,16,6.74,-205.22),
                    (58,13.21,4.87,-207.44),(64,12.15,4.47,-209.28),
                    (77,11.97,4.85,-212.36),(84,11.7,5.31,-214.17),
                    (90,10.26,4.86,-214.28),(96,7.55,3.24,-212.08),
                    (98,3.1,1.72,-211.84)],muzzle,n=22)
            g.oval((0,69,-208.78),(11.51,25.46,4.66),'mouth',14,6)
            g.oval((0,73,-210.7),(7.29,16.9,3.64),'wine',12,5)
        for i,s in enumerate(SIDES):
            k=str(i)
            with g.part(scale=(s,1,1)):
                with g.part('Muzzle'):
                    g.oval((4.12,203.27,102.559),(2.72,1.52,1.023),'void',10,5,rot=rz(.281))
                    g.line([(5.92,206.72,100.96),(6.74,204.47,101.95),
                            (5.21,202.49,103.14),(2.92,202.41,103.28)],
                           [.216,1.036,.763,.173],'slate',n=6,r=5)
                    g.line([(0,211.1,97.7),(7.72,212.42,96.2),(11.32,213.69,90),
                            (12.52,210.77,78),(13.48,207.1,68),
                            (15.22,206.29,57),(17.16,207.18,54)],
                           [.718,1.27,1.316,1.13,.181],'void',r=12)
                    g.line([(6,184,63),(6.74,191.56,77),(7.34,196.61,84),(8.64,199.54,91)],
                           [.571,1.22,.381],'slate',r=7)
                    for x,y,z,d in [(10.42,211.9,84,5.12),(11.09,209,77,2.78),(12.47,208.3,71,2.37)]:
                        g.sweep([(x,y-1.6,z),(x+.14,y+d*.61,z-.39),(x,y+d,z-1.27)],
                                [1.32,.877,.087],'bone',r=4,n=6)
                # Inner brow leans into the bridge. The dark orbital shelf
                # catches a thin glint above the inset molten eye.
                g.sweep([(4,181,57.5),(9.72,169.7,59.7),(21.64,163.37,50.9),
                         (28.97,162.03,39.12),(30.36,165.63,31.7)],
                        [1.22,4.87,5.64,4.04,.94],silk,[1.72,4.77,6.88,3.4,.33],n=12,r=11)
                g.sweep([(9.46,181.6,56.9),(16.99,186.63,52.4),(25.92,184.69,44.31),
                         (30.40,177.73,33),(29.07,171,24.86)],
                        [1.48,4.18,4.34,2.92,.49],silk,n=12,r=9)
                with g.part('Sunfire',pos=(17.41,176.39,51.31),rot=ry(.536)@rz(-.338)):
                    g.oval((0,0,0),(10.41,5.14,3.64),'void',n=14,r=7)
                    g.oval((.78,.42,2.97),(6.63,2.048,1.71),'flame',n=14,r=5)
                    g.oval((.642,.46,4.127),(3.23,1.51,.888),'bright',n=10,r=5)
                    g.sweep([(-9.43,-.29,2.1),(-3.17,-2.16,3.62),(3.17,-2.02,3.87),
                             (10.4,-3.69,.99)], [.553,1.341,1.47,.359],'onyx',n=7,r=7)
                    g.socket('Eye'+k,(.21,0,5.1),'Head')


def crown(g):
    # The ears do not join the cloth. Each has a rolled rim with a concave
    # centre. Fold them slightly back on takeoff, then track the player.
    leather=Paint('slate','portrait',.918,1.595,1.198,filter=sable)
    with g.part('Ears','Head'):
        for i,s in enumerate(SIDES):
            key=g.joint('Ear'+str(i),mirror(s,(27,158,13)),'Head',tail=mirror(s,(25,68,18)))
            with g.part(weight=key,scale=(s,1,1)):
                def fold(v,t,a):
                    front=max(0,cos(a))
                    v.z-=front**5*10.4*sin(t*pi)**.79
                    v.x+=front*3.1*sin(t*pi)
                    return v
                g.loft([(68,.39,.45,18.1,25.1),(71,1.46,2.1,17.1,25.6),
                        (79,2.38,4.7,16.9,26.8),(92,4.21,6.11,14,28.27),
                        (111,7.77,9.69,12.41,29.03),(126,10.74,13.43,11.36,30),
                        (141,13.61,16.84,10.7,30.52),(151,12.43,15,12.61,29.4),
                        (161,8.94,12.07,15.36,27.7),(169,3.8,6.73,15.1,27.1)],
                       leather,n=19,warp=fold)
                g.sweep([(30.1,158,25.6),(39.51,142,24.07),(37,125,18.54),
                         (31.7,100,18),(26.53,76,19.8)],
                        [2,3.6,1.97,1.54,.12],leather,n=8,r=11)
                g.sweep([(22,154,23.2),(21.72,141,23.2),(22.58,124,20),
                         (24.04,98,19.2),(25.69,73,18.36)],
                        [2.41,2.61,2.08,1.17,.23],leather,n=7,r=10)
                g.sweep([(27.31,153.7,24.5),(30.43,142.54,21.41),(31.2,128,16.45),
                         (28.18,102,17.41),(26.9,81,18.68)],[2.5,6.9,5.1,3.36,.213],
                        'onyx',[3.31,2.72,2.05,.972,.17],n=7,r=9)
                for j in range(3):
                    g.leaf([(26.8+j,156-j*3,26),(27.1+j*2,149-j*2,26),
                            (25.8+j*4,139-j*4,23.81)],2.61,leather,r=6)
    with g.part('Eclipse','Head'):
        # The lower point of the circlet frames the stop of the muzzle.
        g.oval((0,148.4,32.66),(22.19,7.13,15.92),'slate',n=16,r=6)
        g.oval((0,124.4,47.41),(14.29,14.18,4.12),'bronze',n=21,r=7)
        g.oval((0,124.44,49.16),(12.48,12.49,5.17),'gold',n=20,r=8)
        g.ring((0,124.2,48.81),13.1,(1.78,1.204),'gilt',normal=Z,n=26,k=6)
        g.jewel((0,124.42,53.01),5.24,'bright',n=10,depth=.46)
        for i,s in enumerate(SIDES):
            with g.part(scale=(s,1,1)):
                g.line([(0,157,60.43),(12,147.2,51.58),(21.45,146.83,39.17),
                        (30.4,156,24.17),(34.08,172.71,14.82)],
                       [2.36,3.24,2.44,2.62,3.62],'gold',n=7,r=11)
                g.sweep([(3.12,146.89,46.2),(6.09,140.21,47.57),(15.68,134.26,48.21),
                         (16.71,122.11,47.44),(11.97,107.74,47.24),(14.61,95.3,46.97)],
                        [3.23,4.11,2.19,1.78,1.79,.16],'gold',n=8,r=15)
                g.line([(0,163.33,60.21),(7.02,156.79,59.15),
                        (10.91,143,54.89),(17.36,137.51,49.71)],[1.04,2.38,1.9,.35],
                       'gilt',n=6,r=8)
                g.jewel((33.29,173.87,14.7),8.06,'gold',normal=(.94,0,.331),n=11)
        g.sweep([(0,137,46),(0,144,50),(0,154,58.4),(0,162.78,60.1)],
                [4.23,8.58,5.06,.344],'brass',[2.86,3.13,1.61,.71],n=6,r=6,power=.684)
        g.line([(0,137,50),(0,143,52.61),(0,154,60.44),(0,161,61.29)],
               [.46,1.86,.36],'gilt',r=6)
    # The gold stripes continue with constant height around the back of
    # the crown. Increase the stripe width slightly down the lappets.
    weight=gradient(1,(178,'Head'),(214,'Neck'),(254,'Chest'))
    def linen(p,n,u,v,c):
        dark=np.clip(c.mean(axis=2)*.34+.088,.092,.222)
        bright=np.clip(c.mean(axis=2)*.45+.53,.51,.951)
        s=p[:,:,1]-142.8+3.1*np.cos(p[:,:,0]*.026)+np.minimum(-n[:,:,2],.0)*2.42
        edge=np.cos((s/14.42+.03)*tau)
        k=(np.clip(.47+edge*7.9,.0,1.))[...,None]
        return (dark[...,None]*np.array([.819,.79,.875]))*(1-k)+bright[...,None]*np.array([1.116,.855,.473])*k
    with g.part('Nemes',weight):
        # The pleated flanks fall over a smaller central black cloth.
        g.loft([(139,4.61,5,14),(141,14.6,18.92,12.92),(147,24.68,27.9,12.61),
                (157,30.04,32.84,10.8),(167,30.55,32.7,8),(181,26,28.3,-1),
                (202,26.7,24,-3.96),(220,30.17,25.42,-5.64),(230,32,28.39,-5)],
               Paint('slate','fb',.966,1.32,1.09,filter=linen),n=27)
        def hem(k,a):
            return 29*exp(-((k-.5)/.269)**2)
        def angle(v,t,k,a):
            v.y-=5.22*(1-abs(sin(a)))**2*sin(pi*t)
            return v
        panel=drape(g,[(149,24,29,14),(170,34,41,12),(188,43,47,10),
                        (210,53.62,51,6),(237,66.4,53.81,1.6)],
                    [.992,1.16,.997,.813,.7],[tau-.992,tau-1.16,tau-.997,tau-.813,tau-.7],
                    Paint('slate','portrait',.97,1.548,1.13,filter=linen),
                    n=29,r=16,folds=6,depth=[.2,.7,1.39,3],thickness=3.12,
                    warp=angle,trim=('gold',1.506),edge=('brass',1.457),hem=hem,fitted=True)
        for i,s in enumerate(SIDES):
            with g.part(scale=(s,1,1)):
                line=[(30.61,166.4,16.89),(32.69,185.1,28.17),(34.23,200.3,35),
                      (35.98,220.33,37.88),(37.41,242.66,47.75),
                      (37.86,262.27,55.69),(37.87,273.43,57.19)]
                def face_band(v,t,a):
                    v.y-=abs(v.x-37.87)*.12*t+(v.x-37.87)*.387*t
                    return v
                def stripe(p,n,u,v,c):
                    x,y,z=p.transpose(2,0,1)
                    band=np.cos((y+(abs(x)-36)*.296+2*cos(.6))/19.43*tau)
                    k=np.clip((band+.04)*5.7+.51,0,1)[...,None]
                    return (1-k)*np.array([.139,.112,.129])+k*np.array([.88,.689,.389])
                g.sweep(line,[3.31,5.42,7.27,8.76,9.47,11.83,10.96],
                        Paint('slate','fb',1,1.66,filter=stripe),
                        [4.3,6.11,5.4,5.21,5.02,3.72,2.8],power=.583,n=13,r=16,warp=face_band)
                for t in SIDES:
                    g.line([V(x)+V((t*w,-t*j*.49,3.31 if j<6 else 2.013))
                            for j,(x,w) in enumerate(zip(line,(3,5.1,6.92,8,9.11,10.81,10.39)))],
                           [1.32,1.42,1.14],'gold',r=11)
                g.line([(27.31,276.8,60),(38.21,273.33,60.28),(48.05,269.62,59.7)],1.74,'gilt',n=6)
        g.sweep([(0,207,-36),(0,237,-50.13),(0,264,-58.56),(0,295,-59),
                 (0,321,-55),(0,329,-53)],
                [26.31,22.94,14.72,10.63,9.1,2.13],
                Paint('slate','fb',1.,1.24,1.2,filter=linen),
                [6.82,9.19,8.41,7.32,5.73,3],n=13,r=13,power=.736)


def torso(g):
    spine=gradient(1,(223,'Neck'),(251,'Chest'),(322,'Chest'),(352,'Spine'),
                   (374,'Spine'),(413,'Pelvis'))
    muscle=Paint('slate','all',.949,1.176,1.146,filter=sable)
    front=Paint('slate','fb',.965,1.241,1.146,filter=sable)
    with g.part('Hide',spine):
        def contour(v,t,a):
            x=abs(v.x)
            rib=step(414,353,v.y)*step(289,317,v.y)
            v.z-=4.2*cos(a)*exp(-(x/5.73)**2)*step(412,333,v.y)
            v.z-=max(0,cos(a))*7.12*step(334,280,v.y)
            v.z+=rib*(1.71*cos(a*8)+.94*cos(a*12)+.891*cos(v.y*.323))
            return v
        g.loft([(202,19,23,14),(211,25,26,10),(226,26.24,29,9),
                (242,33.11,35.42,3.8),(255,51.25,43.04,.16),(264,77.4,49,-2.62),
                (278,92.65,52.7,-1.16),(295,90.13,55.71,-.73),
                (307,82.04,59.15,3.46),(323,78.91,56.68,6.35),
                (336,72.42,52.31,5.61),(351,65.94,48.73,3.91),
                (366,59.82,44.13,2.7),(379,56.11,41.73,2.84),
                (394,53.42,40.86,3.26),(408,54.47,44.15,2.82),
                (424,60.43,43.28,-1.22),(435,63.7,44.6,-2.94),(457,55.8,43.31,-5.11),
                (468,38.67,28.85,-6.61)],muscle,n=36,power=.931,warp=contour)
        for s in SIDES:
            with g.part(scale=(s,1,1)):
                g.sweep([(2,296,51),(14,303,56.4),(37,303,51.23),(59,295,39.6),
                         (76,282,29.3),(88,279,17.81)],[12.9,24,28,21,15,8.3],front,
                        [9,13,16,15,10,5],power=.835,n=16,r=12,
                        warp=lambda v,t,a:v-Z*(step(329,281,v.y)*(8.31+4.34*step(5,58,v.x))))
                for j in range(3):
                    g.oval((17.84-1.42*j,337+20*j,49-5.3*j),(15.3-1.23*j,14.06,9.79),front,
                           13,7,power=.81,rot=ry(.244)@rz(-.383))
                    g.sweep([(38,357+j*15,35.54-j*4.29),(49.87,343+j*16,36.07-j*5.26),
                             (68-j*3.13,326+j*16.1,14.36)],
                            [2.77,9.13,7.23,1.87],front,n=10,r=6)
                g.sweep([(44,383,10),(51,359,9.74),(61,335,-1.63),(78,313,-2)],
                        [2,11.3,15.4,10.8],muscle,[11.3,23.1,28,16.3],r=10,n=12)
                g.sweep([(7,262,-34),(31.32,283,-39),(61.07,297,-27.86),(83,301,-26.91)],
                        [12.93,31.27,29.9,11.4],front,[4.27,13.3,11.23,4],n=12,r=10)
                g.sweep([(13,384,-33),(29.36,353,-36.57),(50.76,323,-35.28),(67,307,-21.03)],
                        [1.32,20.72,22.53,7.44],front,[3.14,8.41,12.29,1.15],r=10,n=12)


def usekh(g):
    # The collar is made of nested concave bands. The bars between them
    # expand radially like the rays in the eclipse behind the jackal.
    def surface(t,a,standoff=0):
        s,c=sin(a),cos(a)
        y=248.3+6.6*max(0,c)+3.6*c*c
        y+=t*(14.3+38.5*c*c+4.8*max(0,c))-12.77*s*s+standoff*.25
        bow=6.57*sin(pi*clamp(t))
        return V(((48+51.4*t+standoff)*s,y,(41.7+27.71*t+bow+standoff)*c+4))
    def border(t,r,ink,z=0):
        g.line([surface(t,tau*i/52,z) for i in range(53)],r,ink,n=7)
    def plate(t1,t2,x1,x2,shade,h,base=-.76,w=11,steps=6):
        def segment(j,i,t,u):
            k=i if i<=w else 2*w+1-i
            return surface(blend(t1,t2,t),blend(x1,x2,k/w),h if i<=w else base)
        g.patch(steps+1,2*(w+1),segment,shade,lining=True)
    with g.part('Usekh','Chest'):
        for i in range(4):
            plate(0,1.02,pi*i/2,pi*(i+1)/2,Paint('brass','fb',.726,1.083,1.011,filter=amber),
                  0,-4.64,w=14,steps=6)
            plate(.683,.966,pi*i/2,pi*(i+1)/2,'slate',1,.195,w=13,steps=3)
        for j in range(46):
            a=tau*j/46
            plate(.692,.969,a-.0284,a+.0284,'gold' if j%2==0 else 'brass',1.68,.7,w=1,steps=2)
            if j%2==0:
                g.line([surface(t,a,1) for t in (.20,.37,.659)],.951,'bronze',n=5)
        for t,r,shade,z in ((0,1.944,'gilt',.016),(.148,1.596,'bronze',.73),(.612,1.94,'gilt',1.04),
                                (.659,1.86,'brass',.916),(.994,2.62,'gold',-.45)):
            border(t,r,shade,z)
        g.jewel((0,295.6,69.12),18.069,'brass',normal=(0,-.21,1),n=19)
        g.oval((0,295.3,73.91),(13.5,13.325,7.37),'gold',18,8)
        g.ring((0,295.29,73.66),13.56,(1.33,1.73),'gilt',normal=Z,n=24)
        g.jewel((0,295.3,80.39),6.026,'bright',n=9,rim='brass',depth=.352)
        for x in (-1,0,1):
            g.sweep([(x*6.37,310.5,71.06),(x*8.46,321.33,71.61),
                     (x*9.15,331.1,69.83),(x*7.14,343-5.17*abs(x),65.71)],
                    [2.913,4.32,5.33,.26],'gold' if not x else 'brass',
                    [1.44,2.32,1.97,.29],r=6,n=6,smooth=False)
        for i,s in enumerate(SIDES):
            with g.part(scale=(s,1,1)):
                for j in range(3):
                    for k in range(5-j):
                        x,y=64+3.26*k+7*j,289-4.43*k-2*j
                        z=47-1.367*k-3.98*j
                        g.leaf([(x,y,z),(x+18-j*1.1,y+7.13,z-2.03),
                                (x+36.33-.96*j,y+18.47-k*3.178,z-11.18)],
                               5.37,'brass' if j==0 else 'gold' if j==1 else 'gilt',
                               n=6,r=6,thick=.426)


def sleeves(g):
    skin=Paint('slate','fb',.96,1.121,1.164,filter=sable)
    metal=Paint('brass','fb',.976,1.232,1.169,filter=amber)
    for i,s in enumerate(SIDES):
        names=arms(g,i,(46,272,-3),(88,294,-12),(168,307,-7),
                   (245,316,-2),(275.12,319,1.13))
        wt=rolling_arm(g,i,names,23)
        clav,bicep,forearm,palm=names
        # The arm has a dorsal ridge above the elbow and a fuller flexor
        # surface. Run the final loops well into the pad of the palm.
        with g.part('Arms',wt,scale=(s,1,1)):
            def twist(v,t,a):
                v.y-=step(.85,.51,t)*(1.23*cos(a*3+1.86*t)+2.41*sin(a)*sin(t*pi))
                return v
            g.sweep([(54,294,-9),(74,288,-11),(87,289,-12),(98,293,-12),
                     (116,298,-8),(135,303,-6),(149,306,-4),(160,307,-6),
                     (168,307,-9),(177,309,-8),(191,311,-6),
                     (202,312,-6),(222,314,-4),(239,315,-2),(248,316,-2)],
                    [23.67,33.33,34.81,31.47,23.61,23.12,22.03,18.13,
                     17.97,19.96,20.78,19.46,15.28,12.07,11.67],skin,
                    [21.72,31.76,33.44,30.43,24.76,25,24.37,19.31,
                     20.86,21.74,21.87,18.47,17.13,15.86,15.98],warp=twist,n=20,r=27)
            g.sweep([(93,301,7),(123,307,7),(146,310,7.44),(166,316,5)],
                    [10.33,18.7,14.4,1.62],skin,[7.34,14.11,9.1,1.81],n=12,r=7)
            g.sweep([(91,290,-32),(119,298,-32),(147,301,-26),(165,305,-18)],
                    [8.14,18.33,12.91,1.6],skin,[7.88,6.11,5.91,1],n=10,r=7)
        with g.part('Armlets',bicep,pos=(10*s,1.58,.65),scale=(s,1,1)):
            g.sweep([(106,296.5,-8.4),(108,296.8,-8),(119,299,-7.2),(129,301,-6.8),
                     (131,301.4,-6.1)], [29.1,29.3,25.9,25.6,25.8],metal,
                    [30.64,30.75,28,28.28,28.13],r=5,n=20)
            for x,y,z,w in ((108,297,-8,29.72),(129.9,301,-7,26.26)):
                g.ring((x,y,z),(w+1.33,w),1.542,'gold',normal=(1,.177,.054),n=20,k=5)
            g.jewel((119,298,21.29),7.36,'brass',normal=(.11,.04,1),n=8,rim='gold')
        with g.part('Vambraces',forearm,scale=(s,1,1)):
            # Flared cuff with a champleve feather pattern on the outer face.
            g.sweep([(182,309,-7),(189,310,-6.31),(207,312,-4.42),
                     (227,314,-3),(243,315.8,-2.14),(246,316,-2)],
                    [23.28,22.14,19.61,16.41,15.19,14.16],
                    Paint('brass','fb',.984,1.281,1.13),
                    [25.39,23.74,21.3,18.62,17.96,17.57],n=19,r=9)
            for j,(x,r) in enumerate(((184,23.77),(214,20),(243,15.86))):
                g.ring((x,309+(x-182)*.113,-7+(x-182)*.083),
                       (r+1.27,r),(2.163,2.4),'gold' if j!=1 else 'brass',
                       normal=(1,.119,.079),n=18,k=5)
            for k in range(-1,2):
                g.leaf([(188,309+14.28*k,18.4-5*abs(k)),(200,311+12*k,18.04-4.1*abs(k)),
                        (216,312+11*k,16.19-3.1*abs(k))],
                       5.61,'gold' if k else 'gilt',n=6,r=6)
        hand(g,i,73.37,39.6,22.8,skin,'slate',nail='onyx',claws=.457,rich=True,knuckle=.216)


def sandals(g):
    hide=Paint('slate','all',.958,1.093,1.151,filter=sable)
    metal=Paint('brass','portrait',.981,1.167,1.135)
    for i,s in enumerate(SIDES):
        upper,lower,heel=legs(g,i,(33,441,-3),(47,591,11),(54,736,-6),(65,774,65))
        muscle=gradient(1,(432,'Pelvis'),(470,upper),(562,upper),(609,lower),(718,lower),(750,heel))
        with g.part('Legs',muscle,scale=(s,1,1)):
            def shape(v,t,a):
                y=v.y
                mid=.086*y-5.3
                v.x-=(v.x-mid)*.224*step(576,529,y)
                v.z-=(v.z-7)*.127*step(566,536,y)
                k=step(542,583,y)*step(636,581,y)
                v.z+=5.76*k*max(0,cos(a))**4
                v.x+=k*1.63*sin(3*a)
                return v
            g.loft([(428,31,34,0,31),(463,37.9,43,-1,33),(486,38.2,45,2,36),
                    (527,34.17,40.5,6.31,39.91),(550,30.46,36,9.7,41.44),
                    (567,24.1,27.81,12.1,43.53),(579,22.34,24.66,11.76,45.46),
                    (590,21.38,23.97,11.06,46.84),(601,20.39,23.86,8.42,47.78),
                    (617,21.31,23.44,4.52,49.31),(643,24.86,27.93,-3.76,51.42),
                    (664,22.44,25.65,-7.59,52.51),(689,17.73,21.1,-7.71,53.01),
                    (711,14.42,17.05,-6.52,53.63),(732,14.77,17.46,-5.51,54.11),
                    (749,15.37,18.27,-4.61,54.15),(763,15.67,19.61,-4.33,54.74)],
                   hide,n=19,warp=shape)
        with g.part('Greaves',lower,scale=(s,1,1)):
            def peak(v,t,a):
                v.y-=18.48*(1-t)**6*max(0,cos(a))**5
                v.z+=3.14*max(0,cos(a))**5
                return v
            g.loft([(638,24.48,28.1,-2,50),(640,27.12,29.23,-3.23,50.74),
                    (645,27.01,29.56,-4,51.05),(660,25.16,28.6,-6.67,52.18),
                    (674,22.68,25.41,-6.76,52.39),(685,20.37,23.53,-6.98,53.15),
                    (706,17.47,20.1,-6.1,53.46),(725,17,19.34,-5.81,54.13),
                    (731,18.96,21.17,-5.1,54.36),(735,18.55,20.73,-5.14,54.46)],
                   metal,n=20,power=.861,warp=peak)
            g.line([(50,620,28),(51,642,29.81),(51.62,660,25.66),
                    (52.54,688,19.52),(54.6,710,17.11),(54.44,732,18.37)],
                   [9.47,7.01,4.07,3.43,3.21,4.07],
                   'brass',h=[2.6,3.61,2.07],r=8,n=6,smooth=False)
            for k in SIDES:
                g.line([(50,620,27.2),(50+10.2*k,622,25),(51.2+20*k,635,18),
                        (51.5+25.8*k,642,5),(51.5+27.1*k,641,-8),(51+21.4*k,642,-24),(51,644,-34)],
                       [2.4,2.11,2.56,2.03],'gold',n=5,r=9)
                g.line([(52,675,22.6),(52+13.41*k,659,20),
                        (52+23*k,645,12)],1.96,'gold',n=5,r=5)
            g.jewel((51,639.41,30.34),8.567,'brass',normal=(.056,.171,1),n=4)
            g.ring((54.23,732,-5.48),(17.812,22.22),1.649,'gold',normal=(.066,1,-.027),n=18,k=5)
        with g.part('Sandals',heel,pos=(s*54,738,-6),rot=ry(.177*s),scale=(s,1,1)):
            g.loft([(-4,13.8,16.3,0),(6,15.57,18.71,.26),(13,16.51,22.39,2.79),
                    (20,17.04,30.34,7.37),(25,17.61,40.24,17.62),
                    (32,20.11,46.6,23.44),(38,21.73,49.11,25.11),
                    (41,21.41,49.14,24.71)],'slate',n=20,power=.826)
            def sole(v,t,a):
                v.x+=2*sin(2*a)
                v.y+=.751*abs(cos(a))
                return v
            g.loft([(39,19.46,48.15,26.21),(40.1,23.13,52.26,27),
                    (43,24.34,54.26,27.31),(46,23.97,53.76,27.27),
                    (46.25,22.91,51.45,27)],'brass',n=21,power=.78,warp=sole)
            g.loft([(42,24.61,54.3,27),(43.76,24.71,54.49,27)],'gold',n=20,power=.78,warp=sole)
            for j in range(5):
                x=(j-1.95)*8.57
                g.oval((x,35.9-j*.271,68.51-2.28*j),(5.97-j*.33,5.32-j*.216,10.19-j*.51),
                       'slate',n=8,r=5,power=.821)
                g.oval((x,32.61,74.22-2.52*j),(3.36,.896,3.51),'onyx',n=7,r=4)
            g.sweep([(-19,38,48),(-19.1,26,43),(-9,21.2,40),(3,20,37),
                     (16.2,23,33),(18.2,38,29)],6.32,'brass',1.907,up=Z,r=10,n=8,power=.533)
            g.sweep([(-15.81,26,-18),(-17.7,11,1),(-9,5,14),(7,5,19),
                     (17,10,12),(17.83,30,-15)],5.211,'gold',1.719,up=Z,r=10,n=7,power=.472)
            g.line([(0,3,20),(0,14,31),(0,21,46),(0,24,55.69),(0,34,62)],
                   3.311,'gold',h=1.36,n=6,r=7)


def shendyt(g):
    # The belt holds two separate skirt panels. Keep the centre opening
    # beneath a pleated apron and leave the hips free to step and pivot.
    g.joint('Stole',(0,314,66),'Chest',tail=(0,395,61))
    g.joint('Apron',(0,407,58),'Pelvis',tail=(0,484,64))
    g.joint('Pleats',(0,484,64),'Apron',tail=(0,579,67))
    g.joint('Tail',(0,421,-45),'Pelvis',tail=(0,543,-76))
    cloth=Paint('slate','portrait',.961,1.083,1.171)
    brocade=Paint('brass','fb',.91,1.131,1.19,filter=amber)
    with g.part('Kilt','Pelvis'):
        for i,s in enumerate(SIDES):
            key=g.joint('Fold'+str(i),mirror(s,(48,436,8)),'Pelvis',tail=mirror(s,(70,526,4)))
            def body(t,v,k=key):
                # Transfer less of the swing near the rear overlap. Each
                # embroidered edge is fitted to the same weighted surface.
                b=step(431,498,v.y)
                r=step(-13,-69,v.z)
                if b<.001:return 'Pelvis'
                if r<.001:return bind('Pelvis',k,b)
                return {n:a for n,a in [('Pelvis',1-b),(k,b*(1-r)),('Tail',b*r)] if a>0}
            with g.part(scale=(s,1,1)):
                def hem(k,a):
                    return -94*max(0,cos(a))**2+15*max(0,-cos(a))**1.19-7*cos(k*8+.689)
                def gathering(v,t,k,a):
                    v.z+=3.21*step(.06,.68,t)*cos(a)*sin(11.39*k+3.46*t)
                    return v
                l=drape(g,[(404,55.78,44.31,.86),(417,61.91,48.52,-.94),
                           (440,66.54,57.3,-1.49),(469,72.19,61.06,-2.14),
                           (500,77,64.12,-4.88),(529,81.49,67.26,-6.12),
                           (565,84.17,71.06,-7.3)],
                        [-.089,.069,.317,.703],[pi+.114,pi+.076,pi-.193,pi-.32],
                        cloth,n=24,r=15,folds=6,depth=[.186,2.184,2.78,4.4],thickness=3.63,
                        hem=hem,warp=gathering,wt=body,trim=('gold',1.45),fitted=True)
                def sash(t,k,x):
                    return l(t,k,-x)
                def border(j,u,t,x):
                    k=t
                    i=u if u<=1 else 3-u
                    return sash(.922+.078*i,k,.45 if u<=1 else -.07)
                g.patch(25,4,border,'brass',lining=True,wt=body)
                for j in range(2):
                    def band(c,t):
                        return (.073+j*.078+c*c*(.272+.23*j)+c*(.057-.033*j),c*.483)
                    def trim(r,i,t,u):
                        a,b=band(t,t)
                        return l(a+(.052 if i in (0,3) else 0),b,-.882 if i<=1 else .254)
                    g.patch(17,4,trim,brocade,wt=body,lining=True)
                    g.line([l(*band(j/15,j/15),-.91) for j in range(16)],
                           .97,'gold',n=5,wt=body)
        g.loft([(397,54,43.56,2),(400,58.4,47.91,2),(408,59.86,49.34,2),(420,61.11,51.4,2),
                (424,60.9,51.23,2)],Paint('brass','all',.894,1.134,1.112,filter=amber),n=28)
        for y,w,d in ((399.2,57.4,47.49),(422.2,61.53,51.37)):
            g.ring((0,y,2),(w,d),(1.72,1.46),'gold',n=34,k=5)
        # A continuous counter-fold joins the two side panels under
        # the sash. Hide the side seams at steep presentation angles.
        overlap=gradient(1,(423,'Pelvis'),(489,'Tail'))
        def fall(k,a):return 43.76*max(0.,-cos(a))**2.67-8.74
        rear=drape(g,[(417,59.43,49.12,-4),(453,67.1,56.74,-8.4),
                      (487,73.4,66.1,-13),(520,78.44,74,-12),(570.8,87.46,77.4,-12)],
                   1.821,tau-1.821,Paint('slate','back',.913,1.14,1.043),
                   n=19,r=10,folds=4,depth=[1,2.1,2.74],thickness=3.12,
                   hem=fall,wt=overlap,fitted=True)
        def panel_edge(j,i,t,u):
            return rear(.938 if i in (0,3) else 1,t,-.63 if i<=1 else .27)
        g.patch(20,4,panel_edge,'brass',wt=overlap,lining=True)
        g.line([rear(1,j/19,-.71) for j in range(20)],1.86,'gold',wt=overlap)
    def valance(v,t,a):
        v.y+=6.17-abs(v.x)*.667*step(.22,.848,t)
        v.z+=step(.1,.73,t)*(1.26*cos(.71*v.x)+.918*cos(.438*v.x))
        return v
    wt=gradient(1,(401,'Pelvis'),(434,'Apron'),(468,'Apron'),(509,'Pleats'))
    with g.part('Apron',wt):
        g.loft([(392,21,3.8,53.01),(415,23.91,4.63,57.41),
                (444,25.9,4.79,61.49),(479,28,5.23,66),
                (504,28.27,5.69,69.41),(532,27.75,6.37,71.66),
                (562,26,6.62,74.77),(576,25.03,5.34,76.8)],
               Paint('slate','front',1.,1.43,1.187),n=22,power=.414,warp=valance)
        for j in range(-2,3):
            x=9.9*j
            g.line([(x*.736,414,60),(x*.928,481,71.4),(x,523,78.31),
                    (x,562-abs(x)*.64,83)],
                   [1.5,2.18,.81],'brass' if abs(j)==2 else 'slate',n=6,r=8,wt=wt)
        for s in SIDES:
            g.line(sx(s,[(0,581,82),(12,572.2,84.4),(24.13,564.04,81),
                         (26.8,514,76),(26,459,68),(23.4,419,59.71)]),
                   [2.67,3.58,2.73,2.071,2.26],'gold',n=6,r=11)
            g.sweep(sx(s,[(0,558,85),(11,550,84),(22,540.03,82.37)]),
                    [2.89,3.1,2.11],brocade,1.75,n=6,r=4,power=.692)
    # The crossed outer lappets taper into two gold spearheads just
    # above the linen. They follow the abdomen, then swing at the ends.
    wt=gradient(1,(309,'Chest'),(365,'Spine'),(413,'Pelvis'),(455,'Apron'))
    with g.part('Lappets',wt):
        def low(v,t,a):return v+D*(step(.765,.987,t)*(35-v.x))
        for s in SIDES:
            with g.part(scale=(s,1,1)):
                g.loft([(309,5.52,2.431,70.2,26),(329,5.46,2.91,69.2,26.86),
                        (351,5.87,2.739,61.91,27.04),(372,6.07,2.4,56.31,27.23),
                        (398,6.11,2.8,54.1,28.36),(417,6.43,2.71,58.93,29.3),
                        (444,7.16,2.541,62,30.36),(463,8.35,3.21,64.73,30.99),
                        (481,8.43,3.14,66.59,32.27),(487,8.63,3.11,68.3,32)],
                       brocade,n=12,power=.523,warp=low)
                for k in SIDES:
                    g.line([(26+5*k,312,71.4),(27+5.23*k,351,63.4),(28+6*k,397,55.3),
                            (30+6.53*k,435,63.8),(32.4+7.61*k,469,68.9),
                            (32+7.93*k,489-k*8,70.28)],1.04,'gold',n=5,r=12)
                for y,w,d in ((365,22,62),(464,25,76)):
                    g.sweep([(0,y+6.76,d),(w*.731,y-5,d-.783),(w,y-19.47,d-1.11)],
                            [5.82,6.27,4.46],brocade,3.11,n=7,r=6,power=.676)
                for j in range(2):
                    g.line([(6.93*j+1,371,62.15),(8.33*j+1,399,58.33),
                            (11.4*j+2.6,434,69.68),(12.97*j+3.71,457,74)],
                           [1.63,1.271,1.44,.61],'brass',r=8,n=5)


def wings(g):
    import plumage
    # Trace the outside contour by feather. The arc turns sharply where the
    # long outer flights meet the rounder secondary row near the forewing.
    ends=[(341,31,16.9),(373,59,20.73),(381,106,20.86),(375,153,20.47),
          (361,191,19.86),(339,222,19.06),(319,251,18.42),(298,274,17.74),
          (276,290,17.36),(252,307,17.86),(231,319,17.41),(210,332,16.9),
          (193,347,16.12),(171,356,15.92),(155,376,15.85),(137,368,16.07),
          (117,389,14.4),(94,388,14.87),(75.71,382,14.36),(58,369,13.4)]
    leading=[(152,157,-99),(136,177,-91),(125,205,-81),(105,233,-72),
             (73,249,-61),(42,258,-48)]
    aco=[V(v) for v in leading]
    dark=Paint('slate','fb',.96,1.02,1.19,filter=sable)
    def end(t):
        x,y,w=path([V(q) for q in ends],t)
        return V((x,y,-56-.29*x-23.48*(1-t)+7.76*sin(t*pi)))
    def panel(t,f):
        q=path(aco,t)
        p=end(t)
        mid=q.lerp(p,.59)+V((12*sin(t*pi),6*cos(t*pi),-12.47*sin(t*pi)))
        return path([q,mid,p],f)
    for i,s in enumerate(SIDES):
        k=str(i)
        with g.part(scale=(s,1,1)):
            a=g.joint('Scapula'+k,(36,269,-37),'Chest',tail=(111,227,-78))
            b=g.joint('Carpal'+k,(111,227,-78),a,tail=(151,163,-101))
            c=g.joint('Pinion'+k,(151,163,-101),b,tail=(265,115,-147))
            fingers=[]
            indices=[.031,.176,.349,.517,.681,.821,.967]
            for j,t in enumerate(indices):
                stem=c if j<3 else b if j<5 else a
                base=panel(t,.216)
                fingers.append(g.joint('Flight'+k+'_'+str(j),base,stem,tail=end(t)))
            g.socket('Wing'+k,end(0),fingers[0])
            g.socket('Fringe'+k,end(.172),fingers[1])
            g.socket('Gleam'+k,(150,163,-88),c)
            # Weight is constant across the width of each vane. Each set
            # fans at a different rate, keeping the outer edges rigid.
            def primary(t):
                return chain(fingers,t)
            def spar(t):
                return chain([c,b,a],t)
            with g.part('Spars',lambda t,_:spar(1-t)):
                g.sweep(list(reversed(aco)),[24,28,21,17,9,2.77],dark,
                        [23,26,20,16,10.8,2],r=14,n=12)
                g.sweep([(19,304,-33),(44,286,-46),(70,274,-59),(92,255,-66),(121,231,-75)],
                        [9.13,32.2,35.28,27.34,6.11],dark,
                        [11.77,25.9,19.36,13.47,6.41],r=10,n=12,wt=a)
            with g.part('Remiges',c):
                for j in range(len(ends)):
                    t=j/(len(ends)-1)
                    tips=(1,2,4,6,7,10,13,14,18)
                    split=.846 if j in tips else 1.24
                    ink=plumage.vane((.17,.155,.191),(.867,.666,.354),split,1.,1.141)
                    curve=[panel(t,x) for x in (0,.246,.48,.73,1)]
                    curve[1]+=V((4.1,3.8,7.1))
                    curve[2]+=V((6.1,5.6,6.1))
                    curve[3]+=V((4.1,5.1,4.6))
                    for v in curve:v.z+=.88*(j%3)
                    plumage.flight(g,curve,ends[j][2],ink,primary(t),
                                   notch=.29+.21*cos(j),rich=j<13,twist=.26-.217*t)
            # The golden stripe is a shingled row of smaller overlapping
            # feathers. Duplicate the coverts, never the long flight row.
            with g.part('Coverts'):
                for direction in (1,-1):
                    for layer,total in enumerate((21,18,14)):
                        for j in range(total):
                            t=(j+.26+.22*layer)/total
                            tip=[.549,.381,.264][layer]+.078*t+.049*sin(3.12*t)
                            start=.021+.023*layer
                            length=.019*sin(8*t+layer)
                            offset=4.61+3.18*layer
                            p=panel(t,start)+Z*direction*(8+offset)
                            mid=panel(t,blend(start,tip,.653))+Z*direction*(6.32+offset)
                            tail=panel(min(.999,t+.027*t),tip+length)+Z*direction*(3.174+offset)
                            if direction>0:
                                mid.z+=5.214
                                tail.z+=3.946
                            w=[11.96,11.86,10.97][layer]*(1-.211*t)
                            ink=('gold' if j%3 else 'brass') if layer==0 else ('slate' if j%3 else 'fur')
                            wt=primary(t) if layer<2 else spar(t)
                            plumage.guard(g,[p,mid,tail],w,ink,wt,twist=.229*sin(j+layer),
                                          r=5,rank=1.391)
                for j in range(11):
                    t=(j+.4)/11
                    p=panel(t,.024)
                    tail=panel(t,.164+.043*t)
                    plumage.guard(g,[p+Z*14,p.lerp(tail,.491)+Z*22,tail+Z*20],
                                  9.91,'slate' if j%2 else 'hair',spar(t))

                # Fan the contour over the thickest part of the scapula.
                # The upper row follows the spar all the way to its root.
                for side in (-1,1):
                    for row in (0,1):
                        for j in range(16):
                            t=.084+.059*j-.024*row
                            src=path(aco,t)
                            z=side*(11.7+17*step(.16,.961,t)+5.42*row)
                            spread=step(.24,.76,t)
                            lift=7.1*spread
                            v=src+V((-3-lift,-lift*.84,z))
                            tip=panel(t,.239-.094*row+.016*cos(j*.91+row))
                            tip.z=src.z+z*1.061
                            mid=v.lerp(tip,.564)+Z*side*(4.17-row)
                            plumage.guard(g,[v,mid,tip],8.87-1.6*row,
                                          ('hair','slate','fur')[(j+row)%3],
                                          spar(t),twist=.37*sin(t*8.789+row),r=5)
                    g.line([path(aco,j/14)+V((-5.93,-10.07,side*(3.28+17.1*step(.21,.76,j/14))))
                            for j in range(15)],[2.43,5.15,5.76,4.54,3.8],'brass',
                           n=6,r=14,wt=lambda t,_:spar(t))
                    for j in range(12):
                        t=.128+j*.074
                        d=step(.21,.83,t)
                        p=path(aco,t)+V((-3,-4.71,side*(10+16.19*d)))
                        tip=path(aco,clamp(t-.164))+V((-7,-7,side*(6+16.19*d)))
                        g.leaf([p,p.lerp(tip,.416)+Z*side*1.876,tip],
                               5.97,'gold' if j%2 else 'brass',n=6,r=5,wt=spar(t))


def make():
    g=base()
    face(g)
    crown(g)
    torso(g)
    usekh(g)
    sleeves(g)
    sandals(g)
    shendyt(g)
    wings(g)
    for clip,duration in [('Idle',4.2),('Arrive',1.02),('Move',.91),('Dash',1.47),
                          ('Quake',1.97),('Nova',1.87),('Judgment',2.31),('Orbit',2.06),
                          ('Sweep',1.93),('Surge',1.87),('Guard',2.6),('Fall',.64)]:
        g.clips[clip]=duration,lambda p,t,clip=clip:perform(p,t,clip)
    return g


def flight(p,i,phase,fold,raise_,open_,twist,beat):
    """Fold at the carpal, then bank each group of pinions around its
    own quill. Avoid driving the flight feathers like a rigid fan."""
    s=SIDES[i]
    k=str(i)
    p.set('Scapula'+k,-4*fold+4.71*open_+1.84*sin(phase)+3.19*beat,
          s*(9.3+12.17*fold-13.07*open_+1.9*sin(phase+.844))-.103*twist,
          s*(-4.31+8.23*raise_-5.16*fold+3.46*beat+2.17*cos(phase))-twist*.066)
    p.set('Carpal'+k,-4.76*fold+1.33*sin(phase-.61)-4.21*beat,
          s*(4.41+8.21*fold-7.1*open_+2.3*cos(phase-.392))+.062*twist,
          s*(-4.73+8.79*raise_-11.32*fold+3.51*cos(phase-.764)+6.52*beat))
    p.set('Pinion'+k,-1.7*fold+3.33*beat,
          s*(3.28+3.69*fold-1.6*open_+1.84*sin(phase-.813)),
          s*(-1.47+3.82*raise_-6.9*fold+3.44*sin(phase-.88)))
    for j in range(7):
        u=j/6
        shift=phase-2.116+u*1.758
        a=sin(shift)*1.654+beat*(1.021-u)*5.3
        p.set('Flight'+k+'_'+str(j),-a*.671,s*a*.884,
              s*(a+(1-2*u)*(3.27*open_-4.53*fold)))


def perform(p,t,clip):
    a=tau*t
    idle=float(clip=='Idle')
    stride=float(clip=='Move')
    enter=float(clip=='Arrive')
    guard=float(clip=='Guard')
    dash=float(clip=='Dash')
    quake=float(clip=='Quake')
    nova=float(clip=='Nova')
    judge=float(clip=='Judgment')
    orbit=float(clip=='Orbit')
    sweep=float(clip=='Sweep')
    surge=float(clip=='Surge')
    cast=quake+nova+judge+orbit+sweep+surge
    fall=step(.02,.92,t)*float(clip=='Fall')
    breath=sin(a-.341)
    gaze=idle*pulse(t,.171,.296,.612)
    hum=cos(a-.242)
    sway=cos(a)*stride
    walk=sin(a)*stride
    wind=pulse(t,.026,.338,.539)*cast
    aim=pulse(t,.174,.391,.528)*cast
    release=pulse(t,.363,.508,.789)*cast
    drag=pulse(t,.458,.609,.986)*cast
    sweep1=pulse(t,.077,.354,.536)*sweep
    sweep2=pulse(t,.398,.58,.928)*sweep
    turn=18*wind*(orbit+judge)-31*release*orbit+49.36*sweep1-48.73*sweep2+walk*17
    fold=step(.051,.36,t)*step(.583,.376,t)*(nova+.467*orbit+surge*.847)
    spread=pulse(t,.362,.52,.916)*(1.02*nova+.843*surge+.713*judge+.857*orbit+.629*sweep)
    launch=dash*pulse(t,.024,.396,.528)
    drive=dash*step(.303,.488,t)*step(.913,.677,t)
    reach=dash*pulse(t,.416,.536,.702)
    follow=dash*pulse(t,.671,.791,.97)
    crouch=quake*pulse(t,.346,.523,.827)
    crouch+=enter*pulse(t,.312,.493,.848)
    bow=29.2*crouch+17.6*launch+28.6*drive+12.61*follow+5.73*sweep2
    shroud=pulse(t,.09,.43,.917)*guard
    # Raised shoulders at the end of the inhalation contrast with the
    # gathering weight in the hips. The head remains trained on the room.
    p.set('Pelvis',2.41+bow*.252-3.1*aim+3.62*stride+7*fall,9.17-.451*turn-6*walk+4*guard,
          1.41*hum+2.46*sway-5.31*sweep1+4*follow+6*fall,
          p=(.027*hum+.063*sway+.083*sweep2,-.067+.014*breath-.025*stride-
             .193*launch-.212*drive-.39*crouch-.096*follow-.053*wind-.024*guard-.174*fall,
             -.016+.019*hum+.092*drive-.146*launch-.073*wind+.111*release+.094*follow-.071*fall))
    p.set('Spine',.442+bow*.583-5.46*wind+2*stride+7*release+5.86*guard+14*fall,
          -6.21+.786*turn+2.37*hum,1.412*breath-2.73*sway+3.76*sweep2-11*fall)
    p.set('Chest',-4.1-1.36*breath+bow*.564-7.3*aim+4.67*stride+3.27*guard-6.46*spread,
          -17.32+.714*turn+.936*hum+8.72*drive+11.7*release+14.31*guard,1.3*sway+2.36*breath-6*follow+8*sweep1-10*release*sweep)
    p.set('Neck',1.746-bow*.489+.86*breath+3.21*aim-7.1*spread-3.37*stride+3*shroud,
          8.136-.546*turn-4.2*guard-4.13*release+3.46*gaze,1.346*hum-2.164*sway+5*fall)
    p.set('Head',1.7-bow*.181+.517*hum-6.71*wind+4.12*release+8.19*guard-7.49*spread+
          13.41*fall-3*stride+4.71*gaze,7.23-.261*turn-5.32*guard-4.11*drive-8.31*release+4.1*gaze,
          -1.6-1.6*hum+2.13*drive-5.81*gaze+5*fall)
    p.set('Jaw',.38+.443*breath+15.2*release+9.246*drive+4*guard+3.7*stride+11*follow+7*fall)
    sky=step(.453,.193,t)*enter
    land=enter*pulse(t,.338,.553,.763)
    if quake:
        p.add('Pelvis',p=(-.086*crouch,-.159*crouch,.076*crouch))
        p.add('Chest',10.63*crouch,5.46*crouch,15.92*crouch)
        p.add('Neck',-8.97*crouch,0,-6.34*crouch)
    if enter:
        p.add('Head',7.29*sky-10*land)
        p.add('Spine',3.3*sky+12.41*land,13*sky)
        p.add('Chest',-8*sky-4*land,-21.2*sky)
    p.legs(.026,0,-.079,step_length=.273*stride,lift=.121*stride,phase=t)
    if enter:p.set('Root',p=(0,1.611*(1-clamp(t/.436)**2),0))
    if dash:
        for i,s in enumerate(SIDES):
            key=str(i)
            alt=step(.444,.535,t)*step(.661,.563,t)
            end=step(.56,.674,t)*step(.814,.724,t)
            f=step(.484,.599,t)*step(.745,.646,t)
            # Rock around the actual length of the sandal when it
            # rolls onto the toe, then pivot on the shorter rear edge.
            roll=14*s*(alt-end)
            corner=(.352 if roll>0 else -.123)*sin(radians(roll))
            pt=p.bind('Foot'+key)+V((.026*s,corner+.113*f+.084*(alt if s<0 else end),
                                       -.079*s-.256*s*(alt-end)))
            p.two('Thigh'+key,'Shin'+key,'Foot'+key,pt,(.32*s,0,1))
            p.place('Foot'+key,rotation=q(roll,5*s))

    for i,s in enumerate(SIDES):
        k=str(i)
        phase=a+s*.536
        flutter=pulse(t,.166+i*.059,.217+i*.097,.369+i*.132)*idle
        p.set('Ear'+k,-4*flutter-1.42*breath-6*wind+2*release-12*drive-12*fall,
              s*(2.4*sin(phase)+9.1*flutter),s*(-2*breath-6*wind-5.31*release-11*fall))
        p.set('Clav'+k,1.56*sin(phase)+4.73*land,
              s*(1.71+6.6*wind-4.72*release+8.76*drive+4.1*walk),
              s*(-1+2.67*sin(phase)+4.32*aim+4.65*release-4.1*drive))
        flight(p,i,phase,fold+.714*drive+.416*stride+.716*guard+.439*fall+.43*crouch,
               .626*wind+.614*launch-.393*drive-.63*drag+.433*sky-.51*land-.76*fall,
               spread+.782*sky-.266*fold+.511*land,
               turn,drag*.44+1.16*release-.441*aim-.33*follow)
        w=V((.493-.041*s+.034*breath,-.613+.257*s+.026*cos(phase),
             .39+.24*s+.047*sin(phase)))
        pole=V((.786,-.396,-.61))
        roll=-49.11-15.91*s+5.9*hum
        bend=7.19*s-3.54+.71*breath
        arc=4.23*hum
        curl=.292-.076*s+.033*hum
        spread_digits=4.83
        if idle:
            # One upturned hand weighs the last fragments of the sun.
            if i:
                w=V((.493-.083*hum,-.148+.031*breath,.634+.076*hum))
                w=w.lerp(V((.242,.168,.743)),gaze*.816)
                pole=V((.627,-.866,-.43))
                roll=-142.8-8.6*gaze+4*hum
                bend=11.4-9.76*gaze
                curl=.238+.257*gaze-.039*breath
                spread_digits=7.21
            else:
                w=V((.364-.042*hum,-.857-.024*breath,.152+.046*hum))
                roll=-9.62+6*hum
                curl=.413+.037*breath
        if stride:
            w=V((.39-.047*s*walk,-.731-.143*s*sway,.179-.472*walk*s))
            pole=V((.811,-.161,-.618))
            roll=-15.3-25*i+5.61*walk*s
            curl=.352-.073*walk
        if enter:
            w=w.lerp(V((.901,.184+.122*s,.296)),sky)
            w=w.lerp(V((.695,-.652+.059*s,.283)),land)
            curl-=.109*sky
        if dash:
            w=w.lerp(V((.427,-.371-.101*s,.553+.14*s)),launch)
            w=w.lerp(V((.476,-.642+.126*s,-.298-.032*s)),drive)
            w=w.lerp(V((.631,-.396+.11*s,-.07*s+.329)),.821*follow)
            pole=V((.744,.069,-.686)).lerp(V((.713,.619,-.33)),drive)
            roll-=33.6*reach
            curl+=.374*launch-.116*drive
            bend+=22*launch-12*drive
        if quake:
            # One claw pulls the sun up, then drives it into the floor.
            rise=step(.024,.298,t)
            drop=step(.301,.485,t)
            coast=step(.922,.602,t)
            if s<0:
                x=blend(.412,.018,drop)+.149*sin(pi*drop)
                angle=blend(.927,.143,drop)
                length=blend(.926,.972,drop)
                w=w.lerp(V((x,sin(angle)*length,cos(angle)*length)),rise*coast)
                roll+=49*wind+21*release
                bend+=24*wind-18*release
                curl+=.647*wind+.58*crouch
                pole=V((.845,-.357,-.545))
            else:
                w=w.lerp(V((.216,-.612,.372)),wind)
                w=w.lerp(V((.88,-.198,-.336)),release)
                curl-=.161*release
        if nova:
            # Clasp the light close to the usekh, then open both wings.
            w=w.lerp(V((-.174,.116+.236*s,.701+.062*s)),wind)
            w=w.lerp(V((.999,.201+.068*s,.037)),release)
            w=w.lerp(V((.816,.153*s,.296)),drag*.741)
            roll+=45.4*wind+31*release
            bend+=20*wind+7*release
            curl+=.462*wind-.264*release
            spread_digits+=6.74*release
        if judge:
            # The higher hand traces the sentence. The other remains
            # below it as the first star lands ahead of the hero.
            ask=pulse(t,.034,.31,.539)
            send=pulse(t,.347,.504,.769)
            if i:
                w=w.lerp(V((.473,.722,.413)),ask)
                w=w.lerp(V((.087,.171,.899)),send)
                w=w.lerp(V((.423,.49,.617)),drag*.573)
                roll+=21*ask-47*send
                curl-=.223*send
                bend+=16*ask-29*send
            else:
                w=w.lerp(V((.696,-.372,.288)),wind)
                w=w.lerp(V((.141,-.271,.751)),release)
                roll+=39*wind
                curl+=.217*release
        if orbit:
            # An asymmetric circular draw, with the lifted wrist passing
            # over and outside the face rather than across the eyes.
            w=w.lerp(V((.13,.263*s-.094,.774)),wind)
            w=w.lerp(V((.827,.431*s,.312)),release)
            w=w.lerp(V((.712,-.36*s,.339)),drag*.817)
            roll+=42*wind-38*s*drag
            curl+=.19*wind-.14*release
            arc+=27.39*wind
        if sweep:
            if i:
                w=w.lerp(V((.873,.166,-.092)),sweep1)
                w=w.lerp(V((.476,.131,.877)),pulse(t,.324,.471,.639))
                w=w.lerp(V((-.249,-.192,.967)),sweep2)
                pole=V((.851,-.372,-.421)).lerp(V((.841,-.63,.18)),sweep2)
                roll-=64*sweep1+23*sweep2
                bend+=11*sweep1-13*sweep2
                curl-=.263*release
            else:
                w=w.lerp(V((.116,-.283,.74)),sweep1)
                w=w.lerp(V((.594,-.537,.089)),sweep2)
                curl+=.226*sweep1
        if surge:
            w=w.lerp(V((.718,.083*s,-.047)),wind)
            w=w.lerp(V((.057,-.076+.124*s,.971)),release)
            w=w.lerp(V((.568,-.264,.673)),drag*.581)
            curl+=.173*wind-.231*release
            roll-=43*release
            bend-=21*release
        if guard:
            w=V((-.127+.053*sin(phase),-.058+.143*s+.043*hum,.871+.041*s))
            roll=-78.41-6*s+9.36*shroud
            bend=-6.93*s
            curl=.476+.124*hum
        if fall:
            w=w.lerp(V((.549,-.799,-.046)),fall)
            roll+=11.7*fall
            curl+=.319*fall
        p.arm(i,w,pole,roll,(arc,-6.14-10.31*release,bend))
        p.grip(i,min(.968,max(.031,curl)),spread_digits)
        # Counter-rotate the hem during torso turns. The embroidered
        # edge must follow the support leg without stretching across it.
        p.set('Fold'+k,-12.47-14.64*s*walk-21*crouch-16.2*drive-7.9*launch-8.6*fall,
              -3.64*s+.079*turn,s*(3.46+4.7*crouch+3.1*drive+1.16*hum))
    p.set('Apron',-17.74+1.34*hum-7*stride-26.76*crouch-21*drive-12*launch-9*fall,
          .077*turn-3.43*sway,1.23*sin(a+.81)-1.95*sway)
    p.set('Pleats',8.4+3.42*sin(a-.965)+3.6*wind-9.17*follow-14*land-6*crouch,
          -.273*turn+4.74*walk,1.93*breath+2.73*sway)
    p.set('Tail',8.42+3.74*hum+8.71*stride+16*drive+12*sky+3.8*release, .128*turn,-1.3*hum)
