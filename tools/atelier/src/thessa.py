"""Thessa, the Undertow. A crown of branching coral rises over a cloak of
breaking waves. Every pearl and fin ray is a volume in the posed sculpture.
"""
from forms import *
from anatomy import *
from animation import pulse,value


def salt(p,n,u,v,c):
    # Avoid the headdress and cloth at the hairline, armpit and hip.
    t=np.clip((c[:,:,2]-.22)*3.49,.21,1)
    return c*t[...,None]+np.array([.419,.631,.748])*(1-t[...,None])


def ink(p,n,u,v,c):
    # Lacquered blue-black lengths pick up a fine petrol-blue edge.
    light=np.clip(c[:,:,2],.062,.277)
    ridges=np.cos(43.98*u+1.15*np.sin(21*v)+.613*np.cos(12.57*u-12*v))
    ridge=(.958+.173*ridges+.13*np.maximum(0,ridges)**5)
    return (light*ridge)[...,None]*np.array([.304,.514,.89])+np.array([.009,.013,.028])


def pearl(g,p,r=2.6,wt=None,shape=1):
    g.oval(p,(r,r*shape,r),'pearl',n=8,r=5,wt=wt)


def fin(g,root,rays,paint,edge,*,wt=None,ear=False):
    """Webbed pinnae and pectoral fins. Each membrane scallops inward
    between spars and bows clear of the inner surface."""
    k=len(rays)-1
    ribs=[[V(e) for e in row] for row in rays]
    def web(t,u,side):
        q=min(int(u*k),k-1)
        w=u*k-q
        arch=sin(pi*w)
        f=t*(1-arch*.175*t**2)
        spine=path(ribs[q],f).lerp(path(ribs[q+1],f),w)
        p=spine.lerp(V(root),.92*step(.07,-.126,t))
        p.z+=(-1.86*arch*sin(t*pi/1.53)+(side-.5)*blend(2.07,.561,t))*(.61 if ear else 1)
        return p
    n=(5 if ear else 7)*k
    def shape(j,i,t,u):
        return web(t,(i if i<=n else 2*n+1-i)/n,i<=n)
    g.patch(7 if ear else 11,n*2+2,shape,paint,wt=wt,lining=True)
    for row in ribs:
        g.sweep(row,[1.03,1.39,.88,.721,.086] if ear else [2.28,1.897,1.27,1.053,.091],
                edge,n=6,r=8,wt=wt)
    g.line([web(1,j/n,1) for j in range(n+1)],.298 if ear else .569,'brass',n=5,wt=wt)


def face(g):
    # Centre of the painted almond apertures is y=115. The flare of
    # the lids and the lower lacquer contour read even viewed from above.
    def porcelain(p,n,u,v,c):
        light=(c[:,:,0]+c[:,:,1])*.5
        tint=np.stack([light*.847,light*1.104,light*1.216],axis=-1)
        return (tint*.629+c*.371)*np.array([.938,1.045,1.078])
    def sample(name,p,u,v):
        x,y,z=p.transpose(2,0,1)
        return u,115+(y-115)*1.018
    face=Paint('frost','front',.973,3.54,1.071,sample=sample,filter=porcelain,detail=.637)
    surface=countenance(g,(0,115,43.9),(.988,.931,1.041),face,'moon',lips='wave',animated=True)
    Eyelids(g,(0,115,43.9),(.988,.931,1.041),surface,'frost')
    for i,s in enumerate(SIDES):
        drop=g.joint('Pearls'+str(i),(s*22,130,20),'Head',tail=(s*21,155,22))
        with g.part('Lids','Head',(0,115,43.9),scale=(.988*s,.931,1.041)):
            # The inner end of the brow carries the expression.
            brow=[(3.1,-3.3),(7,-6.2),(13,-7.2),(18.46,-5.27),(20,-5.4)]
            g.sweep([surface(x,y,.681) for x,y in brow],[.416,1.043,1.066,.546,.111],
                    'hair',.669,n=6,r=11,wt=lambda t,p:bind('Brow'+str(i),'Head',step(.31,1,t)))
        with g.part('Pinnae','Head',scale=(s,1,1)):
            fin(g,(23,123,17),
                [[(22,116,17),(25,105,14),(33,99,4),(48,91,-8)],
                 [(22,119,18),(30,111,12),(39,108,5),(48,106,-3)],
                 [(23,121,18),(32,118,9),(38,117,6),(44,119,3)],
                 [(23,125,18),(27,128,14),(32,126,11),(34,125,9)]],
                Paint('sea','fb',.59,1.34,1.079),'brass',ear=True)
            g.oval((22,123,15),(4.1,7.9,5.6),'frost',10,6)
            g.jewel((24,126,18),3.29,'pearl',normal=(.83,0,.7),n=6)
        with g.part('Earrings',drop,scale=(s,1,1)):
            pts=[(22,126,18),(23,134,20),(22,144,21),(22,154,22)]
            g.line(pts,.55,'gold',n=5,r=6)
            g.ring((22,131,19),1.69,.46,'gold',normal=Z,n=8,k=5)
            for j in range(3):
                pos=(22.4,136.1+6.46*j,20+j)
                pearl(g,pos,1.84+.324*j,shape=1.28)
                g.ring((22.4,pos[1]-1.67,pos[2]),1.267,.373,'brass',n=7,k=4)
            g.sweep([(22,151,22),(22,153,22),(22,157,22)],[.62,1.09,.1],'gold',n=5,r=3)


def diadem(g):
    with g.part('Crown','Head'):
        def bough(points,w,offshoots=True):
            pts=list(map(V,points))
            g.sweep(pts,[w,w*.812,w*.71,w*.524,w*.334,w*.097],'gold',h=[w*.83,w*.696,w*.061],
                    n=7,r=len(points)*2-1,power=.873)
            g.line([p+Z*w*.746*(1-j/len(pts)) for j,p in enumerate(pts)],w*.146,'gilt',n=4)
            if not offshoots:return
            for j,pt in enumerate(pts[1:-1]):
                sign=1 if j%2==0 else -1
                along=(pts[j+2]-pts[j]).normalized()
                side=V((-along.y,along.x,.27)).normalized()*sign
                length=(6.3+2.6*cos(j*16.38+pt.x*.32))*(1.37-j*.072)
                branch=[pt,pt+side*(length*.546)+along*1.63,
                        pt+side*(length*.784)+along*(length*.67)+Z*.87,
                        pt+side*length+along*length]
                g.sweep(branch,[w*.55,w*.478,w*.285,w*.042],'brass' if j==0 else 'gold',n=5,r=6)
                if j%2==0:
                    g.sweep([branch[1],branch[1]+side*2.9+along*1.37,
                             branch[1]+side*5.2+along*4.4],[.88,.689,.143],'gilt',n=5,r=3)
                if j==1 or j==3:
                    pearl(g,branch[-1],1.111,shape=1.21)
        # One off-axis stem and increasingly horizontal side branches, in
        # descending tiers like the spears of a staghorn coral.
        bough([(0,79,43),(1,67,42),(6,57,38),(11,49,31),(6,41,26),
               (9,33,23),(6,25,22),(8,21,21),(3,15.4,20)],3.51)
        for i,s in enumerate(SIDES):
            with g.part(scale=(s,1,1)):
                bough([(14,87,38),(17,76,37),(24,66,34),(27,56,28),
                        (31,49,21),(31,39+i*5,17),(26,29+8*i,14)],2.953)
                bough([(25,94,29),(30,82,27),(34,75,25),(43,69,21),
                        (46,63,18),(55,53+4*i,15)],2.98)
                bough([(27,99,16),(35,92,14),(44,87,10),(49,81,5),(61,75,1)],2.372)
                g.line([(0,96,46),(11,85,42),(23,86,35),(30,94,23),
                        (29,99,7),(27,103,-6),(18,108,-16),(0,119,-22)],
                       [1.73,2.32,2.26,1.44,.631],'brass',r=16,n=7)
                g.line([(0,118,-21),(8,106,-22),(19,101,-17),(28,96,-10)],
                       [1.64,1.19,.816,.114],'gold',r=8)
                for x,y,z in [(12,85,42),(22,88,36),(29,97,26),(17,104,-17),(25,100,-13)]:
                    pearl(g,(x,y,z),2.037)
                g.leaf([(0,88,44),(9,77,41),(17,66,36)],2.06,'gilt',n=6,r=6)
        g.jewel((0,79,43),9.47,'pearl',n=12,depth=.68)
        pearl(g,(0,79,47),5.88,shape=1.124)
        g.jewel((0,97,45),4.13,'gold',n=4)
        g.leaf([(0,95,46),(0,99,46),(0,106,46)],2.21,'gold',n=6,r=5)


def tresses(g):
    g.joint('Curl',(0,99,-4),'Head',tail=(0,139,-18))
    g.joint('Surf',(0,139,-18),'Curl',tail=(0,198,-44))
    g.joint('Wake',(0,198,-44),'Surf',tail=(0,252,-47))
    waves=gradient(1,(104,'Head'),(129,'Curl'),(151,'Surf'),(184,'Surf'),(232,'Wake'))
    under=Paint('hair','all',.958,1.15,.989,filter=ink)
    with g.part('Tresses',waves):
        # The dark backing is continuous all the way down to the last turn.
        g.loft([(72,4.7,6,9),(75,15,16,11),(81,23.4,23.8,13),(88,27,29.3,14),
                (96,29,30,13),(106,29,26,10),(119,30.1,21,2),
                (132,34,19,-9),(144,36,21,-14),(165,41,20,-22),
                (181,40,22,-33),(201,43,19,-41),(215,41,18,-39),
                (231,35,13,-44),(246,15,9,-45),(258,4,4,-43)],
               under,n=34,warp=lambda p,t,a:p+V((sin(t*19)*t*2.7,0,t*cos(a*14)*3)))
        # Nine locks in the back, a rolling S-shaped silhouette on each side.
        for j in range(9):
            b=(j-4)*.25
            pts=[]
            for h,(y,w,z) in enumerate([(77,9,-1),(96,24,-17),(113,27,-19),(125,31,-22),
                    (141,34,-32),(158,39,-39),(173,41,-53),(190,41,-59),
                    (206,46,-59),(221,45,-57),(238,47,-61),(254,44,-59),(265,42,-43)]):
                drift=(h/12)**1.17
                x=b*w+sin(1.47*h+j*.66)*(7.83-1.6*b)*drift
                z+=5.33*(b**2)+cos(h*1.478-j*.673)*5*drift-8.37*step(113,131,y)
                pts.append((x,y-max(h-5,0)*(.307+3.46*abs(b)**1.1+1.41*sin(j)),z))
            def locks(x,z,t,a):
                f=.084*sin(4*a+2.86*t)+.044*cos(6*a-3*t)
                return x*(1+f),z*(1+f)
            r=7.21+1.39*cos(j*.31)
            g.sweep(pts,[1.33,4,r,r*1.086,r,8.56,6.97,4.97,2.1,.153],
                    under,[1,5,7.3,8.3,6.8,4.6,.139],shape=locks,n=12,r=28,twist=.36*sin(j))
            if j%2==0:
                g.line([V(x)-Z*(5.78*sin(t*pi/11)) for t,x in enumerate(pts[1:])],
                       [.11,.776,1.68,.884,.091],'wave',n=5,r=15)
        for i,s in enumerate(SIDES):
            with g.part(scale=(s,1,1)):
                g.sweep([(0,90,39),(11,88,36),(21,94,30),(25,105,24),(27,115,19),
                         (31,124,3),(31,140,-15),(38,151,-27),(44,159,-30),(48,157,-29)],
                        [3,9.183,8.9,6.3,6.1,8.3,5.2,.271],under,
                        [4,10,9.3,6.2,5,6,2.1,.164],n=12,r=22,shape=locks)
                for k,offset in enumerate((0,11,-7)):
                    pts=[(16,87,28-offset),(26,99,15-offset),(26,113,6-offset),
                         (30,124,1-offset),(39,138,4-offset),(37,149,1-offset),
                         (49,167,-7-offset),(47,189,-22-offset),
                         (57,208,-33-offset),(54,222,-38-offset),(63,237,-44-offset),
                         (56,249,-41-offset),(51,261,-40-offset),(54,267,-39-offset)]
                    pts=[(x+(j*.164)*k+sin(.73*j+2.1*k)*3.1-6.44*step(118,163,y),y-max(0,j-3)*k*1.71,z-2*k-15.31*step(114,147,y)) for j,(x,y,z) in enumerate(pts)]
                    if k==2:
                        # Keep the inside curl under the outer wave through the turn.
                        pts=[(x-13*step(112,y if False else 135,y)*step(196,156,y),y,z-7*step(108,136,y)*step(196,162,y)) for x,y,z in pts]
                    g.sweep(pts,[1,6,8.4,9.84,8.79,7.4,6.2,2.83,.129],
                            under,[1,6,7.63,9.1,7.5,4.16,.116],n=12,r=31,shape=locks)
                    if k==0:g.line([V(v)+Z*6*sin(t*pi/13) for t,v in enumerate(pts)],
                                   [.061,.54,.81,.923,.168],'wave',r=20)
                # Wisps sweep out in front of the temple.
                g.line([(3,92,42),(14,89,40),(22,96,34),(25,111,25),(29,120,21),
                        (38,133,4),(39,144,-7),(36,149,-11)],
                       [1,2.21,2.08,1.25,1.51,.128],'hair',n=7,r=17)
                g.line([(38,177,-13),(47,190,-19),(58,206,-29),(57,221,-28),(66,235,-39),(71,225,-41)],
                       [1.71,3.54,3.16,2.76,.22],'hair',n=7,r=15)


def carapace(g):
    collar=gradient(1,(128,'Head'),(147,'Neck'),(169,'Chest'))
    trunk_w=gradient(1,(227,'Chest'),(259,'Spine'),(292,'Pelvis'))
    def nape(name,p,u,v):
        # Ignore the profile of the far hand where it covers the sleeve.
        if name in ('left','right'):return u,v,.04
        x,y,z=p.transpose(2,0,1)
        return 309+np.sign(x)*np.clip(abs(x),11,32),np.clip(v,187.8,194.7)
    def neck(p,n,u,v,c):
        tone=np.clip(c[:,:,2],.54,.87)
        shade=np.array([.605,.762,.886])
        return (tone*.49+.629)[...,None]*shade
    with g.part('Neck',collar):
        g.loft([(124,9.7,12,18),(137,11.67,12,18),(149,12.36,13,16),(158,13,14,15),
                (164,16,17,14),(171,27,21,12),(181,42,25,9),(191,51,30,9),
                (199,42,31,12),(205,40,29,13),(211,36,26,13),(220,35,27,14),(229,32,28,12)],
               Paint('frost','portrait',.813,1.379,1.009,sample=nape,filter=neck),n=28)
        g.loft([(154,14,15.3,15),(156,15.1,17,15),(164,17.92,21,14),
                (170,23.1,23,13),(178,23.33,26.5,12),(184,17.7,26,11)],
               Paint('jade','fb',.891,1.57,.96),n=24,warp=lambda p,t,a:p+D*(11.41*abs(cos(a))**2*step(.623,.0,t)))
        for s in SIDES:
            g.sweep(sx(s,[(0,183,37),(3,167,35),(10,159,30),(15,154,23),
                          (19,152,19)]),[1.69,1.39,1.345,.221],'gold',n=7,r=9)
            g.line(sx(s,[(1,182,37),(10,174,35),(15,172,26),(16,154,17)]),
                   [.61,.91,1.25,.211],'gold',n=6,r=8)
        g.jewel((0,176,37),3.29,'pearl',n=7)
        g.beads([(-20,165,7),(-23,173,21),(-16,180,34),(0,186,41),
                 (16,180,34),(23,173,21),(20,165,7)],26,1.91)
        pearl(g,(0,187,41.5),4.47)
        g.ring((0,187,41.5),4.52,.864,'gold',n=12,k=5,normal=Z)
    with g.part('Cuirass',trunk_w):
        # A continuous fluted shell runs beneath the scale plates. The
        # raised diagonal scrolls belong to the same bending trunk.
        profile=[(189,34,29,10),(197,43,33,12),(205,46.6,35,13.43),
                 (213,47.41,37,14),(221,47.32,40,15),(230,46.65,38,16),
                 (238,44.22,34,16),(249,41.26,30.37,16),(261,38.44,28.27,15),
                 (269,37.31,26.29,15),(280,39.58,28.15,13),(292,46.21,31.29,11),
                 (302,50.75,35.81,10.44),(314,51.13,39,9.7),(326,48.47,36.69,6.47),
                 (337,40.28,30.22,5.75)]
        def mould(v,t,a):
            x,y,z=v
            curve=exp(-((y-224)/18.48)**2)*exp(-((abs(x)-23)/18.2)**2)
            v.z+=12.76*curve*step(0,.61,cos(a))
            v.y+=step(209,188,y)*(17.17*exp(-(x/11.9)**2)+5.9*exp(-((abs(x)-28)/19)**2))*step(.4,.96,cos(a))
            return v
        def scales(name,p,u,v):
            x,y,z=p.transpose(2,0,1)
            if name in ('left','right'):return u,v,np.where(v<240,.07,.45)
            return u,np.maximum(v,218-13*np.clip(np.abs(x)/29,0,1)) if name=='front' else np.maximum(v,244)
        def pigment(p,n,u,v,c):
            y=p[:,:,1]
            amount=np.clip((.65-c[:,:,0])/.35,.21,1)
            green=c*np.array([.718,.939,.94])*amount[...,None]+np.array([.117,.375,.385])*(1-amount[...,None])
            fade=np.clip((248-y)/12,0,1)
            return c+(green-c)*fade[...,None]
        g.loft(profile,Paint('jade','portrait',.963,2.14,1.014,sample=scales,filter=pigment),
               n=44,power=.91,warp=mould)
        # The inlet on the neckline follows the sculpture rather than the
        # cloth UVs. Key the ribs to the shell as the corset twists.
        def front(x,y):
            w,d,z=(lerpkeys([(p[0],p[j]) for p in profile],y) for j in (1,2,3))
            return z+d*max(0.,1-abs(x/w)**(2/.91))**(.91*.5)+12.76*exp(-((y-224)/18.48)**2)*exp(-((abs(x)-23)/18.2)**2)
        for s in SIDES:
            with g.part(scale=(s,1,1)):
                for j in range(2):
                    edge=[]
                    for x,y in [(0,210),(6,206),(14,201),(23,198),(32,196.6),(39,196),(43,194)]:
                        y+=j*3.17
                        edge.append((x,y,front(x,y)+1.597))
                    g.sweep(edge,[1.13,1.41,1.16,1.64,.69] if j==0 else .533,
                            'gold' if not j else 'brass',n=6,r=11)
                for j in range(4):
                    for k in range(5-j//2):
                        cx=7+6.01*k+2.67*(j%2)
                        cy=213.9+6.12*j
                        pts=[]
                        for dx,dy in [(-3.9,0),(-2.87,2.18),(0,3.8),(2.87,2.18),(3.9,0)]:
                            x=cx+dx
                            y=cy+dy-2.67*exp(-((x-19)/8)**2)
                            pts.append((x,y,front(x,y)+.591))
                        g.sweep(pts,[.094,.467,.642,.412,.11],'sea' if (j+k)%3 else 'brass',
                                n=5,r=6)
                for pts,w in [([(0,222,58),(8,210,51),(19,201.6,45),(31,202,36.4),(40,199,28.7),
                                 (45,195,22)],2.516),
                                ([(0,228,57),(7,216,57),(17,207,52),(29,206,44.4),
                                  (40,211,39),(43,223,35)],1.481),
                                ([(0,268,43),(7,255,47),(17,245,48),(31,239,45),
                                  (41,234,37),(46,221,24),(46,213,3)],1.61),
                                ([(6,288,43),(11,265,42),(21,248,44),(33,240,40),(39,246,35),
                                  (38,253,35),(34,255,35)],1.56),
                                ([(1,314,50),(20,293,39),(34,276,28),(39,268,18)],1.69),
                                ([(0,316,52),(19,306,47),(33,296,40),(47,293,25),(46,290,11)],1.734),
                                ([(24,296,39),(32,284,33),(37,281,25),(41,289,24),(36,290,31)],1.144),
                                ([(0,312,-31),(27,294,-19),(42,291,-11),(45,286,4)],1.61),
                                ([(0,294,-21),(11,267,-16),(23,248,-13),(37,243,-6)],1.37)]:
                    g.sweep(pts,[w*.712,w,w,w*.828,.18],'gold',n=6,r=9)
                g.leaf([(0,225,57),(10,208,52),(27,198,36)],3.81,'brass',n=6,r=7)
        g.sweep([(0,205,44),(0,214,54),(0,224,57),(0,242,54),(0,256,47),(0,282,44)],
                [.182,3.98,5.2,2.22,1.266,.526],'gold',2.55,n=8,r=14)
        g.jewel((0,222,59),8.09,'pearl',n=10)
        pearl(g,(0,222,63),4.91,shape=1.24)
        g.socket('Breast',(0,222,69),'Chest')
        pearl(g,(0,245,55),3.76)
        g.ring((0,245,54),3.934,.769,'gold',normal=Z,n=10,k=5)
    with g.part('Conch','Pelvis'):
        for j in range(-4,5):
            angle=.198*j
            tip=V((24*sin(angle),308-24*cos(angle),53-.836*abs(j)))
            base=V((j,311,51))
            g.sweep([base,base.lerp(tip,.57)+Z*3.1,tip],
                    [1.07,2.69,3.8,2.47,.74], 'pearl' if j%2==0 else 'bone',
                    [1.27,2.4,2.08,.51],n=7,r=6)
            g.line([base+Z*2,base.lerp(tip,.64)+Z*5,tip+Z*.73],.726,'gold',n=5,r=6)
        g.jewel((0,315,55),6.69,'pearl',n=10)
        pearl(g,(0,315,59),4.35)


def frills(g):
    for i,s in enumerate(SIDES):
        k=str(i)
        names=arms(g,i,(28,191,4),(54,198,-6),(123,205,-11),(191,206,-6),(215,209,-5))
        clav,upper,lower,palm=names
        weights=rolling_arm(g,i,names)
        with g.part('Arms',weights,scale=(s,1,1)):
            def filter_skin(p,n,u,v,c):
                # The pearl chain and fan have their own geometry.
                x,y,z=p.transpose(2,0,1)
                r=np.clip((abs(x)-108)/10,.0,1.)
                tint=(.101*np.cos(u*2*pi)+.892)[...,None]*np.array([.624,.781,.877])
                return tint+(salt(p,n,u,v,c)-tint)*r[...,None]
            skin=Paint('frost','fb',.945,1.31,1.06,filter=filter_skin,detail=.621)
            g.sweep([(30,195,5),(39,196,2),(49,196,-3),(57,198,-6),(66,200,-7),
                    (81,202,-9),(96,202,-10),(113,203,-11),(121,205,-11),
                    (129,206,-10),(136,207,-9),(149,207,-8),(171,206,-8),
                    (184,206,-7),(194,206,-6),(198,206,-6)],
                    [16.4,19.1,18.3,17.1,14.4,12.4,13.4,13.01,12.23,12.24,12.7,10.4,7.77,6.12,6.26,5.89],
                    skin,[21,20,19,17.8,14.1,12.1,13.1,12.3,12.1,13.1,13.7,11.23,9.43,8.86,8.86],
                    n=20,r=34,power=.966)
        with g.part('Armlets',upper,scale=(s,1,1)):
            for offset in (-4.2,-2.36,2.4,4.2):
                g.ring((103+offset,202.71,-10),(13.66,13.7),.646,'brass' if offset<0 else 'gold',
                       normal=X,n=17,k=5)
            g.sweep([(100,202.3,-10.51),(104,202.51,-10),(106.4,202.9,-10.21)],
                    13.81,'jade',13.79,n=16,r=4,power=.953)
            g.jewel((103,201,4.2),3.58,'pearl',n=6)
        with g.part('Armlets',lower,scale=(s,1,1)):
            for j in range(2):
                g.ring((183+j*5.2,206,-6.8),(7.13,9.274),(.819,.91),'gold',normal=X,n=15,k=5)
            g.line([(174,202,-16),(179,202,-15.5),(184,201,-14.5),(193,201,-14)],
                   [.128,.912,1.343,.384],'gold',n=5,r=6)
        hand(g,i,54.1,21.5,12.11,Paint('frost','fb',.844,1.13,1.044,filter=salt),
             'frost',nail='jade',claws=.43,rich=True)
        bone=g.joint('Fin'+k,mirror(s,(42,198,21)),clav,tail=mirror(s,(85,154,5)))
        def nacre(p,n,u,v,c):
            blue=np.clip(c[:,:,2],.259,.713)
            depth=np.clip((202-p[:,:,1])/63,.1,1.)
            return (blue*1.034)[...,None]*np.array([.201,.983,1.028])+depth[...,None]*np.array([.065,.087,.032])
        with g.part('Fins',bone,scale=(s,1,1)):
            # Fin rays, not branches of the crown. The high corner folds
            # backwards to leave the profile of the ear visible.
            fin(g,(42,198,21),[
                [(39,193,22),(43,172,13),(51,153,16),(65,138,4),(80,129,-12)],
                [(42,195,22),(53,181,18),(70,166,9),(87,159,-9),(96,153,-18)],
                [(43,197,23),(59,187,17),(80,183,2),(96,182,-8),(103,177,-16)],
                [(45,201,23),(57,193,15),(72,187,5),(83,186,-7),(91,186,-15)]],
                Paint('sea','fb',.834,1.406,1.,filter=nacre),'gold')
            g.jewel((44,197,23),6.36,'pearl',normal=(.24,-.49,.89),n=8)
            pearl(g,(44,196,26),3.782)
        # Loose pearls are attached to a separate guide per arm. The inboard
        # end follows the clavicle. The outboard end tracks humeral rotation.
        base=g.joint('Swell'+k,mirror(s,(68,217,1)),upper,tail=mirror(s,(84,213,0)))
        with g.part('Festoons',scale=(s,1,1)):
            for points,count in [([(43,197,26),(57,201,22),(72,201,14),(87,199,9),(103,201,5)],14),
                                 ([(44,198,25),(59,214,21),(80,218,12),(98,213,4),(103,201,5)],17),
                                 ([(103,203,-24),(100,207,-25),(93,212,-27),(74,210,-28),(63,196,-24)],12)]:
                def guide(t,p):
                    x=abs(p.x)
                    if x<68:return bind(clav,base,step(44,68,x))
                    return bind(base,upper,step(68,107,x))
                g.beads(points,count,1.977,'pearl',wt=guide)


def walk(g):
    def dermis(p,n,u,v,c):
        tone=np.clip(c[:,:,2],.33,.79)[...,None]
        ankle=np.clip((p[:,:,1]-517)/39,0.,1.)[...,None]
        return (tone*np.array([.687,.874,1.046]))*(1-ankle)+np.array([.612,.761,.835])*ankle
    for i,s in enumerate(SIDES):
        leg,knee,foot=legs(g,i,(23,314,6),(39,454,16),(52,568,-1),(63,599,52))
        wt=gradient(1,(306,'Pelvis'),(341,leg),(430,leg),(464,knee),(554,knee),(575,foot))
        with g.part('Legs',wt,scale=(s,1,1)):
            def remap(name,p,u,v):
                x,y,z=p.transpose(2,0,1)
                x=np.sign(x)*np.clip(abs(x),.192*y-51,.137*y-17)
                return 309+x,np.clip(y,411,548)
            # Keep ankle, heel, arch and instep on the same loops. Turn
            # each ring by fitting the rear and front outlines separately.
            profile=[(303,18,21,6,21),(317,23,26,7,23),(339,25,29,8,24),
                     (368,23,26,9,27),(399,19,23,10,31),(427,16.3,19,13,35),
                     (440,14.6,17,14,37),(449,14.2,17.1,15,38),(456,13.81,15.77,16,39),
                     (465,13.24,15.51,13,41),(474,14,17,10,42),(488,15.54,19,7,43),
                     (503,14.73,18,4,44),(521,12.66,15,2,47),(543,9.44,12,1,50),
                     (552,8.35,10.6,0,51.4),(559,8.16,9.68,0,52),(566,8.44,10,0,52)]
            contour=[(x,w,y,z-d,y,z+d) for y,w,d,z,x in profile]
            contour.extend([(52,8.83,575,-10.92,571,10.63),
                            (52.5,9.29,584,-11.86,575.2,12.15),
                            (52.61,9.52,592.71,-11.32,578.34,14),
                            (53.44,9.9,597.81,-7.21,581.8,17.91),
                            (54.57,10.26,599.66,-1.62,585.5,23),
                            (56.2,10.41,599.9,9,588,28),
                            (57.84,11.38,599.71,19,590.33,33),
                            (59.22,12.78,600.26,29,591,37),
                            (60.79,13.26,600.96,38,592.16,41),
                            (61.3,13.11,600.68,43,593.51,44.56),
                            (61.9,12.22,599.4,46,595.49,47)])
            def sole(j,k,t,u):
                x,w,a,b,c,d=contour[j]
                theta=tau*(u-.5)
                lean=step(.73,1,t)
                q=.5+.5*signed(cos(theta),1-.248*lean)
                return V((x+signed(sin(theta),1-lean*.092)*w,blend(a,c,q),blend(b,d,q)))
            g.patch(len(contour),18,sole,Paint('frost','front',.67,1.097,1.121,sample=remap,
                                                filter=dermis,detail=.64))
        with g.part('Sandals',foot,scale=(s,1,1)):
            for j in range(5):
                x=(51.97,58.56,63.96,68.58,72.59)[j]
                w=(3.91,2.95,2.56,2.25,1.92)[j]
                z=(58.8,57.7,55.8,52.92,49.94)[j]
                def round_tip(row,col,t,u):
                    advance=(41,44.86,z-4.25,z-2.73,z-1.189,z-.38,z)[row]
                    scale=(.917,1,.969,.932,.795,.52,.176)[row]
                    radius=(3.91-.168*j)*scale
                    y=597.5+.167*j-.462*(1-t)*sin(pi*t)
                    return V((x+scale*w*signed(sin(tau*u),.883)+t*.16,
                              y+radius*signed(cos(tau*u),.893),advance))
                g.patch(7,8,round_tip,'frost')
            g.sweep([(52,602,-13.7),(53,602,-9),(53,602.4,-1),(57,602.8,12),(59,603,31),
                     (60.43,603,48),(58.87,603,56.82),(57.28,603,60.73)],
                    [4.1,9.91,11.07,11.7,13.91,15.46,12.07,5.21],'brass',
                    [2.41,3,3.41,3.23,3.11,3.13,3.04,2.14],up=D,r=14,n=14,power=.592)
            # Central rib, two ankle circlets and paired pearls.
            g.line([(52,550,12),(52,564,10.44),(52,573,11.61),(52.7,578.2,14.4),(54.45,585.31,23),
                    (57.46,589.03,31),(60,590.79,37),(60.84,591.92,41.24)],
                   [1.71,1.99,1.58,1.37,1.56],'brass',r=14,wt=wt)
            for j in range(2):
                g.ring((51.63+j*.49,555+j*11.83,.21),(8.57+j*.28,11.46-.32*j),(1.21,2.04),
                       'gold',rot=rx(-.371+.098*j),n=18,k=6,wt=wt)
                m=SIDES[j]
                g.line([(53+10.42*m,601,6.34),(53+10.18*m,592,7.3),(53+8.99*m,582,9),
                        (52+6.85*m,576,10.71),(52,570,11.57)],1.46,'brass',r=10,wt=wt)
            g.line([(53+10.1*cos(pi*j/16),600.1-20.76*sin(pi*j/16),
                     6.4-18.92*sin(pi*j/16)) for j in range(17)],1.53,'gold',n=6,r=19)
            g.line([(46.73,602,39),(46.7,596,39.82),(49.74,592.97,40.46),
                    (55.7,591.67,41),(61,591.12,41.5),(68,592.37,41.12),
                    (73.54,594,40.56),(74.61,597.7,39.64),(74.91,601.4,39)],1.76,'gold',r=13)
            with g.part(weight=knee):
                g.jewel((52,555,12.36),4.78,'sea',n=4)
                g.leaf([(52,562,13),(52,554,14),(52,543,13)],3.03,'gold')
            pearl(g,(60.3,589.9,41),2.61)
            pearl(g,(52.7,577.32,14.49),2.66)

def train(g):
    g.joint('Skirt',(0,309,8),'Pelvis',tail=(0,413,-27))
    g.joint('Deep',(0,413,-27),'Skirt',tail=(0,556,-86))
    g.joint('Banner',(0,310,47),'Pelvis',tail=(0,380,57))
    for k,s in enumerate(SIDES):
        rim=g.joint('Tide'+str(k),mirror(s,(33,315,14)),'Skirt',tail=mirror(s,(76,415,21)))
        tip=g.joint('Foam'+str(k),mirror(s,(76,415,21)),rim,tail=mirror(s,(108,549,48)))
        def hem(t,p):
            # Blend over the full arc so the rear wave never rolls the
            # piping back on itself at the side of the skirt.
            angle=atan2(abs(p.x),p.z+step(321,562,p.y)*19)
            blend_back=step(.921,2.88,angle)
            lower=step(375,464,p.y)
            influences={rim:(1-lower)*(1-blend_back),tip:lower*(1-blend_back),
                        'Skirt':(1-lower)*blend_back,'Deep':lower*blend_back}
            attach=step(299,367,p.y)
            return {key:val for key,val in {
                **{k:v*attach for k,v in influences.items()},'Pelvis':1-attach}.items() if val>0}
        with g.part('Train',hem,scale=(s,1,1)):
            def blue(p,n,u,v,c):
                x,y,z=p.transpose(2,0,1)
                fade=np.clip((y-384)/175,0,1)
                fray=np.clip((y-559)/22,.0,1.)
                shade=(np.array([.094,.171,.382])+fade[...,None]**1.95*np.array([0,.164,.057]))
                clarity=np.clip((c[:,:,2]-c[:,:,1])/.119,.075,.756)
                grain=(.904+.197*np.cos(tau*26*u+sin(pi*.11)*v*5))
                return (shade*grain[...,None]+(c-shade)*clarity[...,None])*(1-.067*fray[...,None])
            profile=[(292,45,34,11),(320,57,51,3),(364,68,64,3),(426,83,75,-2),
                     (498,97,93,-10),(544,115,107,-21),(573,122,107,-20)]
            angles=[.009,.425,.724,.747,.668]
            skirt=drape(g,profile,angles,pi+.035,
                        Paint('blue','all',.958,1.121,1.047,filter=blue),
                        n=45,r=18,folds=6,depth=[1.11,4.87,8.84],wave=3.25,
                        thickness=3.97,hem=lambda k,a:5.69*cos(9*k*pi+.54)-14.3*sin(a)**2+5.73*cos(a),
                        trim=('gold',2.24),fitted=True)
            for j,u in enumerate([0,.018]):
                g.line([skirt(i/21,u,-.276) for i in range(22)],
                       1.77 if not j else .662,'brass' if j else 'gold',n=6)
            # Pairs of hook-shaped gold scrolls curl back into the cloth.
            for j,offset in enumerate((.11,.312,.589,.841)):
                g.line([skirt(.984-.017*sin(pi*i/10),offset+i*.014,-.086) for i in range(11)],
                       [.166,.422,.731,.491,.222],'brass',n=4)
                for d in SIDES:
                    curve=[(.989,0),(.957,1),(.916,1.45),(.884,1.8),(.881,2.69),
                           (.913,2.84),(.931,2.37),(.916,2.05)]
                    g.sweep([skirt(t,offset+d*x*.016,-.092) for t,x in curve],
                            [1.71,1.26,1.28,1.101,.188],'gold',n=5,r=10)
            def sea(p,n,u,v,c):
                # Peacock silk over a full lining. The shading carries the
                # change in thickness through to the opaque game material.
                x,y,z=p.transpose(2,0,1)
                shine=(.547+.339*np.clip(c[:,:,2],.173,.831)+.111*np.sin(21.86*u+v*5.22))
                return shine[...,None]*np.array([.361,.807,.871])
            with g.part('Cataract',hem):
                flounce=drape(g,[(299,47,38,10),(329,66,54,10),
                         (366,79,66,2),(413,97,79,-8),(455,105,87,-16),(505,113,99,-18)],
                      [.473,.639,.872,1.352,1.817],
                      [2.41,2.76,2.54,2.238,2.101],
                      Paint('sea','all',.874,.947,.938,filter=sea),
                      n=18,r=16,folds=2.91,depth=[2,4,8.57],
                      thickness=1.94,hem=lambda k,a:21*sin(pi*k),
                      flare=lambda k,t,a:6.17*t*sin(9*t*pi+2*k)+4.71*step(0,.14,t)*step(.53,.19,t))
                for u in (0,1):
                    g.line([flounce(i/17,u,-.19) for i in range(18)],
                           [.328,.736,.529,.164],'sea',n=4)
        with g.part('Swags','Pelvis',scale=(s,1,1)):
            for points,count in [([(33,297,39),(23,317,52),(12,326,58),(0,328,59)],9),
                            ([(33,297,39),(24,320,54),(13,339,59),(0,343,60)],11),
                            ([(35,298,37),(50,312,27),(57,317,5),(54,313,-8),(37,298,-21)],14),
                            ([(33,298,-21),(20,322,-52),(10,327,-57),(0,328,-58)],9),
                            ([(33,298,-22),(22,328,-53),(12,340,-57),(0,344,-61)],11)]:
                g.beads(points,count,2.477,sides=6)
    with g.part('Stole',gradient(1,(304,'Pelvis'),(334,'Banner'))):
        ribbon(g,[(0,303,49),(0,343,52),(0,382,56),(0,402,57),(0,428,61)],
               [12,20,19,13,9,.216],[2,4,5,4,.187],
               Paint('sea','front',.829,1.34,.978),n=19,r=12,folds=4,flute=.79)
        ribbon(g,[(0,310,53),(0,351,57),(0,382,62)],[8,11,7,.13],[2,2.73,1.35,.373],
               Paint('jade','front',.931,1.61,.987),n=12,r=10,folds=2)
        for s in SIDES:
            g.line(sx(s,[(7,310,55),(9.7,330,56),(9.9,346,59),(7,367,60),(0,382,62)]),
                   [.76,.976,1.31,.943,.111],'gold',r=13)


def perform(p,t,clip):
    # The arms break the still surface. Timing is deliberately offset from
    # the spine, which drives the heave before a fan or a surge.
    a=tau*t
    idle=float(clip=='Idle')
    guard=float(clip=='Guard')
    wave=idle+guard
    arrival=clip=='Arrive'
    shell=arrival*step(.623,.141,t)
    lift=arrival*pulse(t,.132,.529,.918)
    fall=step(.02,.91,t)*float(clip=='Fall')
    surge=float(clip=='Surge')
    spin=float(clip=='Whirlpool')
    fan=float(clip=='Fan')
    orbit=float(clip=='Orbit')
    cast=fan+surge+spin+orbit
    swell=sin(a)*wave
    breath=cos(a-.612)
    high=pulse(t,.047,.338,.527)*cast
    aim=pulse(t,.166,.394,.522)*cast
    hit=pulse(t,.346,.504,.793)*cast
    crest=pulse(t,.472,.618,.972)*cast
    drop=pulse(t,.326,.521,.796)*surge
    swirl=spin*pulse(t,.074,.331,.564)
    circle=orbit*pulse(t,.224,.492,.841)
    twist=swirl*38.11+22.9*orbit*aim-28.78*hit*(spin+orbit)+2.53*swell
    lag=pulse(t,.276,.512,.697)*cast
    p.set('Pelvis',-4+2.42*breath+6.46*high-3.64*hit+4*drop+13*fall,
          -9.51+twist*.647,1.81*swell+1.53*high-8.31*swirl+13*fall,
          p=(.048*swell-.083*spin*aim,.312+.076*breath+.247*high+.119*circle-.079*drop-.153*fall,
             -.069*high+.094*hit+.033*swell+.064*fall))
    p.set('Spine',1.31+1.92*swell-9.16*high+11.41*hit+4*drop-8*circle+17*fall,
          6.9+twist*.55-3.5*swell+9.83*high*fan,1.61*breath+3*high-6.73*hit*spin-6*fall)
    p.set('Chest',2.52+1.27*swell-6*aim+8.61*hit-9*circle+6.6*fall,
          11.6+twist*.723-3.4*swell-11.2*hit*fan,-2.16+4.16*swell+4.69*swirl+2.64*hit+4*fall)
    p.set('Neck',-2.15+1.75*swell+4*high+2.43*hit+5.33*guard+12.47*fall,
          -4.69-twist*.65,-1.62*breath-2.43*high+3.33*swirl)
    p.set('Head',-3.1-1.42*breath+4.27*swell+5.58*high-13*hit+5.76*drop-5.8*circle+14.76*fall,
          -4.56+1.35*breath+.87*swell-twist*.76+7.61*crest-4.9*guard+6.46*fall,
          2.64+4*swell+3*swirl-6.52*hit*fan-5.6*fall)
    if arrival:
        p.add('Pelvis',4.47*shell-4*lift,48*shell-23*lift,p=(0,.317*lift-.253*shell,0))
        p.add('Chest',7.29*shell-7*lift,-31*shell+29*lift)
        p.add('Neck',2.4*shell-4.1*lift)
        p.add('Head',12.46*shell+6.6*lift,-14*shell-9*lift)
    silence=step(.667,.687,t)*step(.727,.695,t)*idle
    hush=step(.11,.41,t)*step(.91,.601,t)*guard
    inhale=.144*(1+breath)+.621*aim+.572*hit+.166*swirl+.146*lift
    p.set('Lip',p=(0,-.00285*inhale,.00037*inhale))
    blink(p,silence+.36*aim+.153*swirl+arrival*step(.364,.18,t)+.46*hush+step(.38,.706,t)*fall)
    for i,s in enumerate(SIDES):
        k=str(i)
        phase=sin(a+s*1.14)
        p.set('Brow'+k,z=s*(1.9*swell+1.6*breath+3*aim-7*fall),
              p=(0,.0021*phase+.0046*crest-.0037*aim-.0021*silence+.005*fall,.0006*crest))
        p.set('Pearls'+k,2.14*phase+8.19*high-9.3*lag+14*crest-19*fall,
              -s*4.86*phase,-s*4.53+4.74*breath+4.81*high+9.48*crest*spin)
        p.set('Clav'+k,2*s*phase,s*(1.9+7*high-3*hit+5*guard),s*(-2+2.63*phase+9*aim+3.94*hit))
        w=V((.536+.086*phase,-.279+.304*s+.094*phase,.461+.144*s+.076*breath))
        pole=V((.681,-.556,-.617))
        roll=-49.71-53.6*s+9.34*phase
        wrist=-2.11-8.76*s+9.67*phase
        arc=0.
        close=.269+.093*phase
        spread=4.91+1.32*breath
        if arrival:
            w=w.lerp(V((-.179,.161*s-.122,.682+.025*s)),shell)
            w=w.lerp(V((.879,.14*s+.112,.305)),lift)
            spread+=5*lift
            roll+=23*shell+8*lift
            wrist+=13*shell+24*lift
            close+=.149*shell-.086*lift
        elif guard:
            w=V((-.128+.174*s,.167*s+.031*swell,.718+.047*s))
            roll=-46-11*s+3.33*breath
            close=.423+.111*phase
            arc=10.4*s
        elif surge:
            # Lift with upturned wrists, then throw the curtain down.
            rise=pulse(t,.028-.014*s,.302-.021*s,.516-.014*s)
            w=w.lerp(V((.447,.743+.112*s,.348)),rise)
            w=w.lerp(V((.611,-.591+.072*s,.421)),drop)
            w=w.lerp(V((.879,-.188,.192)),crest*.627)
            roll+=81*drop-21*rise
            wrist+=13*rise+19*lag
            close+=.127*rise-.198*drop
            spread+=7*lag
        elif spin:
            # Spiral around a high lead arm, drawing the other hand down.
            w=w.lerp(V((.292,.193+.593*s,.632-.262*s)),high)
            w=w.lerp(V((-.117+.094*s,-.026+.26*s,.709-.091*s)),swirl)
            w=w.lerp(V((.593,.281-.469*s,.449+.129*s)),hit)
            w=w.lerp(V((.928,-.082,.271)),crest*.597)
            roll+=41*swirl+39*hit*s
            wrist+=24.41*swirl-13.66*hit
            arc=26*s*high-16*s*hit
            close+=.399*swirl-.13*hit
        elif fan:
            gather=pulse(t,.019,.296-.041*s,.46-.01*s)
            offer=pulse(t,.331+.014*s,.483+.024*s,.681+.04*s)
            coast=pulse(t,.467+.023*s,.633+.03*s,.919)
            w=w.lerp(V((-.27+.066*s,.162*s-.23,.564+.064*s)),gather)
            w=w.lerp(V((.149+.085*s,.196+.065*s,.896)),offer)
            w=w.lerp(V((.885,.116+.163*s,.219)),coast)
            roll+=45*gather+64*offer+28*coast
            wrist+=31.22*offer+6.1*coast
            arc=12*gather+6*offer
            spread+=6.2*offer
            close+=.321*gather-.111*offer
        elif orbit:
            w=w.lerp(V((-.185,.179*s,.643+.123*s)),high)
            w=w.lerp(V((.913,.231*s+.007,.16)),circle)
            w=w.lerp(V((.554,.467*s,.477)),crest*.494)
            roll+=52*high-22*circle
            wrist+=37*circle
            spread+=6.12*circle
            close+=.331*high-.129*hit
        if idle:
            # Wrist and fingers trail a call to the shoal.
            sea=pulse(t,.266,.565,.894)
            w=w.lerp(V((.24,-.217+.41*s,.587+.099*s)),sea*.74)
            roll+=s*14.77*sea
            close+=.168*sea
            wrist-=12.5*sea
        w=w.lerp(V((.571,-.759,.119+.102*s)),fall)
        w.x+=.094*sin(pi*fall)
        p.arm(i,w,pole,roll+36.41*fall,(arc,-6.47+11.64*hit,wrist-29.33*fall))
        # The mantle is hinged at the pearl. Open a path for the upper
        # arm before it lifts, then return to the flared resting shape.
        clav=p.world('Clav'+k)[0]
        u=clav.inverted()@(p.world('Elbow'+k)[1]-p.world('Arm'+k)[1])
        u.normalize()
        rise=step(-.654,-.04,u.y)
        sky=step(.12,.649,u.y)
        front=step(.163,.714,u.z)*(1-sky)
        open_=max(rise,front)
        extension=step(.59,.87,s*u.x)*(1-front)
        sleeve=step(.02,.412,u.z)*step(-.478,.12,u.y)*(1-.839*sky)
        pitch=4*phase-14*aim+7*hit
        yaw=-1.71+6.32*high-8.46*hit+3*phase-6*fall
        flap=2.34*phase-3.34*high-9*lag+6.74*crest
        p.set('Fin'+k,9*swirl+blend(pitch,12+16*sky-2*front+2*phase+8*sleeve,open_),
              s*(blend(yaw,-18-19*rise-2*sky+9*front+1.6*phase,open_)-8*swirl),
              s*blend(flap,-7-13*sky+10*front-2*extension+12*sleeve+1.2*phase,open_))
        p.grip(i,max(.036,close+fall*.603),spread)
        p.set('Swell'+k,4.2*phase,-s*3.86*lag,s*(2*phase-2*aim-5.2*lag+3.4*crest),
              p=(.006*s*phase,-.009*breath-.029*aim+.021*hit,-.013*lag))
        p.set('Thigh'+k,-3.53+6.43*s+2.66*phase+3*aim+3.16*lag-2.8*drop-8.63*fall,
              s*5.86+twist*.09,s*(-1.73+.71*breath)+2*swell)
        p.set('Shin'+k,11.86+7.52*s+4.66*breath+9.53*high-2.27*drop+4*lag+24*fall)
        p.set('Foot'+k,22.26+7.71*s+3.31*swell+3.19*crest+7*aim-9.87*drop,2.56*s,-3.74*s)
        p.set('Tide'+k,1.3+2.18*phase+2*lag+3.6*crest+2.8*fall,-.198*twist-3.7*phase,
              s*(1.67+1.88*breath+.93*high+4.73*hit+3.75*circle+2.72*fall))
        p.set('Foam'+k,1.62+2.94*sin(a+1.1*s)+5.2*aim-3.14*crest,4.8*phase-4.15*crest,
              s*(2.4*breath+3.19*crest+3.68*lag))
    p.set('Curl',3.65-3.66*swell+6*aim-4.72*lag+12.1*fall,-.109*twist+4*breath,-1.2*breath+2.9*swell)
    p.set('Surf',2.33*breath+3.2*lag-6.83*crest+9.46*drop+2.1*swirl,-3.66*swell-4.2*lag,4*breath-.37*twist)
    # Let the roots turn with her face. The middle of the mane glides
    # across her upper back instead of following the full head turn
    # through a shoulder fin. The tips retain their independent lag.
    basis,base=p.world('Chest')
    if spin:
        rotation,turn=p.world('Curl')
        settle=base+basis@(p.bind('Curl')-p.bind('Chest'))
        p.place('Curl',turn.lerp(settle,.41*swirl),rotation.slerp(basis,.53*swirl))
    orient,mid=p.world('Surf')
    nape=base+basis@(p.bind('Surf')-p.bind('Chest')+V((0,0,-.018)))
    p.place('Surf',mid.lerp(nape,.711+.254*swirl),orient.slerp(basis,.786))
    p.set('Wake',-7.5*sin(a-1.61)-8*lift+12.61*aim-11*lag+11.22*crest,.152*twist,
          5.57*sin(a-.557)-.277*twist-11.41*crest)
    p.set('Skirt',3.22+8.35*lift+1.82*swell-4*aim+4.22*lag+3.17*crest,2.11*swell-.114*twist,-.98*breath)
    p.set('Deep',4.3*sin(a-.732)+2.42*aim+5.11*lag,5.21*sin(a-.761)-.176*twist,4*swell)
    p.set('Banner',-7.11+3.69*sin(a+.454)-7.11*lag-6*circle-11*fall,-4.03*breath,1.51*swell-.123*twist)


def make():
    g=Studio('thessa',618,15,606,3.10,100000,atlas=3072)
    g.view['left']=(318,1,0)
    g.view['right']=(300,1,0)
    g.radius=.84/1.49
    trunk(g,(0,307,8),(0,263,14),(0,212,11),(0,157,14),(0,116,17),(0,115,44))
    face(g)
    tresses(g)
    diadem(g)
    carapace(g)
    frills(g)
    walk(g)
    train(g)
    for name,length in (('Idle',3.967),('Arrive',1.02),('Surge',1.86),('Fan',1.422),('Whirlpool',2.04),
                        ('Orbit',2.066),('Guard',2.866),('Fall',.61)):
        g.clips[name]=length,lambda p,t,name=name:perform(p,t,name)
    return g
