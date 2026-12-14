"""The Last Mourner. Work in a 700-unit square. The open crown, orbit
and jaws are sculpted at the scale of the portrait. The same geometry
has to read as a single white shape under the hood from the arena.
"""
from forms import *
from anatomy import *
from animation import pulse, value, q
from enamel import Relief


def base():
    g=Studio('reaper',700,46,665,2.32,100000)
    g.view['left']=(356,1,0)
    g.view['right']=(344,1,0)
    g.radius=.412
    g.capsule_height=2.19
    trunk(g,(0,331,0),(0,281,3),(0,223,2),(0,163,1),(0,119,4),(0,102,37))
    g.socket('Breast',(0,214,65),'Chest')
    g.joint('Mandible',(0,114,11),'Head',tail=(0,139,43))
    return g


def calcite(p,n,u,v,c):
    x,y,z=p.transpose(2,0,1)
    b=np.clip(c.mean(2)*.687+.309,.322,.928)
    rim=np.exp(-((abs(x)-12.46)/9.76)**2-((y-102.4)/6.43)**2)
    bone=b+.043*np.sin(x*.84+np.sin(2*y+.314)-z*2.35)-.133*rim
    bone-=.212*np.clip((31-z)/12,0,1)
    return bone[...,None]*np.array([.996,.839,.631])


def hide(p,n,u,v,c):
    tone=np.clip(c.mean(2)*.618+.054,.121,.37)
    return tone[...,None]*np.array([.986,.729,.653])


def brass(p,n,u,v,c):
    b=np.clip(c.mean(2)*1.12+.241,.344,.961)
    return b[...,None]*np.array([.91,.73,.486])


def iron(p,n,u,v,c):
    b=np.clip(c.mean(2)*.903+.061,.105,.472)
    return b[...,None]*np.array([1.043,1.,1.029])


def skull(g):
    base=Paint('bone','portrait',.943,3.54,1.04,filter=calcite,detail=.89)
    rim=Paint('bone','front',.968,3.197,.976,filter=calcite)
    teeth=Paint('teeth','front',.979,2.497,1.026,filter=calcite,detail=.87)
    def hollow(v,t,a):
        x=abs(v.x)
        incisor=step(91,103,v.y)*step(126,114,v.y)
        nasal=incisor*step(7.31,1.39,x)
        orbit=step(93,100,v.y)*step(109,103,v.y)*step(22,16,x)*step(2,8,x)
        temple=exp(-((x-21)/5.716)**2-((v.y-98)/10.711)**2)
        v.z-=step(.013,.473,cos(a))*(orbit*9.47+nasal*5.61+temple*4.1)
        return v
    with g.part('Skull','Head'):
        g.loft([(61,5,7,9),(64,13,16,10),(70,21,24,10),(79,24,30,11),
                (86,25,33,12),(90,25.64,33.2,12.41),(94,25,32,12.33),
                (98,24,29,11),(102,24.71,29,10.6),(106,24,30,10.92),
                (110,24.13,32.4,11.42),(114,21.13,29,13),(117,16,24,18),
                (120,13,12.49,31),(124,11,7.4,34.4)],base,n=36,power=.886,warp=hollow)
        brow=Relief(g.groups['Skull'][0])
        # The black septum and two lobes sit behind a pair of fluted edges.
        g.loft([(99,.614,1.446,43.24),(104,1.436,2.414,43.637),(109,2.891,4.81,43.39),
                (115,4.609,5.571,42.391),(118,3.613,3.431,42.763),(119,.441,1.42,42.868)],
               'void',12,power=.861,warp=lambda v,t,a:v-D*(step(4,0,abs(v.x))*step(113,119,v.y)*3.23))
        for i,s in enumerate(SIDES):
            with g.part(scale=(s,1,1)):
                g.line([(1.14,97,46.6),(1.8,103,46.73),(4.33,110,45.21),
                        (5.66,115.9,45.62),(3.3,118.67,45.97),(1.46,117.73,46.13)],
                       [2.41,1.88,1.43,1.09,.73,.52],rim,n=7,r=10)
                # Eye sockets have an undercut inner rim. The pupil sits
                # inside the opening instead of following the hood texture.
                orbit=list(map(V,[(2.92,101.26,43.91),(4.17,100,44.82),(7.7,98.71,43.39),
                        (14.12,95.84,40.93),(18.86,95.94,36.16),(20.28,99.07,33.66),
                        (19.92,103.42,34.16),(17.196,105.97,37.14),(12.462,106.27,40.6),
                        (8.673,105.63,42.64),(5.273,104.06,43.58)]))
                outer=list(map(V,[(.617,100.16,44.73),(1.42,94.36,44.9),(5.36,91.74,44.72),
                        (14.01,89.41,42.52),(21.72,89.323,34.16),(25.826,98.11,22.58),
                        (26.437,108.21,21.83),(23.611,112.6,29.03),(14.41,111.02,38.988),
                        (8.8,111.866,43.634),(4.616,109.54,45.5)]))
                def trace(points,t):
                    u=t*len(points)
                    a=int(u)
                    return points[a%len(points)].lerp(points[(a+1)%len(points)],u-a)
                def cell(j,k,t,u):
                    r=min(k,11-k)/5
                    edge=trace(orbit,t)
                    shell=trace(outer,t)
                    tip=edge.lerp(shell,r)
                    summit=3.12+1.6*max(0,sin(2*pi*t))
                    tip.z+=(1-abs(r-.376)*1.371)*summit
                    if k>5:tip.z-=3.9-r*.813
                    return tip
                g.patch(33,12,cell,rim,loop=True)
                def inset(j,k,t,u):
                    edge=trace(orbit,t)
                    w=min(k,7-k)/3
                    q=V((11.97,101.34,36.638))
                    r=q.lerp(edge,blend(.037,1.237,w))
                    r.z+=(-1.11+1.083*w)-(k>3)*2.527
                    return r
                g.patch(33,8,inset,'void',loop=True)
                # Brow ridge, glabella and sweeping cheek arches.
                g.line([(1,98,46.87),(4.51,96.37,47.73),(9.67,94.36,46.27),
                        (14.6,92.63,44.2),(21.12,90.43,33.66)],
                       [1.71,2.78,2.81,2.019,.431],rim,n=8,r=9)
                g.sweep([(7.2,122.4,42),(8,116,43),(10.31,111.27,42.64),
                         (14.74,109.663,40),(20.77,111.974,35.694),(24.41,109.87,27.87),
                         (26.14,107,17.33)], [1.98,3.19,3.6,3.32,3.41,2.57,1.33],
                        base,[2.98,4.23,3.41,2.913,3.177,3.436,2.4],up=D,r=13,n=9)
                g.line([(6.64,119.35,45.373),(7.46,114.417,45.5),(10.673,110.574,44.963),
                        (15.83,108.62,42.22),(21.11,110.77,37.42),(24.81,109.63,31.17)],
                       [.296,.38,.604,.691,.421,.094],base,r=10,n=5)
                g.oval((12.027,101.46,37.716),(2.113,.899,1.783),'ruby',10,5,rot=ry(.303))
                g.oval((12.07,101.44,38.969),(1.263,.536,.823),'rose',9,5,rot=ry(.318))
                g.socket('Eye'+str(i),(12.07,101.49,40.1),'Head')
                # A shallow funerary mark cut into each side of the brow.
                for path0 in [
                    [(2.1,95.7,46.46),(3.31,91.112,46.212),(8.44,87.36,44.54),
                     (11.26,84.31,42.2),(11.4,81,40.14),(9.16,78.51,39.981)],
                    [(6.016,88.36,45.43),(4.61,85.483,45.282),(4.83,82.651,43.74),
                     (7.216,81.56,42.24),(8.713,83.17,42.663),(7.543,84.91,43.97),
                     (6.679,84.44,44.61)],
                    [(11.64,93.84,44.95),(15.227,90.636,41.66),(17.6,85.64,37.88)],
                    [(0,91,46.227),(1.44,87.94,46.1),(0,85.51,44.98)]]:
                    edge=brow.trace(path0,14,.12)
                    g.line(edge,[.173,.453,.446,.113],'bronze',n=5)
                    g.line([v-Z*.604 for v in edge],[.539,.884,.779,.371],base,n=5)
        g.loft([(114,7.3,6.41,37.76),(119,12.012,7.76,37.07),
                (122,12.7,7.116,37.33),(125,11.44,6.61,36.714)],base,20,power=.693)
        g.oval((0,124.91,26.497),(14.38,11.97,17.29),'void',16,8)
    with g.part('Chin','Mandible'):
        g.loft([(128,11.681,6.89,37.14),(131,13.18,7.13,36.24),
                (135,12.737,10.443,34.24),(140,9.81,9.319,34.983),
                (144,7.73,6.73,36.643),(146,4.31,3.986,37.676)],
               base,20,power=.654,warp=lambda p,t,a:p-Z*(1.561*exp(-(p.x/1.82)**2)))
        for s in SIDES:
            g.sweep(sx(s,[(4,139,38.31),(11,135,35.618),(16,131.678,26.67),
                           (19.42,127.441,19.914),(21.639,120.163,16.63),
                           (20.63,113.323,13.373)]),[3.89,3.596,3.378,3.69,3.02,4.149],
                    base,[5.45,5.383,5.61,5.779,4.253,3.517],r=11,n=9,up=D,power=.801)
            g.line(sx(s,[(2.2,144,42.37),(5.6,140,43.4),(9.3,136,41.823),(14.33,132.39,35.97)]),
                   [.282,1.376,1.69,.537],rim,n=6,r=8)
    for lower in (False,True):
        with g.part('Teeth','Mandible' if lower else 'Head'):
            for s in SIDES:
                for j in range(7):
                    a=(j+.479)*.218
                    y=126.574-3.71*sin(a)**3
                    r=(13.43-1.09*lower)
                    t=.321*(j==2)+.246*(j==3)
                    w=1.419-.142*sin(a)+.082*cos(j*4.14+2.7*lower)
                    d=2.17-.23*sin(a)
                    mid=(s*r*sin(a),y+(2.295 if lower else -2.849),32.87+r*cos(a))
                    g.oval(mid,(w,2.31+t if lower else 2.854+t,d),
                           teeth if j<4 else 'bone',n=8,r=5,power=.731,rot=ry(a*s))


def soot(p,n,u,v,c):
    x,y,z=p.transpose(2,0,1)
    tone=np.clip(c.mean(2)*.775+.021,.064,.271)
    weather=.027*np.cos(x*.767+np.sin(.794*y)*.218)*np.cos(y*.547)
    return (weather+tone)[...,None]*np.array([.883,.871,1.027])


def hood(g):
    cloth=Paint('slate','all',.963,2.447,1.126,filter=soot,detail=.716)
    # A closed roll sweeps from the scalloped outline, over the brow,
    # down the valley of the seam and back into a dark, lined cavity.
    lip=[(0,71,57),(11,77,51),(19,86,42),(25,99,31),(28,109,24),(33,125,18),
         (37,136,18),(33,145,27),(25,153,35),(11,159,40),(0,164,45)]
    face=[(0,59,39),(19,66,34),(27,80,29),(34,94,21),(37,106,14),(44,120,7),
          (47.6,132,5),(41,146,11),(31,157,24),(15,166,35),(0,170,41)]
    sidewall=[(0,46,-1),(20,53,-3),(32,64,-7),(36,84,-11),(40,104,-13),
          (45,119,-16),(47,130,-12),(41,144,-11),(31,152,-12),(18,159,-9),(0,164,-6)]
    rear=[(0,55,-27),(13,58,-26),(22,68,-31),(26,84,-31),(29,102,-34),
          (34,115,-39),(37,122,-42),(30,135,-37),(17,143,-32),(9,151,-30),(0,153,-29)]
    def path_at(points,t):
        s=-1 if t>.5 else 1
        return mirror(s,path([V(p) for p in points],min(t*2,2-t*2)))
    def outline(t,r):
        a,b,c,d=[path_at(points,t) for points in (lip,face,sidewall,rear)]
        a.y+=.667*sin(129*t)+.988*sin(159*t)*sin(t*pi)
        a.z+=1.417*cos(t*33)+.847*cos(t*91-.431)
        peak=exp(-(min(t,1-t)/.107)**2)
        d.z-=10.1*peak
        d.y+=6.74*peak
        knot=V((0,100,-43.1))
        cap=d.lerp(knot,.423)+V((1,-.38,-8.56))
        v=path([a,b,c,d,cap,knot.lerp(d,.0147)],r)
        turn=t*tau
        lobe=step(69,131,v.y)*step(162,138,v.y)
        fold=sin(turn*13+1.6*r)+1.16*sin(turn*8-2.67*r)+.73*sin(turn*17+.71)
        f=1.6*step(1.,.51,r)*step(.0,.156,r)*lobe*fold
        v+=V((sin(turn),-cos(turn),.714-r))*f
        return v
    def shape(j,k,t,u):
        r=min(k,33-k)/16
        v=outline(t,r)
        if k>16:
            v.x*=.921
            v.y=106+.954*(v.y-106)
            v.z-=2.14-5.7*r
        return v
    for i,s in enumerate(SIDES):
        g.joint('Ear'+str(i),(s*30,109,9),'Head',tail=(s*38,141,21))
    def fabric(t,p):
        w=step(99,149,p.y)*step(1,36,abs(p.x))
        return bind('Head','Ear'+str(int(p.x>0)),w*.91)
    with g.part('Cowl',fabric):
        g.patch(72,34,shape,cloth,loop=True)
        for i,s in enumerate(SIDES):
            side=lambda f:f*.5 if s>0 else 1-f*.5
            v=[outline(side(j/46),0) for j in range(47)]
            g.line(v,[.671,.716,.996,1.093,.797],'hair',n=6)
            for j in range(7):
                t=.623+.041*j
                v1=outline(side(t),.007)
                v2=outline(side(t+.012),.013)
                v3=v1.lerp(v2,.475)-X*(s*1.41)+D*(2+.861*sin(j*4))+Z
                g.sweep([v1,v2,v3],[.81,1.093,.12],'slate',n=5,r=4)
            for j in range(3):
                pts=[outline(side(t),.129+j*.117+.071*sin(t*pi)) for t in (.971,.879,.771,.644,.519)]
                g.line(pts,[1.11,4.717,3.281,2.811,.433],cloth,n=8,r=9)
        g.line([outline(.0,j/24) for j in range(24)],.721,'hair',n=5,wt='Head')
        # A soft light stop. The chin remains free to open over this.
        g.oval((0,110,-6),(36,48,31),'void',16,10,wt='Head')
        g.loft([(110,28,21,3),(128,34,26,2),(144,29,25,5),(156,28,31,5),
                (164,38,33,4),(173,50,37,2)],'hair',16,
               wt=gradient(1,(129,'Head'),(156,'Neck'),(173,'Chest')))
        for j in range(3):
            g.line([(-31,138+j*6,7),(-24,143+j*6,25),(-12,153+j*6,32),
                    (0,155+j*6,34),(12,152+j*6,33),(28,138+j*6,19),(31,131+j*6,3)],
                   [2.661,4.11,3.74,2.37,3.51,2.121],cloth,n=8,r=13,
                   wt=bind('Head','Neck',.176+j*.324))


def cuirass(g):
    lining=Paint('slate','all',.944,1.076,.959,filter=soot)
    pewter=Paint('steel','all',.907,1.416,.977,filter=iron)
    gold=Paint('brass','all',.937,1.438,1.039,filter=brass)
    waist=gradient(1,(223,'Chest'),(271,'Spine'),(292,'Spine'),(312,'Pelvis'))
    with g.part('Hauberk',waist):
        g.loft([(145,25,24,1),(158,56,35,3),(171,74,40,4),(184,73,43,5),
                (202,66,46,6),(224,59,46,6),(243,56,42,5),
                (262,51,39,4),(279,49,38,3),(292,50,37,2),(309,51,38,1),
                (328,58,43,-1),(345,61,44,-2),(368,54,39,-1),(390,37,27,-1)],
               lining,n=26,power=.946,warp=lambda v,t,a:v+Z*(.878*cos(14*a)*cos(a)))
        for s in SIDES:
            g.line(sx(s,[(39,231,32),(33,244,33),(29,271,36),(31,301,34)]),
                   [2.4,2.1,1.74,2.64],'slate',n=6,r=8)
        for j in reversed(range(3)):
            # Fluted descending point. Concentrate the density over this
            # narrow field to carry the pointed arch to the very last row.
            y=216.57+15.23*j
            z=4.7-1.42*j
            panel=drape(g,[(y,63,45,z),(y+11,58,47,z),(y+23,56,46,z),
                           (y+34,53,43,z)],-.534,.534,pewter,n=16,r=7,
                          thickness=4.37,depth=1.47,folds=2,
                          hem=lambda k,a:18.347*(1-abs(sin(a))*1.791)**1.213,
                          edge=('patina',1.813),trim=('patina',1.893),fitted=True)
            for s in SIDES:
                g.line([panel(t,.5+s*u,-.16) for t,u in
                        ((.964,.039),(.94,.208),(.897,.329),(.816,.371),(.76,.334),
                         (.796,.298),(.827,.321))],[.481,.763,.79,.447],'brass',n=5)
        for j in range(5):
            g.line([(-45,167+j*18,-19),(-26,181+j*17,-34),
                    (0,182+j*17,-39),(26,181+j*17,-34),(45,167+j*18,-19)],
                   [1.01,2.21,2.431,1.79,1.17],pewter,n=6,r=9)
    with g.part('Plastron','Chest'):
        def bow(v,t,a):
            v.y-=13.17*step(232,262,v.y)*cos(a)**8
            return v
        g.loft([(158,41,38,6),(167,61,43,7),(182,69,47,9),(195,65,49,10),
                (208,64,49,9),(216,65,47,9),(232,62,47,6),(248,58,44,5),
                (257,54,41,5)],pewter,n=30,warp=bow)
        armor=Relief(g.groups['Plastron'][-1])
        for s in SIDES:
            # A rim rolls from the front edge into the armpit.
            g.line(sx(s,[(45,169,40),(50,176,39),(54,191,38),
                         (59,204,33),(65,214,21),(66,219,-1),
                         (58,216,-23),(51,195,-27),(40,179,-28)]),
                   [1.61,2.63,2.37,2.97,3.126,2.68,1.81],gold,n=8,r=14)
            for j in range(5):
                y=188+j*11.34
                # Lacquered ribbons arch outward. The ends turn down and
                # behind the breast instead of terminating on its surface.
                spline=[(4.4,y+2.17-j*.7,50),(11,y-j*.976,49),
                        (21,y+2.64,49),(39-j*.57,y+7.61+1.6*j,38),
                        (50-j*1.14,y+3.46+1.57*j,28),(57.21-j*1.173,y+1.11+j*1.674,17)]
                pts=armor.trace(spline,14,2.193)
                pts.append(V((63-j*1.921,y+9.91+j*.936,8.48)))
                pts.append(V((55-j*1.416,y+6.46+j*1.214,-12.381)))
                with g.part(scale=(s,1,1)):
                    g.sweep(pts,[2.97,4.75,4.083,3.177,3.31],
                            gold,[2.46,3.83,4.41,3.94,1.81],r=len(pts)-1,n=7,
                            power=.61,up=D)
                    g.line([p+V((.15,1.976,3.133)) for p in pts[2:-3]],
                           [.51,.781,.583,.211],'brass',n=5)
                    g.line([p-D*3.71-Z*.864 for p in pts[1:-1]],[1.16,1.457,1.08,.749],'onyx',n=6)
                    if j<5:
                        g.line(armor.trace([(3.1,y+10,49),(7.13,y+4,49),
                               (10.13,y+2.63,49),(14.351,y+2.74,49)],6,4.13),
                               [1.664,1.883,1.19],'brass',n=6)
            for j in range(2):
                v0=[(9,186,41),(17,180,41),(24,179,41),(27,183,41),(23,184,41),(22,182,41)]
                v1=[(22,187,41),(32,187,41),(38,189,41),(42,186,41),(44,179,41)]
                g.line(sx(s,armor.trace(v0 if not j else v1,9,1.03)),
                       [.61,1.29,.94,.363],gold,n=6)
        g.loft([(170,1.43,2.43,52.46),(179,16,6.2,54.61),(186,11.31,6.37,56.04),
                (194,9.117,7.13,58.4),(201,8.264,6.98,59.24),(214,7.713,6.31,58.78),
                (223,7.4,6.141,57.811),(233,5.17,4.341,57.64),(244,.147,.317,55.936)],
               gold,10,power=.867,smooth=False)
        for s in SIDES:
            g.line(sx(s,[(0,189,64.1),(8,182.64,60.87),(13.7,179.1,58.86)]),
                   [1.37,1.785,.51],'brass',n=5,r=6)
        g.line([(0,174,58.11),(0,195,66.1),(0,219,64.436),(0,244,56.83)],
               [.33,1.48,1.219,.14],'brass',n=6,r=10)
        g.jewel((0,183,61.64),5.18,'ruby',n=4,rim='brass')


def gauntlets(g):
    bronze=Paint('brass','fb',.883,1.067,filter=brass)
    ironwork=Paint('steel','fb',.936,1.233,1.184,filter=iron)
    cloth=Paint('slate','fb',.931,.824,1.147,filter=soot)
    for i,s in enumerate(SIDES):
        k=str(i)
        names=arms(g,i,(27,171,-1),(68,189,-1),(149,193,-7),(231,194,0),(265,195,1))
        clav,upper,lower,palm=names
        wt=rolling_arm(g,i,names)
        with g.part(scale=(s,1,1)):
            with g.part('Sleeves',wt):
                def puff(v,t,a):
                    rip=1.723*sin(t*49+2.56*sin(2*a+.713))+.817*sin(t*76+3.46*a)
                    return v+V((.977*sin(a*5),rip*sin(a),rip*cos(a)))*step(.096,.291,t)*step(.817,.563,t)
                g.sweep([(42,190,0),(64,187,0),(82,189,-1),(102,190,-4),(124,189,-5),
                         (138,193,-6),(149,193,-7),(160,193,-6),(177,194,-4),
                         (193,193,-3),(211,193,-1),(229,194,0),(236,194,0)],
                        [17,26,23,17,18,19,17,18,19,14,13,11.67,10.36],
                        cloth,[24,31,26,21,21,20,19,19,20,17,16,14,13],n=14,r=23,warp=puff)
                bicep=Relief(g.groups['Sleeves'][-1])
                bicep.strap(g,(99,189,-3),lambda a:0.,6.016,'leather',wt=upper,arm=True,n=16)
                for x in (94,104):
                    bicep.strap(g,(x,189,-3),lambda a:0.,1.133,'patina',wt=upper,depth=2.84,arm=True,n=15)
                g.oval((149,193,-8),(21.64,22.67,23.34),ironwork,n=12,r=6,wt=lower)
                for x in (141,157):
                    g.ring((x,193,-7),(20.27,19.71),1.981,'patina',
                           normal=X,n=12,k=5,wt=lower if x==157 else upper,
                           warp=lambda p,t,a:p+X*(2.617*cos(t*4*pi)))
            with g.part('Faulds',clav):
                # Top shell peaks in two cusps with a raised middle scallop.
                # Roll down in overlapping lames, following the upper arm.
                for j in (2,1,0):
                    w=42 if not j else 23
                    r=29.47-5.67*j
                    def shell(t,h,l=0):
                        a=(h-.5)*(3.414-.106*j)
                        v=abs(h-.5)*2
                        length=42+(21 if j==1 else 40 if j==2 else 0)+t*w+5.23*sin(a)**2+1.93*cos(6*a)*max(0,t-.619)
                        crest=(1.-v*v)*(.81+.24*t)
                        scallop=(.61*cos(8.81*t)+.71*sin(4.5*t+1.48*j))
                        d=r+(4+3*cos(t*5-3.07)-.62*j)*cos(a)+2.471*t-3.16*l
                        return V((length,184+2*j-d*cos(a)+scallop*3.47*v-2.61*crest,
                                  (d+1.6)*sin(a)-4.31*j))
                    def shape(a,b,t,h):return shell(t,min(b,29-b)/14,b>14)
                    w1=clav if not j else bind(clav,upper,.562 if j==1 else .91)
                    g.patch(9 if not j else 5,30,shape,ironwork,wt=w1,lining=True)
                    for h in (0,1):
                        g.line([shell(t/8,h,-.086) for t in range(9)],
                               1.736 if not j else 1.266,'patina',n=6,wt=w1)
                    g.line([shell(1,h/14,-.121) for h in range(15)],1.461,'patina',n=6,wt=w1)
                    if j:
                        g.oval(shell(.669,.932,-.086),(2.173,2.079,1.38),'brass',7,4,wt=w1)
                    else:
                        for f in (1,-1):
                            v=[shell(t,.5+f*(.5-h),-.421)
                               for t,h in [(0,.039),(.184,.046),(.247,.103),(.181,.109),
                                           (.17,.073),(.347,.081),(.52,.037),(.731,.068),
                                           (.79,.118),(.879,.083),(.786,.074),(.939,.036)]]
                            g.line(v,[.56,1.11,1.233,.746,.981,.594],'brass',n=5)
            with g.part('Knells',lower):
                g.sweep([(167,193,-6),(175,193,-5),(183,193,-4),(201,194,-2),
                         (217,194,-1),(230,194,0)],
                        [19.42,20.1,18.3,15.1,12.11,12.48],ironwork,
                        [21.37,21.76,21.03,18.4,15.63,15.49],n=12,r=8,power=.824)
                for x,y,z,d in ((171,193,-5,20.17),(218,194,0,14.371),(227,194,0,13.68)):
                    g.ring((x,y,z),(d+.91,d-.576),(2.,1.77),'patina',
                           normal=X,n=12,k=5)
                g.sweep([(162,165,-5),(167,173,-4),(175,178,-3),
                         (203,181,-2),(229,182,-1),(242,178,0)],
                        [.19,9.33,15.434,12.63,8.13,.14],ironwork,
                        [.17,4.36,6.178,6.444,3.966,.21],n=8,r=11,up=-D,power=.761)
                for side in (-1,1):
                    g.line([(162,165,-5),(168,171,-5+7*side),(178,175,-3+15*side),
                            (205,181,-2+13*side),(230,181,9*side),(242,178,0)],
                           [.37,1.494,1.29,.56],'brass',n=5,r=9)
                g.line([(162,165,-5),(171,170,-4),(192,173,-2),(227,178,-1),(242,178,0)],
                       [.31,1.09,1.261,.867,.284],'patina',n=6,r=8)
        hand(g,i,76.8,43.9,23.1,cloth,'slate',nail='patina',rich=True,claws=1.16,knuckle=.183)
        with g.part('Hands',palm,scale=(s,1,1)):
            for j in range(4):
                t=14.93-j*9.79
                joint=f'Digit{i}_{j}'
                v=mirror(s,g.bones[joint][0])
                u=mirror(s,g.bones[joint+'End'][0])
                g.sweep([(233,189,t*.691),(241,184,t*.731),(253,182,t*.867),
                         (261,183,t),v-D*5.673],
                        [3.99,5.183,6.33,5.16,2.3],ironwork,
                        [1.71,2.711,3.1,4.116,2.61],n=6,r=6,up=-D,power=.736)
                g.sweep([v-X*2-D*4.77,v+X*3.1-D*7.31,u-D*4.3,u+X*3-D*4.51],
                        [4,5.46,4.31,1.19],ironwork,[1.84,2.641,2.28,.416],n=6,r=5,up=-D,wt=joint)
                g.oval(v-D*8.21+X*1.67,(4.97,1.729,4.167),bronze,6,4,wt=joint)
                g.oval(u-D*1.934,(5.77,6.11,4.87),'patina',n=8,r=5,wt=joint)
                tip=mirror(s,g.bones[joint+'End'][2])
                g.sweep([u-D*3.63,u.lerp(tip,.51)-D*3.400,tip-D*2.636,
                         tip+V((7.36,3.33,1.41))],
                        [4.961,4.91,4.371,2.233,.167],'patina',[4.87,4.371,3.599,1.69,.184],
                        n=6,r=5,up=-D,power=.817,wt=joint+'End')


def damask(p,n,u,v,c):
    x,y,z=p.transpose(2,0,1)
    g=1.-.336*np.clip((y-331)/163,0,1)
    v=np.clip(.411+c[:,:,0]*1.111,.33,1.141)*g
    return v[...,None]*np.array([.428,.094,.142])


def stole(g):
    cloth=Paint('wine','all',.894,1.371,1.091,filter=damask)
    with g.part('Stole','Chest'):
        def swath(t,k,l=0):
            a=t*tau
            f,b=max(0,cos(a)),max(0,-cos(a))
            u=abs(sin(a))
            r=4.633*sin(k*15.37+.636*sin(a*3+1.182)+a)-l*6.138
            y=123.47+17*u+26*f**3+9*b*b+k*(12.61+46*b**3+13*f**4)+4*sin(a*3+k*.917)
            y+=3.77*sin(a*5)*k*f**3+4.926*step(.89,1,k)*sin(13*a)
            return V(((48+34.18*k+r)*sin(a),y,(41.832+17.83*k+r)*cos(a)+2.862*f))
        g.patch(44,30,lambda j,k,t,u:swath(t,min(k,29-k)/14,k>=15),cloth,loop=True)
        for j in range(2):
            pts=[swath(.5+t/40,.227+.416*j+.049*sin(t*tau/10),-.561) for t in range(41)]
            g.line(pts,[1.71,2.66,3.51,2.733,1.71],cloth,n=7)
        g.sweep([(-82,150,9),(-63,150,33),(-40,159,47),(-12,169,61),
                 (2,171,62),(27,164,57),(61,149,28),(76,151,5)],
                [2.4,6.37,8.231,5.97,4.38,4.26,4.37,1.126],
                cloth,[2.7,5.427,4.74,5.512,4.27,5.11,4.47,1.27],n=8,r=17)
        g.jewel((25,166,63.76),12.081,'slate',(.489,.234,.841),n=4,rim='brass')
        g.jewel((27.87,167,69.17),6.69,'ruby',(.489,.234,.841),n=4,rim='patina')


def boots(g):
    cloth=Paint('slate','all',.944,.791,1.139,filter=soot)
    pewter=Paint('steel','all',.917,1.176,1.076,filter=iron)
    strap=Paint('leather','all',.883,.829,.978,filter=hide)
    for i,s in enumerate(SIDES):
        k=str(i)
        a,b,c=legs(g,i,(28,338,0),(46,488,12),(55,614,-1),(68,658,60))
        with g.part(scale=(s,1,1)):
            wt=gradient(1,(319,'Pelvis'),(362,a),(470,a),(516,b),(593,b),(633,c))
            with g.part('Hose',wt):
                def slack(v,t,u):
                    folds=sin(.249*v.y+2.617*cos(u*3.1))+.381*cos(.363*v.y-1.6*u)
                    return v+V((sin(u),1.136,cos(u)))*folds*step(381,457,v.y)*step(517,491,v.y)*2.33
                g.loft([(331,23,28,-1,28),(356,31,37,2,30),(381,29,39,4,34),
                        (409,26,34,6,38),(438,25,30,7,42),(449,24,28,8,43),
                        (458,25,27,9,44),(466,24,26,10,45),(473,24,25,12,46),
                        (484,21,23,12,46),(495,21,22,10,47),(508,22,22,6,48),
                        (531,21,23,-3,49),(567,17,19,-7,51),
                        (601,13,16,-3,54),(631,15,17,2,56)],cloth,n=13,warp=slack)
                cloth_fit=Relief(g.groups['Hose'][-1])
                for j in range(2):
                    cloth_fit.strap(g,(38+2*j,407+17*j,6),lambda a:9.18*sin(a),5.87,
                                    strap,wt=a,n=16,depth=1.94)
                g.ring((47,492,11),(22,24),(2.18,7.416),strap,n=14,k=6,power=.651)
            with g.part('Greaves',b):
                g.loft([(496,19,21,10,47),(509,21,24,6,48),(525,23,27,-1,48),
                        (540,22,26,-4,49),(558,19,22,-6,51),
                        (580,16,19,-5,52),(596,15,18,-2,53),
                        (615,17.41,19.41,1,54),(627,18.43,22.16,4,55)],
                       pewter,n=14,power=.851,warp=lambda v,t,x:v-D*(12*step(594,627,v.y)*cos(x)**4))
                shell=Relief(g.groups['Greaves'][-1])
                g.line([(47,505,28),(48,521,26),(48,536,23),(51,557,17),(52,582,15),
                        (54,596,16),(55,612,24)],
                       [2.41,1.58,1.27,1.49,2.1],pewter,n=6,r=10)
                g.ring((55,624,4),(18.231,22.017),1.891,'patina',n=14,k=5,
                       warp=lambda v,t,u:v-D*(11.91*cos(t*tau)**4))
                for j in range(4):
                    y=536+j*16.917
                    turn=(-1)**j
                    shell.strap(g,(49+j,y,-4),lambda a:turn*7.61*sin(a),5.49,strap,
                                 depth=2.132-.089*j,n=15)
                # A floating poleyn follows half the bend at the knee.
                p=g.joint('Knee'+k,(46,488,12),a,tail=(47,506,46))
                for j in (2,1,0):
                    with g.part(pos=(46+.72*j,464+13.87*j,14-6.187*j),scale=(1.12-.07*j,1.,1.114-.0371*j)):
                        def profile(v,t,a):
                            return v+D*(13.67*(abs(sin(a))-.367)*(1.-1.974*t))
                        g.loft([(0,23,25),(8,25,28),(18,24,31),(27,23,29),
                                (35,22,27),(40,21,25)],pewter,n=12,power=.744,warp=profile,wt=p)
                        for y,w,d,z in [(0,23,25,1),(39,21,25,-1)] if not j else [(40,21,25,-1)]:
                            g.ring((0,y,0),(w,d),1.647,'patina',n=12,k=5,wt=p,
                                   warp=lambda v,t,u:v+D*(z*13.47*(abs(sin(t*tau))-.367)))
                g.line([(46,461,43),(46,474,46),(46,488,48.414),(46,505,43)],
                       [.66,1.61,2.8,1.91],'patina',n=5,r=6,wt=p)
            with g.part('Sabatons',c,pos=(55,614,-1),rot=ry(.296)):
                g.loft([(0,14,15),(9,17,20,2),(17,17.191,23,2),
                        (27,18,33,10),(33,18.49,44,20),(39,18.31,46,22),
                        (45,18.67,46.84,22),(49,19,45,22)],
                       pewter,n=16,power=.776)
                g.loft([(43,18.772,46.96,22),(46,19.78,47.41,22),
                        (50.91,19.34,46.78,22)],'slate',16,power=.709,
                       warp=lambda v,t,a:v-D*(2.14*step(.561,.973,cos(a))*step(.429,1.,t)))
                for j in range(3):
                    y=17+j*6.86
                    z=14.36+j*12.971
                    g.sweep([(-16,y+18,z),(-14.721,y+6,z+3.16),
                             (0,y+.34,z+6.78),(14.721,y+6,z+3.16),(16,y+18,z)],
                            [1.476,3.664,3.091,1.72],pewter,
                            [5.66,8.074,8.319,5.417],n=7,r=8,power=.643)
                    for d in SIDES:g.oval((d*16.91,y+11.7,z+1.47),
                                            (1.72,1.76,1.63),'patina',6,3)


def harness(g):
    # The long strap is caught under the top belt, then escapes through
    # a keeper on the left hip. Let the loose point follow that leg.
    steel=Paint('steel','all',.886,1.023,1.193,filter=iron)
    steel_edge=Paint('brass','all',.943,1.211,1.173,filter=brass)
    saddle=Paint('leather','all',.881,1.14,1.072,filter=hide)
    with g.part('Harness','Pelvis'):
        g.loft([(281,48,41,2),(287,53,43,3),(296,54.1,43.6,3),
                (311,56,45,2),(322,58,46,2),(338,62,47,1),(342,60,46,2)],saddle,n=20)
        for j,(y,w,d,z,rise,a0) in enumerate(((301,55,47,3,7,0),
                                        (326,63.14,52,2,21,.529),(329,66.61,56.8,1,-17,-.24))):
            def pos(a,h,f=0):
                row=y+cos(a)*2+rise*sin(a)+h
                taper=step(342,301,row)*abs(sin(a))**2
                return V(((w+f-(1.14,9.43,10.22)[j]*taper)*sin(a),row,
                          (d+f-2.27*taper)*cos(a)+z))
            def profile(u,v):
                return pos(tau*u,6.167*signed(cos(tau*v),.461),3.123*signed(sin(tau*v),.521))
            g.patch(30,8,lambda row,col,t,u:profile(t,u),saddle,loop=True)
            for h in (-5.467,5.467):
                g.line([pos(a*tau/24,h,1.656) for a in range(25)],.851,'slate',n=4)
            for h in range(-4,5):
                if abs(a0-.21*h)<.31:continue
                g.oval(pos(.21*h,0,2.4),(1.314,1.354,.981),'void',6,3,rot=ry(.21*h))
            with g.part(pos=pos(a0,0,4.041),rot=ry(a0)@rz(atan2(rise,w))):
                width=12.34 if not j else 9.693
                height=8.62 if not j else 7.447
                points=[(1.11,0,0),(.86,-.236,0),(.76,-1.13,0),(.48,-.949,0),
                        (0,-1.094,0),(-.68,-1.05,0),(-.96,-.27,0),(-1.14,0,0),
                        (-.97,.238,0),(-.727,1.13,0),(-.18,.976,0),(.52,1.014,0),
                        (.843,.817,0),(1.11,0,0)]
                g.line([(x*width,y*height,z) for x,y,z in points],1.872,'brass' if j!=1 else 'patina',n=6)
                g.line([(-width,0,.331),(-.3*width,0,1.96),(0,.3,1.17)],
                       [1.579,1.31,.84],'patina',n=6)
        g.sweep([(33,298,39),(33,320,43),(34,353,49),(35,373,53),(36,388,57)],
                [5.47,6.364,6.71,6.31,5.47],saddle,[1.34,2,2.47,1.84],n=8,r=9,power=.476,
                wt=gradient(1,(328,'Pelvis'),(368,'Thigh1')))
        with g.part(weight='Thigh1'):
            g.jewel((36,384,56),8.646,'slate',(.338,-.06,.94),n=4,rim='patina')
            g.line([(31,380,58.4),(36,389,60.76),(41,380,56.9)],
                   [1.4,1.83,.711],'brass',n=6,r=4)
        for i,s in enumerate(SIDES):
            side='Thigh'+str(i)
            def flank(t,p):
                return bind('Pelvis',side,step(329,369,p.y))
            with g.part('Tassets',flank):
                for j in (1,0):
                    y=317+23*j
                    sheet=drape(g,[(y,63+7*j,53,1),(y+18,66+7*j,57,1),
                                (y+31,71+6*j,57,1),(y+47,76+6*j,61,1)],
                                s*.864,s*2.664,steel,wt=flank,n=12,r=6,folds=2,depth=1.94,
                                thickness=4.31,hem=lambda k,a:19.2*(1-abs(k-.5)*2),
                                trim=('patina',1.731),edge=('patina',1.17),fitted=True)
                    g.line([sheet(t,k,-.39) for t,k in
                          [(1,.133),(.919,.166),(.87,.211),(.788,.213),(.734,.155),(.812,.151),
                           (.896,.243),(.911,.349),(.84,.411),(.743,.367),(.831,.324)]],
                          [.417,1.097,.741,.627,.327],steel_edge,n=5)
                ribbon(g,sx(s,[(23,325,42),(26,357,47),(29,385,46),(35,424,42)]),
                       [12.73,14,12.58,10],4.63,saddle,folds=1,n=10,r=8,rag=7.6,flute=.151)
                g.line(sx(s,[(14,342,48),(16,377,49),(20,407,46),(28,429,44),(43,411,39)]),
                       [.533,.998,1.543,.411],'patina',n=5,r=8,
                       wt=gradient(1,(332,'Pelvis'),(360,side)))


def frayed(g,count,high,wide,sample,paint,depth,seed):
    # The panels meet at identical stations. Pull pairs of edges apart
    # at selected knots and the background survives through both linings.
    def cut(t,j):
        if j==0 or j==count:return 0.
        q=(sin(81.313*j+seed)*.5+.5)
        u=pulse(t,.263+.31*q,.411+.39*q,.563+.33*q)
        v=pulse(t,.762-.08*q,.853-.06*q,.909-.06*q)
        end=step(.867+.093*q,1.,t)
        return (.202*u**1.87 if j%2==seed%2 else .142*v)+(q*.197+.057)*end
    for j in range(count):
        def cell(r,c,t,u):
            k=min(c,2*wide+1-c)/wide
            gap=(1-k)*cut(t,j)-k*cut(t,j+1)
            knot=j+k
            # A broad fork and a few irregular notches at the tips.
            pull=8.6*sin(knot*3.11+seed)+9.73*sin(knot*7.61+seed)+4.173*cos(knot*17.53)
            notch=step(.844,1.,t)*(pull+21.48*exp(-((k-.47)*7.33)**2))
            return sample((knot+gap)/count,t,notch,float(c>wide)*depth)
        g.patch(high+1,2*wide+2,cell,paint,lining=True)


def shroud(g):
    cloth=Paint('slate','all',.931,1.053,1.117,filter=soot)
    mantle=Paint('wine','all',.881,1.194,1.124,filter=damask)
    for i,s in enumerate(SIDES):
        k=str(i)
        a=g.joint('Skirt'+k,(40*s,344,-3),'Pelvis',tail=(58*s,451,-16))
        b=g.joint('Hem'+k,(58*s,451,-16),a,tail=(94*s,589,-44))
        c=g.joint('Coat'+k,(28*s,333,-43),'Pelvis',tail=(43*s,451,-74))
        d=g.joint('Train'+k,(43*s,451,-74),c,tail=(30*s,575,-98))
        def lining(t,p):
            side=step(-82.,-17,p.z)
            if t<.247:
                w=step(.0,.247,t)
                return {u:v for u,v in [('Pelvis',1.-w),(a,side*w),(c,(1.-side)*w)] if v>.0000001}
            w=step(.387,.628,t)
            return {u:v for u,v in [(a,side*(1-w)),(c,(1-side)*(1-w)),(b,side*w),(d,(1-side)*w)] if v>.0000001}
        def shape(u,t,rag,l):
            a=blend(.522+.063*t,pi-.147*step(.61,1,t),u)
            y=323+242*t+step(.481,1.,t)*(21.736*sin(u*tau)-10.831*cos(u*5.7))+rag
            r=68+55*t*t+4.74*sin(t*pi)
            z=51+32*t
            f=(3.91+6*t)*(.726*sin(u*22.32+1.6*t)+.284*cos(u*36.46-1.6*t))
            drift=-7*t-17*t*t+sin(t*pi)*4.2
            return V((s*(r+f-l)*sin(a),y,(z+f-l)*cos(a)+drift))
        with g.part('Rags',lining):
            frayed(g,7,16,6,shape,cloth,2.117,5+i)
        g.joint('Sail'+k,(49*s,172,-44),'Chest',tail=(56*s,267,-71))
        g.joint('Drift'+k,(56*s,267,-71),'Sail'+k,tail=(81*s,372,-97))
        g.joint('Silk'+k,(81*s,372,-97),'Drift'+k,tail=(94*s,446,-118))
        g.socket('Thread'+k,(95*s,391+57*i,-122),'Silk'+k)
    def cape_lines(t,p):
        left=step(-29,48,p.x)
        a,b,v=('Sail','Drift',step(207,309,p.y)) if p.y<=312 else ('Drift','Silk',step(325,411,p.y))
        if p.y<201:
            a,b,v=('Chest','Sail',step(154,199,p.y))
        if a=='Chest':
            return {u:w for u,w in [(a,1-v),(b+'0',v*(1-left)),(b+'1',v*left)] if w>.0000001}
        return {u:w for u,w in [(a+'0',(1-v)*(1-left)),(b+'0',v*(1-left)),
                              (a+'1',(1-v)*left),(b+'1',v*left)] if w>.0000001}
    def cape(u,t,rag,l):
        gable=abs(2*u-1.)
        tail=lerpkeys([348,390,409,249,277,339,371,412,448,469,401],u)
        y=155+21.94*(1-gable)+t*(tail-175)+rag
        q=clamp((y-157)/312)
        r=76.81+18.74*q+24*q*q+5.23*sin(u*11.37+1.197*q)
        x=r*(2*u-1)+13.92*q*q
        z=-52.47-57*q-32*q*q+17.89*gable*gable+5.11*sin(u*13.487+q*7)
        z+=7.441*sin(u*26.764+.674*sin(q*7.113))+4.31*cos(3*u+q*17+2.318*sin(u*4.116))+l
        return V((x,y,z))
    with g.part('Winding',cape_lines):
        frayed(g,10,19,7,cape,mantle,2.419,4)
        for j in range(3):
            p=[(-67,156,-37),(-43,166+6.1*j,-54),(0,178+12.6*j,-59-5.26*j),
               (57,161+11*j,-57),(76,154+5.41*j,-31)]
            g.sweep(p,[2.68,6.17,7.233,4.87,1.33],mantle,[3.49,8.06,5.344,3.737],r=14,n=7)


def crescent(g):
    # The ceremonial prop carries the same broken sun and open tooth
    # pattern as the buckle. Old bone on the outside, carmine in the cut.
    def chisel(p,n,u,v,c):
        crosshatch=.063*np.cos(v*197+np.sin(17*u))+.027*np.cos(u*327-13*v)
        notch=np.exp(-((np.cos(tau*v*9)-np.sin(tau*u*6)-.114)/.108)**2)
        return (.92+crosshatch-.197*notch)[...,None]*c
    carved=Paint('patina','none',density=1.173,filter=chisel)
    light=Paint('bone','none',density=1.211,filter=chisel,detail=.717)
    slate=Paint('steel','none',density=.911,filter=chisel)
    with g.part('Eclipse','Palm1',pos=(257,211,-1),rot=ry(.163)):
        g.socket('Grip',(0,0,0),'Palm1')
        g.socket('Jewel',(0,0,234),'Palm1')
        g.socket('Butt',(0,0,-169),'Palm1')
        g.sweep([(0,0,-166),(0,0,-143),(0,0,-83),(0,0,-36),(0,0,-8),
                 (0,0,34),(0,0,63),(0,0,153),(0,0,209),(0,0,271)],
                [8.76,9.16,7.77,7.512,7.43,7.45,7.71,8.187,9.771,11.31],
                'leather',n=12,r=16)
        for z,r,h in ((-157,12,8),(-147,10,3),(-82,9,2),(-69,8.511,5),(-47,8.44,4),
                      (38,8.43,3),(58,9.43,5),(132,9.94,3),(158,10.43,6),(192,14.68,6)):
            g.ring((0,0,z),r,(1.93,h),'brass' if h<4 else carved,normal=Z,n=10,k=6,power=.651)
        for j in range(2):
            def ribbon_path(f):
                t=f*2.7*tau+j*pi
                return V((8.31*cos(t),8.31*sin(t),-47.46+93.87*f))
            g.line([ribbon_path(i/32) for i in range(33)],[1.113,1.43,1.11],
                   'patina',n=5)
        for j in range(4):
            with g.part(rot=rz(j*pi/2)):
                g.sweep([(0,4.217,71),(0,8.773,128),(0,10.17,161),
                         (0,11.31,192),(0,19.743,227)], [1.71,3.719,7.43,11.19,.137],
                        carved,[.84,1.976,3.751,5.123,1.74],n=7,r=9,up=D)
                g.line([(0,11.21,151),(0,13.717,173),(0,16.31,192),
                        (0,20.44,216)],[.167,1.369,2.1,.441],'brass',n=5,r=6)
        g.sweep([(0,0,-140),(0,0,-158),(0,0,-168),(0,0,-196)],
                [6.36,11.17,16.33,9.12,.176],slate,n=8,r=6,smooth=False)
        for d in SIDES:
            g.jewel((0,d*11.41,-166),8.716,'ruby',D*d,n=4,rim='brass')
        # A crescent with a real rolled bevel around the concave side.
        line=[V(v) for v in [(-62,0,218),(-43,0,236),(-12,0,249),(26,0,256),
                             (68,0,259),(117,0,252),(166,0,228),(206,0,196),
                             (236,0,159),(254,0,124),(264,0,85),(269,0,39)]]
        widths=[.14,9.61,18.49,25.19,31.12,28.46,24.61,19.37,16.43,13.71,8.77,.16]
        def linepoint(t,w=0,z=0):
            p=path(line,t)
            axis=(path(line,min(1.,t+.001))-path(line,max(0.,t-.001))).normalized()
            up=axis.cross(D)
            return p+up*w*lerpkeys(widths,t)+D*z*lerpkeys([.081,6.17,7.98,7.91,7,5.844,4.4,.076],t)
        g.socket('Tip',line[-1],'Palm1')
        g.socket('Arc',linepoint(.642,.916,0),'Palm1')
        for d in SIDES:
            with g.part('Crescent'):
                section=[(-1.,.04),(-.94,.571),(-.484,.729),(.051,.976),(.443,.819),(.649,.453),
                         (.676,.026),(.38,-.133),(-.642,-.146)]
                g.patch(39,len(section),lambda j,k,t,u:linepoint(t,section[k][0],section[k][1]*d),
                        slate,smooth=False)
                g.line([linepoint(t/29,-.963,.277*d) for t in range(30)],
                       [.17,2.711,3.377,3.16,2.71,1.61,.14],carved,n=6)
                g.line([linepoint(t/33,.273,.932*d) for t in range(34)],
                       [.14,1.537,1.311,1.631,1.393,.121],'brass',n=5)
                for j in range(8):
                    t=.306+.0667*j
                    g.line([linepoint(t+h,w,d*.919) for h,w in
                            [(-.022,-.27),(-.005,.014),(.017,-.37),(.009,-.634),(-.003,-.277)]],
                           [.413,1.219,1.013,.216],'ruby' if j%2 else 'patina',n=5)
                g.line([linepoint(.124+.846*t/26,-.719,d*.654) for t in range(27)],
                       [.19,1.496,1.973,1.687,.197],'rose',n=5)
            with g.part('Eclipse'):
                g.jewel((0,10.774*d,233.83),32.861,'slate',d*D,n=12,rim='patina')
                g.jewel((0,24.679*d,233.83),22.376,'ruby',d*D,n=8,rim='brass')
                g.oval((0,35.077*d,234),(7.7,5.941,11.476),'rose',n=8,r=5)
                for j in range(7):
                    a=(-1.731+j*.534)
                    u=V((sin(a),0,cos(a)))
                    v=V((0,12.875*d,234))
                    pts=[v+u*24,v+u*36.46+V((2.3,d,0)),v+u*(52 if j==3 else 41.418)]
                    g.leaf(pts,6.761,carved,n=6,r=4,up=D)
        with g.part('Crescent'):
            edge=[(.226,0),(.431,.841),(.712,.636),(1.034,.041),(.72,-.637),(.442,-.841)]
            g.patch(45,len(edge),lambda j,k,t,u:linepoint(t,*edge[k]),light,smooth=False)
            g.line([linepoint(t/38,1.023) for t in range(39)],
                   [.073,1.074,1.331,1.643,.173],'ivory',n=5)
            for x,z,w in ((-9,248,14),(-27,246,11),(-44,241,9)):
                g.sweep([(x+12,0,z),(x,0,z+16),(x-22,0,z+28),(x-42,0,z+30)],
                        [7.6,w,7.4,3.11,.14],light,[3.64,5.63,2.37,.19],
                        r=8,n=7,up=D,power=.811)
        g.sweep([(0,0,179),(0,0,205),(0,0,219),(0,0,237),(0,0,249),(0,0,268)],
                [11.81,14.611,21.16,26.674,24.77,7.467],slate,n=11,r=9)


def hand_pose(p,target,bank,tilt,stress):
    # Keep one continuous forearm frame as the crescent leaves vertical.
    # Solve the plane with an explicit pole and give the elbow sleeve a
    # stable direction of its own to keep the twist below the joint.
    a,b,c='Arm1','Elbow1','Palm1'
    parent=p.world('Clav1')[0]
    length=(p.bind(a)-p.bind(b)).length+(p.bind(b)-p.bind(c)).length
    start=p.world(a)[1]
    wrist=start+parent@target*length
    pole=parent@V((.716,-.956,-.663))
    p.two(a,b,c,wrist,pole)
    m=p.world(b)[1]
    h=p.world(c)[1]
    def fore(u,v):
        x=u.normalized()
        y=v.cross(x).normalized()
        return axes(x,y,x.cross(y))
    def rest(bone,end):return fore(p.bind(end)-p.bind(bone),Z)
    axis=(h-m).normalized()
    side=axis.cross((m-start).normalized()).normalized()
    normal=side.cross(axis).normalized()
    upper=fore(m-start,-normal)@rest(a,b).transposed()
    neutral=fore(axis,parent@D)
    lower=Quaternion(axis,radians(bank)).to_matrix()@neutral
    p.place(a,rotation=upper.to_quaternion())
    p.place(b,rotation=(lower@rest(b,c).transposed()).to_quaternion())
    p.place(c,rotation=(lower@ry(radians(tilt))@rz(radians(-3.1+4*stress))).to_quaternion())
    helper=fore(axis,-normal)
    p.place('Pronator1',rotation=(helper@rest(b,c).transposed()).to_quaternion())
    # Each plated finger needs a different closure to avoid sinking its
    # last joint into the enamel. Let the fingertips tighten on the turn.
    for j,(a,b) in enumerate(((46.1,81.7),(48.3,84.6),(49.2,82.6),(48.84,71.34))):
        finger=f'Digit1_{j}'
        p.set(finger,y=(j-1.42)*.24,z=-a-.47*stress)
        p.set(finger+'End',z=-b-1.15*stress)
    p.set('Thumb1',26.7,-83.3,-113.3)


def perform(p,t,clip):
    idle=clip=='Idle'
    rise=clip=='Arrive'
    spin=clip=='Sweep'
    dive=clip=='Dive'
    a=tau*t
    sway=sin(a)*idle
    breathe=cos(a-.41)
    hover=idle*sin(2*a-.41)
    gather=rise*step(.539,.063,t)
    unveil=rise*pulse(t,.112,.467,.867)
    fall=float(clip=='Fall')*step(.013,.951,t)
    wind=spin*pulse(t,.032,.272,.449)
    reach=spin*step(.234,.463,t)*step(.838,.632,t)
    turn=spin*step(.388,.872,t)
    strike=spin*pulse(t,.321,.511,.684)
    backwash=spin*pulse(t,.491,.691,.959)
    settle=spin*pulse(t,.709,.837,.986)
    coil=dive*pulse(t,.013,.326,.555)
    launch=dive*pulse(t,.322,.52,.766)
    rush=dive*step(.362,.56,t)*step(.877,.697,t)
    brake=dive*pulse(t,.679,.803,.966)
    hum=sway+.356*hover
    pitch=10.154+2.573*hover+5.413*wind-5.77*reach+11.22*settle+6.1*coil+18.74*rush
    load=wind+coil
    elevate=.219+.044*hover+.039*breathe-.076*load+.097*launch+.083*unveil+.063*reach
    elevate+=.186*gather-.087*brake-.121*fall-.051*settle
    turn_y=-9.66+7.13*sway+19.7*wind-360*turn-11.4*launch+14.267*brake
    p.set('Pelvis',pitch+8.77*fall,turn_y,-4.674+3.4*hum+8.11*wind+7.663*rush+6.34*fall,
          p=(.033*sway+.024*hover,elevate,-.071*load+.173*rush+.043*strike))
    p.set('Spine',-3.45+5.61*wind-5.33*reach+6.21*strike+11.643*coil+12*launch+13.67*fall,
          6.28-5.71*sway+12.1*wind-14*strike-7.3*coil+13.934*rush,
          -1.51+2.331*hover+5.12*reach-5.41*backwash)
    p.set('Chest',4.314-2.861*breathe+3.64*unveil+4*wind+6.3*reach-7.451*settle+9.214*rush,
          9.41-6.47*hover+21.64*wind-9.16*strike-19.07*backwash-18*coil+24.47*rush,
          3.682+2.6*sway-5.7*wind+7.76*settle+6*brake-14*fall)
    p.set('Neck',-4.91-1.6*hover+9.4*gather-6.2*launch-7.42*coil-11.27*rush+6.39*brake,
          -4.223-6.6*hum-17.12*wind-12.14*reach+10.11*settle-14.31*rush,
          4.27-3.16*hover-6.62*settle)
    p.set('Head',3.16+4.613*sway+2.19*breathe-6.2*reach-5.6*coil-16.49*rush
          -10*unveil+9.29*gather+12*fall,-3.62-7.66*hum-21.87*wind-12.91*reach+17.1*backwash
          +15.11*coil-8.6*rush,3.54*breathe-8*wind-9.611*rush+18.7*fall)
    p.set('Mandible',1.646+1.23*breathe+1.26*sway+7.33*unveil+4.31*load
          +14.73*strike+5.71*backwash+16.1*launch+6.45*brake+6.7*fall)
    for i,s in enumerate(SIDES):
        k=str(i)
        p.set('Ear'+k,3.4*hover+4.31*strike+5*launch,4.37*hum+4.14*backwash,2.4*s*breathe)
        p.set('Clav'+k,1.678*hum+2.4*unveil,-s*(4.64*brake+3.447*unveil+i*(7.58*strike+9*load)),
              s*(-2.043+1.794*hover+7.716*reach+5.16*launch+3.71*unveil))
        if i:
            w=V((.607+.067*hover,-.475+.083*hum,.207+.081*breathe))
            w=w.lerp(V((.348,-.203,.629)),gather)
            w=w.lerp(V((.713,-.281,.387)),unveil)
            w=w.lerp(V((.663,.041,.506)),wind)
            w=w.lerp(V((.646,-.536,.366)),reach)
            w=w.lerp(V((.689,-.493,.35)),settle)
            w=w.lerp(V((.721,-.066,.33)),coil)
            w=w.lerp(V((.486,-.347,.614)),launch)
            w=w.lerp(V((.258,-.442,.721)),rush)
            w=w.lerp(V((.571,-.451,.451)),brake)
            w=w.lerp(V((.632,-.738,.116)),fall)
            bank=13.96+4.14*sway+6.116*breathe+7.71*unveil-26.37*wind
            bank+=38.31*reach+6.146*strike-4.81*settle-18.41*coil+9.618*launch+2.18*rush+11*fall
            hand_pose(p,w,bank,-2.7+4.994*breathe+5.14*reach+3.7*coil-3.117*launch-3.71*fall,reach+launch)
        else:
            w=V((.243+.141*hum,-.197+.117*sway,.746+.057*breathe))
            w=w.lerp(V((.093,-.206,.676)),gather)
            w=w.lerp(V((.756,.263,.477)),unveil)
            w=w.lerp(V((-.11,-.193,.654)),wind)
            w=w.lerp(V((.711,.029,-.363)),reach)
            w=w.lerp(V((.491,-.383,.516)),settle)
            w=w.lerp(V((.191,.112,.866)),coil)
            w=w.lerp(V((.787,-.377,.215)),launch)
            w=w.lerp(V((.721,-.41,.016)),rush)
            w=w.lerp(V((.852,.124,.264)),brake)
            w=w.lerp(V((.594,-.697,.297)),fall)
            if spin:
                w+=V((.129,.017,.147))*(pulse(t,.267,.369,.466)+pulse(t,.623,.724,.857))
            p.arm(i,w,(.871,-.947,-.413),-41.14+12.64*hum-37.6*reach+8.03*coil+33.7*launch,
                  (11.4+4.71*hum,-7.2+6.3*sway+4.2*brake,-16.3+8.2*breathe+31.7*launch+21.764*unveil))
            p.grip(i,.211+.071*breathe+.194*wind-.136*reach+.269*coil-.237*launch+.26*fall,
                   5.37+3.37*unveil+2.5*launch+2.28*reach)
        # Far knee folds on the draw. Both trail in the flight, with one
        # foot reaching below the cloak only after the torso checks.
        thigh=-9.413+s*10.437+6.46*sway-9.171*wind+9.77*reach-12.3*settle
        thigh+=5.84*gather-7.87*unveil-14.46*coil+2.716*launch+1.3*rush-13.764*brake-4.13*fall
        shin=19.46+4.41*s+3.23*breathe+6.77*wind+5.8*reach+8.747*coil+5.721*launch+7*brake+10.61*fall
        p.set('Thigh'+k,thigh,s*3.1+6.76*reach,s*(1.231+2.416*breathe+6.314*reach+3.17*brake))
        p.set('Shin'+k,shin)
        p.set('Knee'+k,shin*.511)
        p.set('Foot'+k,11.27-2.8*s+2.6*sway+2.613*unveil+4.6*reach+7.61*launch-4.73*brake+3.16*fall)
        ripple=idle*sin(2*a-1.41+s*.914)
        far=idle*sin(2*a-1.82+s*.84)
        p.set('Skirt'+k,3.81+3.311*hover+5.467*reach+9.746*rush,2.81*hum+10*strike,
              s*(2.61+2.661*ripple+11.113*reach+4.31*unveil))
        p.set('Hem'+k,6.51+5.73*ripple+4.47*settle-4.31*rush,2.68*far+12*backwash,
              s*(3.74+4.229*hum+14.316*backwash+6.64*unveil+4.19*brake))
        p.set('Coat'+k,9.3+4.936*hover+7.4*load+11.37*reach+7.03*launch+7.61*fall,
              4.23*ripple+9.77*strike,s*(.63+5.3*reach))
        p.set('Train'+k,7.72+6.911*ripple+5.62*brake+7.13*backwash,
              5.161*sway+16.31*backwash,s*(1.24+2.31*hover+9.27*backwash))
        p.set('Sail'+k,7.441+3.67*hover+7.81*wind+18.61*reach+9.71*launch-1.4*settle,
              2.4*hum+13.17*strike-4.8*wind,s*(2.331+1.797*ripple+4.31*unveil))
        p.set('Drift'+k,6.164+4.167*ripple+14.83*strike+7.71*unveil-2.71*rush+7*brake,
              6.74*far+13.46*backwash,s*(.11+3.71*hum+7.81*reach))
        p.set('Silk'+k,-4.14+8.91*far+9.3*backwash-6.743*brake,
              4.9*sway-7.61*settle+9.71*backwash,s*(3.17*ripple-5.6*unveil+7.23*backwash))


def make():
    g=base()
    skull(g)
    hood(g)
    cuirass(g)
    gauntlets(g)
    stole(g)
    boots(g)
    harness(g)
    shroud(g)
    crescent(g)
    for name,length in (('Idle',3.316),('Arrive',.78),('Sweep',1.58),('Dive',1.51),('Fall',.61)):
        g.clips[name]=length,lambda p,t,name=name:perform(p,t,name)
    return g
