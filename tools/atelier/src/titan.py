"""Keeper of the Kiln. Articulated parade bronze, folded iron scales and
a burning kiln carried in the glove. Heights from the four 710 px studies.
"""
from forms import *
from anatomy import *
from animation import pulse, value, q


def base():
    g=Studio('titan',710,24,696,2.50,85000)
    g.view['left']=(370,1,0)
    g.view['right']=(331,1,0)
    g.radius=.455
    g.capsule_height=2.24
    trunk(g,(0,379,0),(0,318,1),(0,253,0),(0,177,6),(0,143,12),(0,130,38))
    g.socket('Breast',(0,225,78),'Chest')
    return g


def metal(p,n,u,v,c):
    # Discard red plume and scarf detail from the polished planes.
    x=np.clip(.43*c[:,:,0]+.46*c[:,:,1]+.158,.23,.98)
    y=np.stack([x,x*.816-.02,x*.595-.034],axis=2)
    return y+.27*(c-y)


def iron(p,n,u,v,c):
    f=np.clip(c.mean(axis=2)*.841+.017,.078,.453)
    return np.stack((f*1.022,f*.968,f*.963),axis=2)


def gild(g):
    shell=Paint('brass','all',.971,1.73,1.112,filter=metal)
    # Hard plane on the front and an ogee cut away above each ear.
    with g.part('Helm','Head'):
        g.loft([(81,4,8,13),(83,13,16,13),(87,21,24,13),
                (93,26.8,29,13),(102,31,33.78,13),(111,33,35,13),
                (116,33,35,13),(122,32,34,13),(127,31,33,13),
                (138,30,31,13),(150,32,34,13),(154,35,36,13),(156,35,36,13)],
               shell,32,power=.949,warp=lambda v,t,a:v-D*(16*step(.69,1,t)*max(cos(a),0)))
        g.loft([(107,22,32,13),(114,26,34,14),(124,28,34.4,14),
                (135,29.3,34.2,14),(151,27,34,14),(165,23,29,16),
                (175,19,21,17),(178,12,17,17)],'void',24,power=.769)
        # Match the cheek flange to the brow and carry the return around
        # the jaw. A narrow edge highlight traces the opening at all angles.
        for i,s in enumerate(SIDES):
            outline=[[(0,97,53),(10,106,52),(20,111,46),(30,115,35),(34,117,25),
                      (34,117,15),(32,116,7),(27,113,-7)],
                     [(0,113,55),(10,116,54),(20,119,49),(29,120,40),(33,121,30),
                      (34,122,17),(30,122,6),(27,120,-7)],
                     [(0,126,56),(10,129,53),(20,126,50),(28,124,39),(33,124,30),
                      (34,125,17),(30,127,7),(27,122,-6)],
                     [(0,134,59),(9,132,54),(19,128,50),(27,126,41),(32,127,30),
                      (33,128,18),(30,129,8),(27,126,-6)]]
            outline=[[mirror(s,p) for p in line] for line in outline]
            def flanks(t,u,lining):
                p=path([path(line,u) for line in outline],t)
                return p-((p-V((0,p.y,11))).normalized())*(5.2*lining)
            def cap(j,i,t,u):
                return flanks(t,min(i,35-i)/17,float(i>17))
            g.patch(8,36,cap,shell,lining=True)
            g.line([flanks(0,j/17,-.038) for j in range(18)],[.761,1.26,1.5,1.03,.633],'gold',n=6)
            g.line([flanks(1,j/17,0) for j in range(18)],[.559,1.06,1.1,.858,.51],'brass')
            def cheek(t,u,inside=0):
                # Decrease the width of the cheek toward the chin.
                upper=[(10,145,52),(19,141,48),(26,136,42),(29,130,37),
                       (31,124,33),(33,126,27),(34,129,16),(32,132,7),(30,136,2)]
                lower=[(7.5,185,54),(16,179,49),(23,172,42),(28,165,33),
                       (30,159,27),(31,154,22),(32,150,15),(32,144,6),(30,140,2)]
                p=path(list(map(V,upper)),u).lerp(path(list(map(V,lower)),u),t)
                d=(p-V((0,p.y,10))).normalized()
                p+=d*(2.5*sin(t*pi)+.872*sin(u*5*pi)-inside*4)
                return mirror(s,p)
            g.patch(11,38,lambda j,i,t,u:cheek(t,min(i,37-i)/18,float(i>18)),shell,lining=True)
            for ed in (0,1):
                g.line([cheek(ed,j/18,-.067) for j in range(19)],
                       [1.32,1.47,.94,.642],'gold' if not ed else 'brass')
            g.line([cheek(j/6,0,-.08) for j in range(7)],[1.13,1.321,.962],'gold')
            g.line([cheek(j/8,.214+.121*(1-j/8),-.091) for j in range(9)],
                   [.197,.582,.435,.249],'bronze',n=5)
            # Deep, dark recess behind one hot stripe of visible fire.
            g.sweep(sx(s,[(3,137,49),(9,134,49),(18,132,46),(25,128,40)]),
                    [2.41,6.53,6.97,3.717],'void',[2.4,3.4,3.71,2.64],n=9,r=9)
            g.sweep(sx(s,[(5.94,137,52),(11,134,51.9),(16,132.39,49.8),
                          (20.3,130.55,46.9),(22,129,44.38)]),[.26,2.06,2.178,1.339,.116],
                    'flame',[.46,1.03,1.14,.187],n=8,r=9)
            g.line(sx(s,[(7.94,136.42,52.8),(12,134.24,53.01),(16,132.4,50.83),
                         (19,131.21,49.32)]),[.316,.884,.192],'bright')
            g.socket('Eye'+str(i),mirror(s,(14,133,53.2)),'Head')
        g.loft([(113,2,4,50),(123,4.82,5.9,51),(131,5.19,7,52),(144,4.46,7,55),
                (150,4.98,7,56),(154,.41,.76,60.89)],shell,10,power=.739,smooth=False)
        g.line([(0,97,53),(0,118,55.42),(0,132,59.45),(0,144,62.2),(0,154,61)],
               [.391,.828,1.096,.616,.176],'gold',n=5)
        g.line([(34.3*sin(j*pi/18),155,13-35.96*cos(j*pi/18))
                for j in range(-9,10)],[.89,1.4,1.4,.89],'brass',n=6)



def crest(g):
    # A bronze saddle follows the vault of the helmet. The fibres unroll
    # towards the nape in curved strips. Inner and outer tips overlap.
    g.joint('Plume',(0,81,12),'Head',tail=(0,43,-5))
    g.joint('Stream',(0,79,-39),'Plume',tail=(0,133,-54))
    with g.part('Plume','Head'):
        roots=list(map(V,[(0,82,42),(0,78,27),(0,77,11),(0,80,-3),
                          (0,86,-14),(0,97,-23),(0,111,-26)]))
        ends=list(map(V,[(0,41,73),(0,31,54),(0,24,16),(0,31,-12),
                         (0,49,-37),(0,84,-58),(0,161,-67)]))
        g.sweep(roots,[7,9,10,8,7],Paint('brass','lr',.84,1.52,1.12,filter=metal),
                [7,7.23,6,6],up=-D,n=12,r=22,power=.46)
        for s in SIDES:
            g.line([path(roots,j/12)+V((s*8.46,-5,-2.61)) for j in range(13)],
                   [1.01,1.21,.69],'gold',n=6)
        def mane(p,n,u,v,c):
            x=np.clip(c[:,:,0]*.91+.056,.219,.958)
            return np.stack((x,x*.358-.04,x*.309-.03),axis=2)
        paint=Paint('crimson','lr',.963,1.449,1.16,filter=mane)
        def brush(t,u,side):
            a=path(roots,u)
            b=path(ends,u)
            k=step(.628,1,u)
            p=a.lerp(b,t)
            p.z-=(21.1*k+5.9*(1-k))*sin(pi*t)
            p.y-=(8.9*k+2.6*(1-k))*sin(pi*t)
            p.x=side*blend(6.7,14.4-12*k*k,t)*(1+.114*cos(13*pi*u+1.7*t))
            return p
        def weight(t,p):
            if t<.247:return bind('Head','Plume',step(0,.247,t))
            return bind('Plume','Stream',step(-23,-58,p.z)*step(52,119,p.y))
        g.patch(12,58,lambda j,i,t,u:brush(t,min(i,57-i)/28,(-1 if i>28 else 1)),paint,wt=weight,lining=True)
        for s in SIDES:
            for j in range(23):
                k=(j+.159*sin(j))/22
                m=step(.75,1,k)
                line=[brush(t,k,s*.953) for t in (0,.267,.49,.79,1)]
                line[-1]+=V((s*(2.45+1.34*sin(j*77)),-1.13-2.27*cos(63*j),-2+2.46*cos(j)+(3.7*sin(j*4)-5.9)*m))
                g.sweep(line,[.472,2.4,2.7,1.97,.1],('crimson','wine',paint,paint,paint)[j%5],
                        [.512,1.49,1.31,1.71,.19],n=5,r=7,up=X,wt=weight)
        # Layer down the leading edge and along the high ridge. From the
        # front this stops the crest reading as a solid enamel bar.
        for j in range(13):
            f=(j-6)/6
            tufts=[V((f*d,y+(j%3)*.84,z+sin(11*j)*.72)) for d,y,z in
                   [(5,80,40),(7,71,47),(11,52,58),(14,43-2.6*cos(j*57),78+cos(j*17))]]
            g.sweep(tufts,[1.09,2.1,2.3,.14],('wine','crimson',paint)[j%3],
                    [1.73,2.76,3,.227],n=5,r=6,up=Z,wt=weight)
        for j in range(16):
            u=(j+.21)/21
            a=brush(.796,u,-.8)
            b=brush(1,u,1.06)
            tip=-D*(1.9+cos(3*j))-Z*u
            g.sweep([a,brush(.955,u,-.539),brush(1,u,.123)+tip,brush(.994,u,.69),b],
                    [1.6,3.8,4,3.24,.23],('crimson','wine',paint)[j%3],n=5,r=6,up=D,wt='Plume')
        for x in (-5,5):
            g.line([(x,88,45),(x,78,49),(x,75,47)],1.34,'gold',n=6)



def cuirass(g):
    lining=Paint('basalt','fb',.8,.78,1.08,filter=iron)
    def relief(v,t,a):
        front=step(.16,.84,abs(cos(a)))
        crest=cos(2*a)*.381+2*max(0,cos(14*a))
        bust=sin(step(191,268,v.y)*pi)**.731
        centre=exp(-(v.x/8.24)**2)
        v.z+=front*(1 if cos(a)>0 else -1)*(bust*(7-10*centre)+crest*.68)
        v.y+=.728*sin(a*7)*front
        return v
    def rim(v,t,a):
        lowest=step(259,272,v.y)
        v.y+=(31*abs(sin(a))**1.91-12.31)*lowest
        return v
    def leather(v,t,a):
        v.y+=(-14.63+19.2*abs(sin(a))) * min(t*3,1)
        return v
    with g.part('Hauberk',weight=gradient(1,(173,'Neck'),(201,'Chest'),(271,'Chest'),(318,'Spine'),(352,'Pelvis'))):
        g.loft([(134,22,21,11),(158,25,28,8),(166,34,32,8),
                (175,49,33,7),(198,81,39,4),(218,88,48,1),(251,76,51,3),
                (273,74,47,3),(291,69,44,2),(309,64,43,2),
                (331,63,42,1),(377,66,45,0)],lining,n=28,power=.854)
        for j in range(3):
            y=264+21*j
            w=70-j*3
            f=50-j*.86
            g.loft([(y-3,w-7,f-3),(y,w,f+2),(y+5,w+1,f+3),(y+10,w,f+2),(y+31,w-3,f)],
                   Paint('basalt','fb',.863,.863,1.16),n=20,warp=leather,power=.858)
            g.ring((0,y+6,0),(w,f+1.971),1.116,'brass',n=20,
                   warp=lambda v,t,u:v+D*(-14.63+19.2*abs(sin(t*tau))))
    with g.part('Cuirass','Chest'):
        g.loft([(177,48,38,4),(183,56,46,3),(193,71,49,4),(202,79,56,4),
                (217,86,61,3),(224,88,63,3),(232,88,63,4),(243,87,62,4),(252,84,60,3),
                (261,80,54,3),(265,78,52,2),(273,78,51,1),(284,74,48,2)],
               Paint('brass','portrait',.911,1.354,1.16),32,power=.904,
               warp=lambda v,t,a:rim(relief(v,t,a),t,a))
        g.loft([(271,76,52,2),(272,78,56,2),(275,79,57,2),
                (285,78,55,2),(288,77,54,2),(291,75,52,2)],
               Paint('bronze','all',.936,1.591,1.14),32,warp=rim,power=.931)
        for y,w,d in ((272,78,56),(288,77,54)):
            g.ring((0,y,2),(w,d),2.13,'brass',n=32,k=5,power=.931,
                   warp=lambda v,t,u:rim(v+D*y,t,t*tau)-D*y)
        def band(v,t,a):
            v.y-=step(190,213,v.y)*29.3*abs(sin(a))
            v.y-=step(180,221,v.y)*15*max(-cos(a),0)
            return v
        g.loft([(161,28,29,6),(164,38,37,5),(168,41,38,5),(183,48,48,6),
                (195,52,51,5),(207,59,61,5),(210,60,64,6),(220,61,65,6),
                (226,62,65,6),(229,61,62,6)],
               Paint('brass','fb',.924,1.261,1.118),32,power=.839,warp=band)
        for j in (164,207,225):
            w,d=(38,38) if j==164 else ((59,64) if j==207 else (62,65))
            g.ring((0,j,5 if j==164 else 6),(w,d),1.97 if j==225 else 1.55,
                   'gold' if j==225 else 'brass',n=32,k=5,power=.839,
                   warp=lambda v,t,u:band(v+D*j,t,t*tau)-D*j)
        for s in SIDES:
            g.sweep(sx(s,[(38,189,42),(43,167,34),(46,160,1),(43,167,-26),(39,186,-41)]),
                    [6,6.8,7.3,6.89,6],'wine',[2,4.81,4.81,3.8,3],n=7,r=10,up=-D)
            g.line(sx(s,[(3,199,57),(29,187,51),(37,173,35),(36,164,22)]),
                   [.934,1.256,1.71,.526],'bronze')
            g.line(sx(s,[(5,247,68),(17,255,67),(40,258,58),(63,253,47),(79,241,26)]),
                   [.3,.97,1.188,.74,.36],'bronze')
        g.line([(0,193,58),(0,203,62),(0,214,71),(0,226,71),(0,233,66)],
               [.469,1.14,1.63,1.51,.391],'brass')
        g.loft([(310,53,43),(322,61,48),(331,65,47)],
               lining,n=20,wt='Spine')
        g.socket('Vent',(0,191,56),'Chest')


def ram(g,origin,direction,scale,hero):
    # A cheek, mandible, long bridge, nested crescent brow and spirals
    # read at a distance. Smaller repetition on the opposite breast.
    skin=Paint('brass','portrait' if hero else 'fb',.88,1.27,1.11,filter=metal)
    with g.part(pos=origin,rot=direction,scale=scale):
        g.loft([(-31,5,7,5),(-28,17,14,7),(-22,25,21,8),
                (-13,28,23,10),(-6,27,22,11),(1,24,20,12),(9,20,18,16),
                (14,14,15,19),(24,10.5,10,26),(31,11.3,8.5,31),
                (36,9,6.2,32),(39,6,5,30)],skin,n=16 if hero else 10,power=.911)
        g.sweep([(0,-17,27),(0,-5,31),(0,12,34),(0,24,39),(0,29,40)],
                [5,7,6,7,4.41],skin,[2.41,3,4,2.77],n=8,r=9)
        for i,s in enumerate(SIDES):
            g.line(sx(s,[(4,9,32),(9,7,30),(19,6,26),(24,10,19)]),
                   [.72,4.84,4.163,.517],'brass',n=7)
            g.line(sx(s,[(3,-12,32),(11,-9,32),(19,-5,28),(22,1,25)]),
                   [.587,4.47,5.08,.563],skin,n=6)
            g.oval(mirror(s,(15,.12,29)),(5.41,3.31,1.644),'onyx',n=9,r=4,rot=ry(.36*s)@rz(-.213*s))
            g.oval(mirror(s,(15,.186,30.5)),(2.87,1.04,.859),'bright' if hero else 'gilt',
                   n=6,r=3,rot=ry(.373*s)@rz(-.172*s))
            g.oval(mirror(s,(7,29.3,38.39)),(1.9,3.37,1.21),'void',7,4,rot=ry(.211*s)@rz(.61*s))
            pts=sx(s,[(15,-15,14),(26,-23,18),(43,-20,17),(54,-7,14),
                      (55,7,11),(50,17,10),(41,21,10),(32,16,14),(33,8,17),
                      (40,6,19),(46,10,19)])
            def ridges(x,z,t,a):
                f=.973+.043*cos(35.9*pi*t)+.019*cos(3*a)
                return x*f,z*f
            widths=[12.31,11.99,10.67,10,8.44,6.77,5.4,4.4,3.7,2.53,.1]
            g.sweep(pts,widths,skin if hero else 'brass',n=10 if hero else 7,
                    r=42 if hero else 18,shape=ridges)
            if hero:
                for j in (2,4,6,8,10,12,14,16,18,20,22):
                    t=j/31
                    g.ring(path(pts,t),lerpkeys(widths,t)*.966,.613,'bronze' if j%4 else 'gold',
                           normal=path(pts,t+.011)-path(pts,t-.011),n=9,k=4)
        g.line([(-8,34,38),(0,36,39),(8,34,38)],[.493,.921,.491],'bronze')



def shoulders(g):
    # The upper crown remains on its own track, pivoted off the collar
    # instead of following the full roll of the upper arm.
    for i,s in enumerate(SIDES):
        k=str(i)
        names=arms(g,i,(38,196,0),(86,224,-5),(164,254,-7),(245,258,-4),(269,258,-4))
        joint=g.joint('Cop'+k,(58*s,192,0),'Clav'+k,tail=(131*s,207,0))
        plate=Paint('steel','fb',.487 if i else .166,1.26,.957,filter=iron)
        with g.part('Pauldrons',joint):
            # Layered half-shells turn under the rim, leaving a hollow
            # over the moving sleeve and elbow. Midpoint is the crown.
            def shell(f,t,inside=0):
                a=(t-.5)*3.81
                x=45+(101.9 if i else 82.4)*f
                rad=57-12.4*f+4.8*sin(f*pi)
                z=rad*sin(a)-6.4
                y=204-8*f+46*f**1.86-(rad+3.74)*cos(a)
                x+=10.86*(1-cos(a))*(1-2*f)
                if i==0:
                    y-=5*cos(a)*sin(f*tau*.471)
                    y+=7.8*sin(f*4*pi+.985)*step(.89,1.906,abs(a))
                p=V((x,y,z))
                p-=V((.766*f,-cos(a),sin(a))).normalized()*inside
                return mirror(s,p)
            for j,(u,v) in enumerate(((.72,1.029),(.497,.895),(.278,.746),(.028,.468))):
                b=j*2.9
                g.patch(6,42,
                        lambda l,r,f,t:shell(blend(u,v,f),min(r,41-r)/20,(4.9 if r>20 else 0)-b),
                        plate,lining=True)
                g.line([shell(v,k/20,-b) for k in range(21)],1.96 if j<3 else 2.316,'brass',n=6)
                for k in (0,1):
                    g.line([shell(blend(u,v,z/5),k,-b) for z in range(6)],2.14,'brass',n=6)
                if i:
                    for side in (-1,1):
                        for t in (.26,.412):
                            p=shell(v-(.081 if j<3 else .144),.5+t*side,-b-.664)
                            g.oval(p,(2.931,3.126,3.248),'brass',7,4)
            g.line([shell(.026,j/18,-9.246) for j in range(19)],
                   [3.99,5.21,6.43,5.49,4.82],'brass',n=7)
            g.line([shell(.063,j/18,-12.549) for j in range(19)],1.81,'gold',n=5)
            if not i:
                # The design reads in profile on the right, with a second
                # spiral visible around the back of the shoulder.
                with g.part('Ram'):
                    # The gilded relief stands on a socketed boss cast
                    # into the upper shell. Bridge the space at the temple.
                    g.oval((-111,181,4),(24.65,31.43,36.73),plate,n=14,r=9,rot=ry(-1.28)@rx(-.16))
                    g.oval((-124,180,4),(16.23,30.23,30.21),'bronze',n=14,r=8,rot=rz(.226))
                    g.ring((-131,178,4),(24.1,29.3),2.46,'brass',normal=(-1,-.28,.136),n=18)
                    ram(g,(-129.4,177,7),ry(-1.282)@rx(-.011)@rz(.107),.908,True)
                    g.oval((-65,215,57),(8.2,8.2,5.8),'brass',10,6)
                    g.ring((-65,215,59),8.1,1.93,'bronze',normal=Z,n=12)
        with g.part('Sleeves',weight=rolling_arm(g,i,names)):
            g.sweep(sx(s,[(61,218,0),(82,222,-5),(103,235,-6),(123,244,-7),
                          (153,251,-7),(164,254,-7),(182,254,-7),(201,255,-6),
                          (223,257,-4),(235,258,-4),(250,258,-4)]),
                    [25,38,38,31,26,24,24,27,21,17,14],Paint('leather','fb',.872,.863,1.11),
                    [25,41,38,33,26,24,25,24,18,16,15],n=14,r=22)
        with g.part('Sleeves',names[1]):
            for x,y,z,r in [(119,243,-7,31.8),(129,246,-7,30.91),(146,250,-7,29.9)]:
                g.ring((s*x,y,z),(r,r+1.173),(2.768,4.42 if x==146 else 2.186),
                       'brass' if x==146 else 'onyx',normal=(s,.261,0),n=14,k=6)
            g.oval((s*163,254,-10),(21.64,29.83,30),plate,14,8,power=.784)
            with g.part(pos=(s*158,256,-33),rot=ry(pi)):
                g.loft([(-29,4,8),(-22,13,11),(0,21,16),(19,15,12),(26,4,5)],
                       plate,n=10,smooth=False)
        with g.part('Bracers',names[2]):
            with g.part(pos=(s*180,252,-7),rot=axes(V((-s*.057,1,0)).normalized(),
                         V((s,.057,0)).normalized(),Z)):
                g.loft([(-3,19,21),(-1,32,31),(3,33,32),(8,31,30),(25,26,29),
                        (47,21,25),(60,19,19),(63,21,21),(66,20,20),(68,17,17)],
                       plate,16,power=.851)
                for y,a,b in ((1,33,32),(8,31,31),(47,21,25),(64,21,21)):
                    g.ring((0,y,0),(a,b),(1.877,2.218),
                           'brass' if y!=47 else 'onyx',n=16,power=.861)
                for side in (-1,1):
                    g.line([(x,y,side*z) for x,y,z in
                            [(-25,7,17),(-18,10,26),(-8,23,28),(-10,36,25),(-7,50,23),(-3,65,21)]],
                           [1.71,2.73,2.87,1.6,.848],'brass',n=7,r=9)
                    g.line([(x,y,side*z) for x,y,z in
                            [(-12,10,28),(0,13,30),(4,24,28),(1,32,28),(-3,44,26)]],
                           [.956,2.116,1.292,.294],'gold',n=6,r=8)
        hand(g,i,84,48,29,Paint('basalt','fb',.78,.78,filter=iron),'onyx',
             rich=True,nail='steel',knuckle=.035)
        with g.part('Bracers',names[3]):
            g.oval((s*263,247,-6),(20.13,9.82,21.28),plate,10,6,power=.654)
            g.line(sx(s,[(271,246,14),(269,239,6),(267,238,-5),(267,241,-19),(267,245,-25)]),
                   1.73,'brass',n=5)
    with g.part('Ram','Chest'):
        ram(g,(49,213,61),ry(.456)@rx(-.316),.391,False)
        g.socket('Ram',(53,213,72),'Chest')



def hose(g):
    for i,s in enumerate(SIDES):
        k=str(i)
        a,b,c=legs(g,i,(40,383,0),(59,527,12),(74,654,-4),(80,683,64))
        steel=Paint('steel','all',.765,.871,1.091,filter=iron)
        bronze=Paint('brass','all',.917,1.016,1.113,filter=metal)
        with g.part('Legs',weight=gradient(1,(368,'Pelvis'),(411,a),(505,a),(541,b),(637,b),(658,c))):
            g.sweep(sx(s,[(41,361,0),(42,387,0),(43,411,4),(48,438,5),
                          (50,466,8),(52,489,8),(57,514,11),(59,527,12),
                          (61,541,9),(64,570,3),(66,593,-2),(72,633,-5),(74,661,-4)]),
                    [25,31,34,37,35,30,27,24,23,25,24,17,14],Paint('leather','all',.759,.813),
                    [33,37,40,44,41,38,31,29,25,27,21,19,17],n=14,r=22)
        with g.part('Cuisses',a,pos=(48*s,465,7),rot=rz(-.115*s)):
            g.ring((0,21,0),(37,39),(1.6,6),'leather',n=16,power=.85)
            def knee(v,t,a):
                v.y+=6.41*step(.421,1,t)*cos(a*3.1)
                return v
            g.loft([(-62,32,31),(-52,39,39),(-37,40,45),(-17,41,43),
                    (7,38,42),(27,35,38),(33,33,34),(37,30,30)],
                   steel,18,power=.894,warp=knee)
            g.ring((0,31,0),(34,37),2.16,'onyx',n=18,power=.894,
                   warp=lambda v,t,u:knee(v,1,t*tau))
        with g.part('Greaves',b,pos=(59*s,526,12),rot=rz(-.116*s)@rx(-.116)):
            def shins(v,t,a):
                v.y-=13.17*step(.696,1,t)*abs(cos(a))**3
                v.y-=10*step(.23,0,t)*abs(sin(a))
                v.z+=3.8*max(0,cos(a*4))*max(0,cos(a))
                return v
            g.loft([(23,26,27,-2),(26,31,32,-2),(34,32,33,-2),
                    (51,31,32,-4),(71,26,27,-5),(84,24,23,-4),
                    (105,21,22,-2),(119,23,24,0),
                    (135,26,27,2),(140,27,29,2),(143,24,27,2)],
                   bronze,n=22,power=.883,warp=shins)
            g.ring((0,24,-2),(31,32),(1.551,2.77),'brass',n=20,
                   warp=lambda v,t,u:shins(v,0,t*tau))
            g.ring((0,140,2),(27,29),(2.14,2.63),'brass',n=22,
                   warp=lambda v,t,u:shins(v,1,t*tau))
            for q in SIDES:
                g.line(sx(q,[(30,27,8),(21,42,21),(11,61,24),(5,78,23),(3,111,25),(0,128,34)]),
                       [.53,1.94,1.434,.617,.13],'brass',n=5,r=8)
                g.line(sx(q,[(26,43,17),(17,56,22),(11,80,22),(9,102,22),(9,116,26)]),
                       [.528,1.578,1.172,.301],'bronze',n=5,r=7)
        # Place the relief on the bisector of the leg. This keeps the
        # lower lip above the toes in the deepest crouch.
        knee=g.joint('Patella'+k,(59*s,527,12),b,tail=(59*s,527,56))
        with g.part('Poleyns',knee,pos=(59*s,527,12),rot=ry(.169*s)):
            g.oval((0,0,17),(25.23,26.67,25.9),steel,n=12,r=7)
            g.loft([(-29,4,6,36),(-25,13,10,36),(-17,23,16,34),(-4,28.5,18,33),
                    (8,29,21,32),(21,20,16,32),(26,11,11,31),(30,3,7,31)],
                   bronze,n=14,power=.731,warp=lambda v,t,a:v+Z*(3.74*cos(4*a)*max(0,cos(a))))
            for q in SIDES:
                g.line(sx(q,[(0,-26,45),(12,-23,45),(23,-11,47),(26,5,45),
                             (14,22,44),(0,28,41)]),[.664,1.731,1.839,.551],'brass',n=5,r=8)
                g.line(sx(q,[(18,-4,52),(16,1,55),(9,3,54),(3,14,55),(0,24,47)]),
                       [.54,2.178,2.622,.478],'brass',n=6)
        with g.part('Sabatons',c,pos=(74*s,654,-4),rot=ry(.161*s)):
            g.loft([(-21,17,21),(-11,21,27,3),(3,22,26,4),(15,23,39,11),
                    (22,24,45,19),(31,26,51,23),(37,26,53,24)],Paint('leather','all',.432,.821),
                   n=18,power=.693)
            g.loft([(33,26,52,24),(36,28,55,24),(40,28,55,24),(42,26,53,24)],
                   'onyx',18,power=.653)
            for j in range(3):
                depth=13+17.96*j
                y=j*8
                def scale(v,t,a):
                    v.y+=7.19*cos(a)
                    return v
                g.loft([(y-7,17,16,depth),(y-1,24,21,depth),(y+4,27,25,depth),
                        (y+10,27,28,depth),(y+16,27,29,depth)],Paint('brass','all',.328,.905,1.,filter=metal),16,power=.766,warp=scale)
                g.ring((0,y+3,depth),(27,25),1.86,'brass',n=16,power=.766,
                       warp=lambda v,t,u:scale(v,1,t*tau))
            g.ring((0,33,23),(26.87,53),1.81,'brass',n=18,power=.669)
            # Polished top lips of the individual overlapping toe plates.
            for j in range(3):
                y=1.97+8.41*j
                z=27.46+17.89*j
                curve=[(sin(q*pi/12)*26.41,y+8.32*(1-cos(q*pi/12)),z-7.11*abs(sin(q*pi/12)))
                       for q in range(-6,7)]
                g.line(curve,1.81,'bronze',n=6)
                g.line([V(x)-D*.916-Z*1.36 for x in curve],1.29,'gold',n=5)
            g.socket('Sole'+k,(0,42,17),c)



def apron(g):
    # The long front tongue is independent of the silk over both thighs.
    # Split the side plates over the hips into three overlapping lames.
    g.joint('Forward',(0,348,54),'Pelvis',tail=(0,462,68))
    g.joint('Behind',(0,348,-52),'Pelvis',tail=(0,467,-64))
    with g.part('Belt','Pelvis'):
        def bow(v,t,a):
            v.y-=13.98*abs(sin(a))*step(.15,.86,t)
            return v
        g.loft([(316,66,51),(319,69,55),(324,69.4,55.8),
                (344,69.12,56),(356,71,55),(361,70,53),(366,65,52)],
               Paint('brass','all',.944,1.377,1.11),32,warp=bow,power=.886)
        for t,y in ((.167,319),(.83,361)):
            g.ring((0,y,0),(69,54),2.66,'brass',n=32,power=.886,
                   warp=lambda v,j,u:bow(v,t,j*tau))
        def badge(v,t,a):
            v.y+=6.71*abs(sin(a))*(1-2*t)
            return v
        g.loft([(321,18,4,56),(327,31,9,55),(345,32,12.41,55),(359,28,8,55),
                (367,12,4,55)],Paint('brass','front',.929,1.43,1.11),12,warp=badge)
        for s in SIDES:
            g.line(sx(s,[(0,323,61),(27,331,60),(30,343,60),(27,354,60),(0,366,61)]),
                   1.418,'brass',n=5)
        g.jewel((0,343,68),10.53,'bronze',n=6)
    silk=Paint('wine','all',.71,.937,1.103)
    dye=Paint('crimson','fb',.841,.886,1.01)
    ironcloth=Paint('steel','all',.793,.884,1.058,filter=iron)
    def hem(k,a):
        return 18.4*max(0,cos(a))**3+8.64*max(0,-cos(a))**3
    for i,s in enumerate(SIDES):
        k=str(i)
        def shift(t,p):
            if t<.24:return bind('Pelvis','Thigh'+k,step(0,.24,t))
            a=abs(p.x)
            return bind('Thigh'+k,'Forward' if p.z>0 else 'Behind',step(52,12,a)*step(.24,.89,t))
        def tasset(t,p):
            return bind('Pelvis','Thigh'+k,step(354,420,p.y))
        with g.part('Himation',weight=shift):
            drape(g,[(337,64,47,0),(361,73,55,0),(390,77,59,1),(427,89,66,0),
                     (447,91,67,0),(462,92,68,0)],s*.025,s*(pi-.021),silk,n=26,r=11,
                  folds=9,depth=[1.43,3.713,3.186],thickness=3.17,wave=2.14,
                  hem=hem,trim=('bronze',1.281))
        with g.part('Tassets',weight=tasset):
            for j in (2,1,0):
                y=335+j*25
                w=72+6.85*j
                d=52+4.41*j
                profile=[(y,w,d,-1),(y+8,w+2.18,d+3,-2),
                         (y+17,w+4.21,d+6.54,-2),(y+27,w+7,d+8.9,-2),
                         (y+32,w+9,d+9.1,-2)]
                curve=drape(g,profile,.691*s,2.52*s,ironcloth,n=13,r=6,folds=2,depth=.46,
                            thickness=5.1,hem=lambda k,a:16*(1-abs(k-.5)*2)**1.169,
                            trim=('brass',2.068),edge=('onyx',1.337),fitted=True)
                for t in (.167,.849):
                    g.oval(curve(.64,t,-.143),(2.77,3.01,2.89),'brass',7,4)
        for name,f in (('Forward',1),('Behind',-1)):
            def sash(t,p):
                return bind('Pelvis',name,step(349,392,p.y))
            with g.part('Pteruges',sash):
                drape(g,[(344,71,55,0),(371,81,62,0),
                         (410,84,66,0),(477,91,74,0)],
                      s*(.0 if f>0 else pi),s*(.343 if f>0 else pi-.343),dye,n=8,r=8,
                      folds=2,depth=1.778,thickness=3.6,
                      hem=lambda k,a:13.6*(1-k) if f>0 else 6.7*(1-k),
                      trim=('brass',1.043))
                for j in range(3 if s>0 else 2):
                    center=(0,.246,.467)[j if s>0 else j+1]
                    w=.11
                    offset=0 if f>0 else pi
                    y=(459-48*center**1.61)-(6.7 if f<0 else 0)
                    edge=drape(g,[(342,71,56,0),(361,76,62,0),(395,84,69,0),(y,91,78,0)],
                               offset+s*(center-w),offset+s*(center+w),
                               Paint('leather','fb',.136,.827,1.041),
                               n=6,r=8,depth=.39,folds=1,thickness=3.51,
                               hem=lambda k,a:12.27*(1-2*abs(.5-k)),fitted=True)
                    g.line([edge(1,k/6,-.008) for k in range(7)],1.231,'bronze',n=4)
                    for tt in (.311,.661,.928):
                        p=edge(tt,.5,-.047)
                        g.oval(p,(2.971,2.971,2.254),'brass',6,4)



def kiln(g):
    # A portable brazier. Its live centre and split vents are legible from
    # the arena camera. The complete prop lives in the animated palm frame.
    def scorched(p,n,u,v,c):
        # Cast flecks and two engraved lines. The bright strips remain
        # visible through the gaps between the older oxidised collars.
        shade=.911+.117*np.cos(23*u+3.46*np.cos(7*v))+.127*np.sin(v*18.6)
        inner=np.cos(8*pi*u+np.sin(4*pi*v))
        line=np.exp(-((np.abs(inner)-.864)/.113)**2)
        return c*(shade-.393*line-.163*np.cos(6.283*v))[...,None]
    alloy=Paint('brass','none',density=.812,filter=scorched)
    scale=Paint('steel','none',density=.866,filter=scorched)
    with g.part('Kiln','Palm1',pos=(277,280,-4),rot=ry(.269)):
        g.socket('Grip',(0,0,0),'Palm1')
        g.socket('Coal',(0,0,157),'Palm1')
        g.socket('Blast',(74,0,160),'Palm1')
        g.socket('Cinder',(-74,0,160),'Palm1')
        g.sweep([(0,0,-66),(0,0,-47),(0,0,-33),(0,0,39),(0,0,61),(0,0,108),(0,0,144)],
                [8.36,9.414,8.32,7.88,8.49,10.431,12.41],'leather',n=12,r=9)
        for t in range(13):
            g.ring((0,0,43.89+t*5.396),8.51+t*.171,1.367,'bronze' if t%3 else 'brass',
                   normal=(.126,.287,1),n=10,k=4)
        for t in (-57,-44,-31,36,43,91,99,111):
            g.ring((0,0,t),11.23,(1.762,3.514),'brass' if t in (-44,43,111) else 'bronze',normal=Z,n=10,k=5)
        g.sweep([(0,0,-47),(0,0,-62),(0,0,-68),(0,0,-76)],
                [11.342,16.51,13.43,5.342],'brass',n=9,r=5,smooth=False)
        g.jewel((0,0,-67),11.3,'ember',-Z)
        with g.part(pos=(0,0,159),rot=axes(-D,X,Z)):
            # Barrel and stepped octagonal end caps with enamel channels.
            g.loft([(-76,38,38),(-72,47,47),(-47,46,46),(-43,44,44),
                    (43,44,44),(47,46,46),(72,47,47),(76,38,38)],'onyx',12,power=.533,smooth=False)
            g.loft([(-46,38,37),(-33,47,46),(33,47,46),(46,38,37)],scale,12,power=.661,smooth=False)
            for s in SIDES:
                for y,w,r,m in ((76,42,4,alloy),(68,47,4.611,'bronze'),
                                (57,46,3.19,'ember'),(48,47,5.91,alloy),
                                (37,45,2.4,'flame'),(28,46,5.14,'steel')):
                    g.ring((0,s*y,0),(w,w),(r,r*1.14),m,n=12,k=5,power=.549,smooth=False)
                g.loft([(s*76,34,34),(s*79,35,35),(s*83,29,29)],
                       scale,12,power=.532,smooth=False)
                g.jewel((0,s*83,0),24,'bronze',D*s,n=8,depth=.346)
                g.ring((0,s*93,0),12.8,1.51,'ember',normal=D*s,n=10,k=4)
                for j in range(8):
                    with g.part(rot=ry(j*pi/4)):
                        g.line([(0,91*s,6),(0,94*s,13),(0,86*s,26),(0,79*s,39)],
                               [1.68,3.349,2.067,.817],'brass' if j%2 else 'gold',n=5)
                for side in SIDES:
                    g.sweep([(32*s,y,side*z) for y,z in
                             [(-58,36),(-48,41),(-23,40),(0,45),(26,40),(48,41),(58,36)]],
                             [1.759,5.714,5.146,6.176,5.384,5.53,1.77],'brass',
                             [1.61,4.99,4.68,6.46,4.68,4.99,1.61],n=6,r=8,smooth=False)
            for side in SIDES:
                with g.part(rot=rz(pi/2*side)):
                    # Recessed solar vent on each cheek of the brazier.
                    g.jewel((0,46,0),35.81,'onyx',D,n=12,depth=.32)
                    g.ring((0,56,0),27.45,3.46,'brass',n=16,k=5)
                    g.ring((0,59,0),20.31,1.783,'flame',n=16,k=4)
                    g.loft([(53,14,14),(58,17.74,17.74),(66,10.33,10.33)],
                           'ember',8,smooth=False)
                    g.loft([(66,9,9),(68,6,6)],'bright',8,smooth=False)
                    for j in range(8):
                        with g.part(rot=ry(j*pi/4)):
                            g.line([(0,58,14),(0,60,21),(0,58,29),(0,48,42)],
                                   [1.9,3.621,4.137,.612],'gold' if j%2==0 else 'brass',n=5)
        g.sweep([(0,0,196),(0,0,211),(0,0,223)],
                [18.73,14.61,5.73],'brass',n=8,r=4,power=.831,smooth=False)
        g.jewel((0,0,218),14.7,'ember',Z)



def make():
    g=base()
    gild(g)
    crest(g)
    cuirass(g)
    shoulders(g)
    hose(g)
    apron(g)
    kiln(g)
    head=np.concatenate([s.points.reshape(-1,3) for s in g.groups['Kiln']])
    g.anchors['sole']=(head-np.asarray(g.bones['Palm1'][0]))*np.array([1,-1,1])*g.scale
    for j,k in enumerate(('0','1')):
        foot=np.concatenate([s.points.reshape(-1,3) for s in g.groups['Sabatons'] if s.weights[0]=='Foot'+k])
        g.anchors['boot'+k]=(foot-np.asarray(g.bones['Foot'+k][0]))*np.array([1,-1,1])*g.scale
    for name,length in [('Idle',4.01),('Move',1.112),('Arrive',.802),('Hammer',2.068),('Fall',.61)]:
        g.clips[name]=length,lambda p,t,name=name:play(p,t,name)
    return g


def play(p,t,name):
    a=tau*t
    idle=float(name=='Idle')
    arrive=float(name=='Arrive')
    march=float(name=='Move')
    slam=float(name=='Hammer')
    fall=float(name=='Fall')*step(.028,.891,t)
    breath=sin(a-.41)
    high=cos(a-.41)
    walk=march*sin(a)
    shift=march*cos(a)
    press=arrive*pulse(t,.327,.487,.848)
    sky=arrive*step(.442,0,t)
    turn=idle*pulse(t,.136,.343,.561)-.63*idle*pulse(t,.587,.737,.909)
    # First draw back, brace, hold just long enough for the warning and
    # then accelerate through the top of the arc to the contact frame.
    dip=slam*pulse(t,.017,.106,.236)
    early=slam*pulse(t,.028,.257,.398)
    load=slam*pulse(t,.143,.352,.509)
    raise_=slam*step(.061,.34,t)*step(.493,.373,t)
    drop=slam*step(.383,.508,t)*step(.848,.584,t)
    release=slam*pulse(t,.381,.46,.54)
    shock=slam*pulse(t,.481,.544,.69)
    rebound=slam*pulse(t,.538,.64,.885)
    lift=slam*pulse(t,.599,.811,.998)
    lag=slam*pulse(t,.43,.544,.726)
    ready=drop+press+.39*fall
    crouch=clamp(.321*dip+ready+.34*sky+.46*fall)
    y=-.086+.012*breath-.016*march-.038*(walk*walk)-.194*crouch+.043*load+.004*shock-.188*drop-.038*load-.023*slam*pulse(t,.47,.497,.518)
    z=.061*load+.243*drop+.076*fall-.057*dip+.021*high
    x=.027*high-.051*shift-.016*drop+.015*load
    p.set('Pelvis',2.14+8.54*ready,-6.12-9.16*walk+6.4*load-8.3*drop,
          -1.67*shift-1.42*high+3.94*load,p=(x,y,z))
    p.legs(.052,0,.066,.226*march,.104*march,t)
    p.set('Root',p=(0,sky*1.12,0))
    p.set('Spine',4.8+1.71*breath+4.84*march-8.3*load+18.74*ready+9*fall,
          -3.1+9.1*walk+9.14*load-9.15*drop,2.1*high+3.41*load-5.67*drop)
    p.set('Chest',2.13+1.56*breath-14.11*load+14.2*ready+6.3*fall+4.2*dip,
          -2.91+8.81*walk+7.43*load-6.41*drop+1.1*breath,1.3*shift+1.2*breath+3.13*load-3.77*drop)
    p.set('Neck',-4.1-1.26*breath+8*load-12.19*ready-5.37*fall,
          5.2-10.69*load+8.3*drop-3.71*walk+4.2*turn,-3*load+3.56*drop)
    p.set('Head',-1.74+1.13*sin(a+.714)+8.4*load-12.27*ready-4.2*march-3.67*fall+7.82*shock,
          8.18-11.97*load+11.7*drop-3.94*walk+9.4*turn,
          -.9*breath-3.78*load+2.67*drop)
    p.set('Plume',2.43*high-4.29*march*cos(2*a)+9.38*load-13.74*drop+11.1*lag-7.7*lift,
          -3.34*turn-3.36*walk+3.21*load-6.46*shock,-2.36*breath+5.13*load)
    p.set('Stream',3.65*breath+7.8*march*sin(a*2-.45)+12*load-13*lag+8.41*rebound,
          6.66*high+4.09*walk-13*shock-9.3*turn,-4.36*walk+5.13*load)
    p.set('Forward',-15.91+1.06*high-18.7*abs(walk)-32*ready-9.1*sky-13*fall-9*shock,
          .88*breath-9.3*shift-4.4*load,2.7*breath-4.41*lag)
    p.set('Behind',6.82+3.09*breath+13.7*abs(walk)+23.1*ready+8*sky+5.9*fall,
          -.51*turn-3.7*shift+3.12*load,2.06*breath+4.3*lag)
    for i,s in enumerate(SIDES):
        k=str(i)
        arm=i*raise_
        p.set('Clav'+k,2.21*breath-5.46*arm,-s*(2.711+3.91*load+8.11*drop)+3.6*walk,
              s*(2.12+1.36*breath+9.17*arm-3*drop+2.1*sky))
        p.set('Cop'+k,-6.31+8.3*arm+1.39*high,-s*(3.25+3.24*raise_-5.1*drop),
              s*(-10.36+1.26*breath+4.2*sky+6.26*arm+6.3*release+5.3*lag+1.6*shift))
        if i:
            # Keep the swing in a continuous vertical plane in world space.
            # Aim the elbow independently through the shoulder's high point.
            sweep=slam*step(.102,.344,t)*step(.504,.363,t)
            theta=radians(7+3.46*breath-16*walk-2.7*dip+144*sweep+
                          9.1*release+.087*drop+9.85*lift+16*sky+15.18*press+3.56*fall)
            travel=V((0,-cos(theta),sin(theta)))
            ahead=V((0,sin(theta),cos(theta)))
            wide=.673+.041*high+.125*sweep+.068*press+.182*fall+.043*shift+.051*drop
            reach=.839+.018*breath+.053*march+.106*drop+.049*release-.026*sky
            a1='Arm1'
            a2='Elbow1'
            arm_length=(p.bind(a1)-p.bind(a2)).length+(p.bind(a2)-p.bind('Palm1')).length
            now=p.world(a1)[1]
            outward=(travel+X*wide).normalized()
            p.two(a1,a2,'Palm1',now+outward*(reach*arm_length),X*.677-ahead*1.074)
            mid=p.world(a2)[1]
            end=p.world('Palm1')[1]
            def along(x):
                x=x.normalized()
                z=x.cross(X).normalized()
                return axes(x,z.cross(x).normalized(),z)
            # Set the entire arm frame. Using the shortest quaternion
            # between two directions alone loses the twist near the crest.
            def rest(x):
                x=x.normalized()
                y=Z.cross(x).normalized()
                return axes(x,y,x.cross(y))
            upper=along(mid-now)@rest(p.bind(a2)-p.bind(a1)).transposed()
            lower=along(end-mid)@rest(p.bind('Palm1')-p.bind(a2)).transposed()
            p.place(a1,rotation=upper.to_quaternion())
            p.place(a2,rotation=lower.to_quaternion())
            bank=.084+.049*breath+.017*shift-.266*sweep-.229*drop
            roll=radians(7.7+6.34*sweep-31.3*drop)
            p.place('Palm1',rotation=(ry(bank)@rx(-roll)@lower).to_quaternion())
            p.grip(i,.941)
        else:
            wrist=V((.293+.023*high,-.669+.043*breath+.153*walk,.483-.061*breath+.329*walk))
            wrist=wrist.lerp(V((.103,-.264,.792)),load)
            wrist=wrist.lerp(V((.811,-.433,-.313)),drop)
            wrist=wrist.lerp(V((.698,-.493,-.116)),press)
            wrist=wrist.lerp(V((.564,-.517,.422)),sky)
            wrist=wrist.lerp(V((.492,-.715,.176)),fall)
            p.arm(i,wrist,(.834,-.59,-.552),-21+8.4*breath-16.6*load+29.64*drop,(3.6,-7.2,-5.66))
            p.grip(i,.658-.287*load-.321*drop-.19*sky-.197*fall+.084*breath,1.6+4.26*drop)


    # Pin the low corner while the body recoils. Translate at the pelvis
    # and refit the legs, leaving the planted soles at the same locations.
    contact=slam*step(.488,.5,t)*step(.614,.583,t)
    if contact:
        m,v=p.world('Palm1')
        pts=p.g.anchors['sole']@np.array(m.to_matrix()).T+np.array(v)
        point=V(pts[np.argmin(pts[:,1])])
        p.add('Pelvis',p=(V((.513,.0015,1.327))-point)*contact)
        p.legs(.052,0,.066)

    if slam:
        # Step out of the way of the descending kiln. The free-side boot
        # catches the weight and the rear heel rolls up over the toe.
        feet=step(.251,.468,t)*step(.784,.603,t)
        brace=step(.058,.171,t)*step(.93,.789,t)
        rollup=step(.375,.505,t)*step(.806,.612,t)
        pass0=pulse(t,.251,.391,.468)+pulse(t,.603,.702,.784)
        pass1=pulse(t,.058,.119,.171)+pulse(t,.789,.852,.93)
        for k,s in enumerate(SIDES):
            n=str(k)
            foot='Foot'+n
            ankle=p.bind(foot)+V((.052*s,0,.066*s))
            tilt=(1.03*rollup+.136*brace-.051*pass1 if k else .084*feet+.129*pass0)
            rot=q(tilt*180/pi,5*s)
            pivot=V((0,-ankle.y,.274))
            pivot=q(0,5*s)@pivot-rot@pivot
            up=(.074*pass1 if k else .136*pass0)
            delta=V((s*(.054*brace if k else .057*feet),0,
                     -.412*brace if k else .584*feet))
            ankle+=delta+pivot
            boot=p.g.anchors['boot'+n]
            ankle.y=up-float((boot@np.array(rot.to_matrix()).T)[:,1].min())
            p.two('Thigh'+n,'Shin'+n,foot,ankle,(s*(.33-.56*rollup*k),0,1.))
            p.place(foot,rotation=rot)
    for k in ('0','1'):
        thigh=p.world('Thigh'+k)[0]
        shin=p.world('Shin'+k)[0]
        p.place('Patella'+k,rotation=thigh.slerp(shin,.522))
