"""Crimson Choir. Separate fan, wing, crest and toe chains give each
flight a weight shift and a recovery. Drawn in a 781 unit square.
"""
from forms import *
from anatomy import *
import plumage
from animation import pulse, value, q


def base():
    g=Studio('harpy',781,41,753,2.26,100000)
    g.view['left']=(405,1,0)
    g.view['right']=(385,1,0)
    g.radius=.327
    g.capsule_height=1.92
    trunk(g,(0,426,0),(0,365,7),(0,314,6),(0,248,5),(0,219,12),(0,194,44))
    g.socket('Breast',(0,312,69),'Chest')
    g.socket('Throat',(0,248,37),'Neck')
    return g


def skin(p,n,u,v,c):
    # Rebuild the lit colour around the mouth and cheek below the mask.
    x,y,z=p.transpose(2,0,1)
    b=.5+.46*np.clip((c[:,:,0]-.21)*1.61,0,1)
    cheek=np.exp(-((y-214)/6)**2-((abs(x)-16.4)/6)**2)
    base=np.array([.959,.719,.605])*b[...,None]
    return base+cheek[...,None]*np.array([.077,-.036,-.018])


def aurum(p,n,u,v,c):
    a=np.clip(.417*c[:,:,0]+.621*c[:,:,1]+.087,.217,1.)
    return np.stack((a,np.minimum(1.,a*.863-.031),a*.616-.126),axis=2)


def lacquer(p,n,u,v,c):
    a=np.clip(c.mean(axis=2)*.799+.048,.076,.368)
    return np.stack((a*1.031,a*.977,a*1.089),axis=2)


def face(g):
    center=(0,199,44.8)
    size=(1.181,1.022,1.13)
    skincoat=Paint('skin','front',.925,3.54,1.041,filter=skin,detail=.627)
    makeup=Paint('wine','front',.784,3.11,.966,detail=.441)
    skinface=countenance(g,center,size,skincoat,'bone',lips=makeup,white='pearl',
                         iris='brass',animated=True,iris_size=1.493)
    Eyelids(g,center,size,skinface,skincoat,depth=1.14)
    for i,s in enumerate(SIDES):
        with g.part('Ears','Head',scale=(s,1,1)):
            g.oval((25,202,15),(5.16,10.38,6.17),skincoat,10,7,rot=rz(.267))
            g.oval((28,202,17),(2.93,6.31,3.63),makeup,8,6,rot=rz(.267))
            g.line([(26,210,17),(29,206,21),(30,197,18),(27,194,18)],
                   [.74,1.62,1.79,1.115],skincoat,n=6,r=8)
            g.jewel((29,208,19),1.9,'ruby',(.71,.34,.68),n=6)
        g.socket('Eye'+str(i),mirror(s,(12.46,198.8,46.6)),'Head')
    with g.part('Gorget','Neck'):
        g.loft([(206,10,14,9),(216,22,17,7),(227,18,16,6),(238,16,16,6),
                (248,19,17,6),(258,23,21,5),(268,31,24,5)],
               skincoat,16,wt=gradient(1,(218,'Head'),(234,'Neck'),(244,'Neck'),(268,'Chest')))
        g.loft([(229,20,19,4),(233,21,20,4),(245,22,23,4),
                (251,33,27,3),(261,44,31,2),(271,44,43,3),(282,36,49,7)],
               Paint('steel','all',.894,1.487,1.26),24,power=.819,
               warp=lambda p,t,a:p+D*(11.33*max(cos(a),0)**3-abs(sin(a))*7),
               wt=gradient(1,(243,'Neck'),(262,'Chest')))
        for s in SIDES:
            g.line(sx(s,[(0,259,27),(8,247,24),(12,238,21),(19,234,11),
                         (19,229,1),(14,228,-11),(0,229,-16)]),
                   [.78,1.52,1.91,1.31,1.87,1.077],'brass',n=6,r=9)
            g.line(sx(s,[(0,289,58),(14,280,50),(22,272,46),(39,267,30)]),
                   [1.91,1.37,1.27],'brass',n=6,r=6,wt='Chest')


def masque(g):
    # Two independent halves frame real eyelids. Front edge rows turn
    # inside to form a lip, and the rear flares reach around the ears.
    gold=Paint('brass','all',.941,2.247,1.143,filter=aurum)
    with g.part('Mask','Head'):
        for i,s in enumerate(SIDES):
            with g.part(scale=(s,1,1)):
                orbit=list(map(V,[(4.12,202,48.9),(5.3,200.3,48.45),(9.41,197.643,47.73),
                          (15.63,195.41,44.1),(21.72,193.97,39.6),(20.13,198.73,42.01),
                          (16,201.21,44.86),(11,202.531,46.97),(6.1,203.1,48.33)]))
                silhouette=list(map(V,[(.57,205,59),(.363,192,55),(2,181,52),
                                     (17.11,179,46.6),(33,173.21,20.411),(29.37,198,21.736),
                                     (21,213.26,37.14),(10.7,210.1,47.21),(1.682,217.2,54.89)]))
                def loop(points,t):
                    n=len(points)
                    u=int(t*n)
                    return points[u%n].lerp(points[(u+1)%n],t*n-u)
                def cell(t,f,l=0):
                    p=loop(orbit,t).lerp(loop(silhouette,t),f)
                    arch=(1-abs(f-.523)*1.694)
                    return p+V((sin(t*pi)*2.77,0,5.12))*arch-V((.91,0,3.313))*l
                g.patch(36,16,lambda j,k,t,u:cell(t,min(k,15-k)/7,k>7),gold,loop=True)
                for f,mat in ((.012,'bronze'),(.949,'brass')):
                    g.line([cell(t/36,f,-.124) for t in range(37)],.911 if f==.012 else .853,mat,n=5)
                for j in range(3):
                    g.sweep([(13+3*j,185+8*j,50-2.37*j),(21+2*j,182+9*j,44-1.6*j),
                             (29+2*j,177+10*j,34-4.1*j),(34+1.6*j,168+12*j,19-3*j),
                             (40-j,151+15*j,-2-j*4)],[1.68,6.13,7.37,5.2,.19],
                            gold,[1.3,2.52,2.19,1.96,.163],n=8,r=9,twist=.231,power=.793,
                            shape=lambda x,z,t,a:(x,z*(1-.63*abs(x))-.34*x*x))
                    g.line([(13+3*j,185+8*j,50-2.37*j),(21+2*j,182+9*j,46-1.6*j),
                            (29+2*j,177+10*j,36.3-4.1*j),(34+1.6*j,168+12*j,20-3*j),
                            (40-j,151+15*j,-2-j*4)],[.32,.96,1.03,.861,.197],'gold',n=5,r=8)
                g.line([(1.1,199.9,57),(6,193,54),(13,190.6,51),(21,187,45.4),(30,180,35)],
                       [.71,1.1,1.471,1.321,.51],'gold',n=6,r=7)
        g.loft([(163,.53,.74,44),(173,10.31,5.41,44),(180,16,8.4,45),
                (190,9.3,8.34,48.33),(199,5.31,7.6,52.4),(206,4.01,6.46,54.733),
                (212,3.51,5,55.8),(218,.421,.719,59.57)],
               gold,10,power=.823,smooth=False)
        for s in SIDES:
            g.line(sx(s,[(0,165,44),(8,178,51),(0,196,57)]),[.331,1.49,.562],'gold',n=5,r=6)
        g.line([(0,166,45),(0,181,54),(0,197,59.68),(0,207,61.66),(0,217.4,59.91)],
               [.33,.89,1.19,.673,.163],'gilt',n=5,r=8)



def crest(g):
    import locks
    root=(.091,.009,.041)
    coral=locks.silk(root,(.897,.179,.137),density=1.566)
    red=locks.silk(root,(.622,.093,.122),density=.919)
    shade=locks.silk((.058,.026,.067),(.546,.121,.137),density=.856)
    g.joint('Quiff',(0,165,11),'Head',tail=(21,119,-15))
    g.joint('Fringe',(14,146,-8),'Quiff',tail=(44,121,-39))
    g.joint('Mane',(0,183,-15),'Head',tail=(0,218,-32))
    with g.part('Crest','Head'):
        g.oval((0,179,5),(33.76,41.25,36.91),shade,n=20,r=12,power=.873,rot=rx(-.217))
        g.oval((0,197,-4),(29.67,34.41,26.8),shade,n=18,r=9,rot=rx(-.376))
        def top(t,p):
            if p.y>149:return bind('Head','Quiff',step(177,149,p.y))
            return bind('Quiff','Fringe',step(148,116,p.y))
        main=[
            ([(-17,182,32),(-29,159,34),(-26,140,21),(-16,130,16),(-12,117,6)],8.82),
            ([(-7,178,38),(-13,151,35),(-5,135,25),(8,125,18),(14,112,13)],10.6),
            ([(3,178,41),(6,151,38),(18,136,28),(31,119,10),(36,104,-3)],12.31),
            ([(9,171,38),(18,155,33),(36,147,24),(49,140,12),(57,128,-12)],10.7),
            ([(15,178,35),(25,163,32),(39,159,16),(50,163,-6),(65,160,-31)],9.22),
            ([(-24,178,32),(-31,164,27),(-33,153,22),(-32,135,16)],7.74),
            ([(-2,175,31),(1,151,30),(10,137,19),(25,126,-2),(33,112,-23)],10.14)]
        for j,(pts,w) in enumerate(main):
            locks.tuft(g,pts,w,coral if j in (0,2,4,6) else red,
                       part=.33-.16*(j%3),tilt=-.32+.049*j,wt=top,n=10,r=11)
            for d in (-1,1):
                brush=[V(pt)+V((w*.339*d,0,w*.569)) for pt in pts]
                brush[-1]+=V((4.83*d-3.1,-3.816*d+3.1,-4.314))
                locks.tuft(g,brush,w*.382,red if d==1 else coral,n=7,r=9,depth=.631,wt=top)
        # Each of the rear tufts bends off the skull and finishes with
        # a different curvature. Leave room for the collar and ear.
        for i,s in enumerate(SIDES):
            with g.part(scale=(s,1,1)):
                for j in range(9):
                    f=j/8
                    off=sin(j*8.342)
                    sway=1 if i else .687
                    tip=V(((39+17*sin(f*3.35)+7*off)*sway,128+109*f+4*off,
                           -37-24*sin(f*3.1)+8.7*off+7*step(.529,1,f)))
                    start=V((4+15*f,152+45*f,6-7*f))
                    pts=[start,V((14.24+9.4*f,143+49*f,-9)),
                         V((23+6.6*f,142+59*f,-23)),
                         tip.lerp(start,.26)+V((4,-9.6*f,2.1)),tip]
                    pts[2].y-=6.9*cos(f*3.36)
                    locks.tuft(g,pts,13.89-5.3*f,(coral,red,shade)[(i+j)%3],
                               up=(.831,.17,-.413),wt=top if j<=2 else
                               lambda t,p:bind('Head','Mane',step(.19,.872,t)),tilt=.184,n=8,r=10,depth=.551)
                    if j%2==0:
                        slender=[v+V((.61,1.9,-1.7)) for v in pts]
                        slender[-1]+=V((4.4,-7.46,4.3))
                        locks.tuft(g,slender,6.51,red if j%4 else coral,
                                   up=(.83,0,-.413),wt=top if j<=2 else 'Mane',
                                   n=6,r=8,depth=.711)
                side=g.joint('Lock'+str(i),(21,196,21),'Head',tail=(22,239,25))
                locks.tuft(g,[(21,174,14),(24,198,16),(23,223,21),(24,233,27),(21,254,26)],
                           5.94,coral,up=(.541,0,.849),tilt=.71,n=7,r=8,
                           wt=lambda t,p:bind('Head',side,step(194,228,p.y)))
                locks.tuft(g,[(24,191,9),(28,202,5),(30,214,3),(37,223,1)],
                           5.67,shade,n=6,r=6,wt=side)
                for j in range(4):
                    f=j/3
                    pts=[(24*f,142+11*f,-3),(13*f,137+14*f,-11),
                         (18*f,139+14*f,-22),(18*f+4,136+25*f,-34),(22*f+9,125+37*f,-47)]
                    locks.tuft(g,pts,9.43,red if j%2 else coral,n=7,r=8,wt=top,up=-D)
                for j in range(5):
                    f=j/4
                    locks.tuft(g,[(9+16*f,175,-14),(9*f,180+22*f,-36),
                                  (6+7*f,198+16*f,-32),(7+8*f,225+8*f,-21)],
                               8,red if j%2 else shade,n=6,r=6,up=-Z,
                               wt=lambda t,p:bind('Head','Mane',step(.1,.77,t)))



def cuirass(g):
    # A single loft for the chest plate. Press the planes into the
    # centre seam and roll the hem over the darker scale underlayer.
    tunic=Paint('wine','all',.936,1.139,1.16)
    mail=Paint('steel','portrait',.921,1.336,1.119)
    def waist(v,t,a):
        v.y+=3.72*cos(a*4+.086)*step(373,397,v.y)
        return v
    def breast(v,t,a):
        ripple=step(274,312,v.y)*step(349,318,v.y)*step(.281,.9,cos(a))
        v.z+=ripple*(5.17-11.21*exp(-(v.x/8.14)**2))
        v.y-=step(327,347,v.y)*(10.31*abs(sin(a))+6.54*cos(5.34*a))
        return v
    wt=gradient(1,(322,'Chest'),(355,'Spine'),(368,'Spine'),(409,'Pelvis'))
    with g.part('Tunic',wt):
        g.loft([(251,24,24,2),(263,48,29,3),(276,56,35,3.8),(289,52,36,6),
                (314,48,45,11),(338,43,38,7),(355,40,34,6),(367,40,33,5),
                (378,43,34,4),(386,46,36,4),(405,55,42,4),
                (422,61,44,2),(439,66,47,0),(455,61,41,-2),(474,43,29,1)],
               tunic,26,power=.91,warp=waist)
        for s in SIDES:
            g.line(sx(s,[(23,340,43),(20,352,39),(19,367,36),(22,391,37),(34,409,32)]),
                   [.914,1.66,1.64,.693],'bronze',n=5,r=6)
        for d in SIDES:
            for j in range(5):
                m=3 if j%2==0 else 4
                for index in range(m):
                    x=(index-.5*(m-1))*10.74
                    z=5+(36.13-2.27*abs(j-2)*.379-2.94*(x/16)**2)*d
                    y=344+10.36*j
                    plumage.guard(g,[(x,y-6,z),(x,y+3,z+1.301*d),(x,y+10,z+.91*d)],
                                  6.37,mail if d==1 else 'onyx',wt,r=4)
    with g.part('Falcon','Chest'):
        g.loft([(261,34,30,4),(270,44,38,6),(279,49,42,8),(286,52,45,10),
                (294,53,49,11),(301,54,51,13),(310,54,52,13),(320,52,48,12),
                (327,49,44,11),(334,47,39,9),(342,46,37,8),(347,43,33,7)],
               mail,32,power=.891,warp=breast)
        for s in SIDES:
            g.line(sx(s,[(0,308,61),(9,297,64),(21,289,58),(33,283,48),(43,275,32),
                         (52,272,18)]),[3.483,5.6,4.1,3.89,2.13],'brass',n=7,r=10)
            g.line(sx(s,[(0,311,65),(9,302,67),(21,293,62),(34,287,50),
                         (44,280,35)]),[1.21,1.01,1.44,.633],'gold',n=5,r=7)
            g.line(sx(s,[(0,347,45),(8,336,50),(20,333,52),(34,338,41),
                         (38,338,28),(45,334,0),(38,338,-19),(21,329,-27),(0,328,-34)]),
                   [2.77,3.284,2.816,1.87,2.166,1.388],'brass',n=6)
            g.line(sx(s,[(3,322,60),(11,327,60),(20,329,56),(34,324,52),(46,311,39)]),
                   [1.32,1.61,.978,.576],'bronze',n=5,r=6)
        g.sweep([(0,302,63),(0,311,63),(0,323,59),(0,333,53),(0,349,45)],
                [2.9,6.31,4.19,7.23,.37],'brass',[1.74,2.67,1.47,.34],n=6,r=8,smooth=False)
        g.jewel((0,329,58),5.41,'ruby',normal=(0,.42,1),n=5)
        g.jewel((0,272,53),4.63,'brass',normal=(0,-.214,1),n=6)


def skirt(g):
    # Bodice comes to a single point, with side flaps riding the thighs.
    # Give the rear its own hinge so the supporting rectrices can fan.
    def belt(v,t,a):
        return v+D*(12*sin(a*.5)**4+21.41*max(0,cos(a))**4)
    with g.part('Girdle','Pelvis'):
        g.loft([(373,49,38,2),(376,52,41,2),(388,56,44,1),
                (392,56,44,0),(395,53,41,0)],Paint('brass','all',.924,1.263,1.18),26,warp=belt)
        for y,w,d,z in [(376,52,41,2),(391,56,44,1)]:
            g.ring((0,y,z),(w,d),1.566,'brass',n=24,
                   warp=lambda v,t,u:belt(v,0,t*tau))
        g.jewel((0,405,47),10.57,'brass',n=4)
    g.joint('Pendant',(0,406,38),'Pelvis',tail=(0,511,61))
    g.joint('Mantlet',(0,391,-28),'Pelvis',tail=(0,500,-70))
    with g.part('Aegis'):
        for i,s in enumerate(SIDES):
            side='Thigh'+str(i)
            def flank(t,p):
                return bind('Pelvis',side,step(398,437,p.y))
            cloth=Paint('wine','all',.934,1.072,1.158)
            drape(g,[(391,53,39,0),(419,66,48,0),(449,73,55,0),(480,81,62,0),
                     (511,82,67,0)],s*.303,s*(pi-.24),cloth,wt=flank,n=18,r=9,depth=1.89,
                  thickness=2.49,hem=lambda k,a:-14.8*abs(cos(a))+9.61*abs(sin(a)),
                  trim=('brass',1.734),edge=('bronze',1.18))
            for j in reversed(range(3)):
                y=382+24.14*j
                w=54+7.13*j
                arc=drape(g,[(y,w,41+j*5.,-1),(y+11,w+7,49+j*5.7,-2),
                             (y+25,w+14,55+j*6.4,-2),(y+39,w+17,57+j*6.4,-2)],
                          s*.663,s*2.664,Paint('steel','all',.916,1.126,1.192),
                          wt=flank,n=12,r=5,depth=.436,thickness=3.71,
                          hem=lambda k,a:19.2*(1-abs(k-.5)*2),trim=('brass',1.897),
                          edge=('brass',1.416),fitted=True)
                g.line([arc(t,k,-.219) for t,k in
                        [(.681,.19),(.581,.146),(.524,.18),(.631,.221),(.824,.256),(.963,.368)]],
                       [.35,.96,1.245,.77,.186],'gold',n=5,wt=flank)
        for d,bone in ((1,'Pendant'),(-1,'Mantlet')):
            def attach(t,p):
                return bind('Pelvis',bone,step(395,427,p.y))
            q=0 if d>0 else pi
            drape(g,[(390,57,43,3),(410,64,52,2),(441,69,63,3*d),
                     (473,71,68,4*d),(492,76,72,5*d)],
                  q-.357,q+.357,Paint('steel','fb',.954,1.297,1.044),wt=attach,
                  n=10,r=8,depth=.561,thickness=4.,hem=lambda k,a:29.27*(1-abs(k-.5)*2),
                  edge=('brass',1.57),trim=('brass',2.21))



def sleeves(g):
    mail=Paint('basalt','fb',.954,.916,1.116)
    steel=Paint('steel','fb',.891,1.192,1.129)
    gold=Paint('brass','fb',.832,1.424,1.18,filter=aurum)
    for i,s in enumerate(SIDES):
        k=str(i)
        names=arms(g,i,(24,261,1),(57,282,-2),(139,299,-5),(207,299,2),(229,301,3))
        wt=rolling_arm(g,i,names)
        with g.part('Sleeves',wt):
            g.sweep(sx(s,[(37,279,0),(54,280,-2),(69,284,-3),(88,288,-3),
                          (112,296,-4),(128,298,-3),(139,299,-5),(148,299,-3),
                          (165,299,0),(184,298,1),(202,299,2),(213,300,3)]),
                    [16,24,24,21,15,14,13,16,15,12,10,9],mail,
                    [23,27,26,23,17,15,16,17,17,12,11,10],n=12,r=19)
            for x,y,z,d in ((77,286,-3,23.5),(87,289,-3,22.17),(139,299,-5,16.726)):
                g.ring((s*x,y,z),(d,d+1.6),(1.484,1.731),'bronze' if x==77 else 'brass',
                       normal=(s,.16,0),n=12,k=5,wt=names[1] if x<140 else names[2])
        with g.part('FlightMail',names[0]):
            g.oval((s*61,273,-3),(31.74,24,32.2),steel,12,7)
            g.sweep(sx(s,[(33,263,1),(44,259,1),(59,260,0),(74,266,0),(93,275,0)]),
                    [17,21,22,18,8],gold,[29,35,34,32,28],n=12,r=8,power=.826)
            for j in range(2):
                count=8 if not j else 7
                for m in range(count):
                    a=-1.52+3.073*(m+.528*j)/(count-1+j)
                    z=sin(a)
                    d=cos(a)
                    src=V((s*(38+4*j),263-(15+j*3)*d,31*z))
                    tip=V((s*(96+16*d-21*j),278-(14+16*j)*d,34*z))
                    mid=src.lerp(tip,.571)+V((0,-6.11*d,4.35*z))
                    g.sweep([src,mid,tip],[4.19,7.23,8.57,6.11,.149],
                            gold if m%3==0 else 'brass',[1.21,3.951,3.18,.233],r=6,n=6,
                            up=(0,-d,z),shape=lambda x,z,t,a:(x,z*(1-.559*abs(x))-.235*x*x))
            g.line(sx(s,[(34,279,29),(30,251,25),(32,236,4),(32,244,-21),(35,263,-34)]),
                   [2.4,4.36,3.361,2.77,1.43],'brass',n=6,r=8)
            g.jewel((s*43,270,34),8.36,'brass',(s*.11,-.16,1),n=8)
        with g.part('Bracers',names[2]):
            g.sweep(sx(s,[(141,297,-3),(147,296,-2),(154,295,-1),(179,294,1),
                          (197,296,2),(206,297,2)]),
                    [14,19,18.41,15,11.86,12.17],steel,[14,19,19.87,17,13.43,12.71],
                    n=12,r=9,power=.891)
            for x,y,d in ((145,297,19.1),(201,297,12.91)):
                g.ring((x*s,y,-2 if x<150 else 1),d,1.973,'brass',normal=X,n=12,k=5)
            g.line(sx(s,[(143,310,13),(148,290,18),(153,278,12),(170,272,4),
                         (186,281,0),(211,291,2)]),[3.17,4.68,6.33,1.77,.43],gold,n=6,r=9)
            g.line(sx(s,[(152,291,17),(162,285,15),(179,288,16),(193,294,13),
                         (202,296,12)]),[.673,1.44,1.17,.423],'gold',n=5,r=6)
        hand(g,i,68,31,20,Paint('slate','fb',.716,.84),'leather',nail='onyx',claws=.691)
        with g.part('Hands',names[3]):
            g.oval((222*s,293,2),(15.81,6.12,15.77),steel,n=9,r=4,power=.722)
            g.line(sx(s,[(235,298,14),(230,289,12),(225,287,3),(230,290,-11),(234,299,-12)]),
                   [1.01,1.364,1.647,1.016],'brass',n=5)
    # The four bare fingertips and dark nails emerge from open gloves.
    for strip in g.groups['Hands']:
        if strip.paint=='leather' and abs(strip.points[:,:,0]).max()>245:
            strip.paint=Paint('skin','fb',.829,1.072,.924,filter=skin)


def talons(g):
    mail=Paint('basalt','all',.936,1.173,1.183,filter=lacquer)
    bronze=Paint('bronze','all',.814,1.346,1.362)
    scales=Paint('steel','all',.771,1.267,.994,filter=lacquer)
    for i,s in enumerate(SIDES):
        k=str(i)
        a,b,c=legs(g,i,(31,426,0),(49,563,12),(64,694,0),(76,735,58))
        with g.part(scale=(s,1,1)):
            wt=gradient(1,(414,'Pelvis'),(458,a),(548,a),(579,b),(681,b),(710,c))
            with g.part('Haunches',wt):
                g.loft([(408,19,21,-4,30),(432,31,34,0,31),
                        (463,34,41,3,33),(486,31,40,6,36),
                        (513,27,36,7,41),(534,24,29,9,44),
                        (554,20,23,11,48),(567,18,22,12,49),
                        (580,17,21,5,50),(603,19,21,-6,53),(619,11,13,-8,55)],
                       mail,14,power=.922)
                g.loft([(580,14,16,5,50),(596,19,22,-3,52),
                        (613,20,23,-8,54),(631,17,18,-10,56),(648,13,16,-7,59),
                        (672,10,12,-4,61),(688,11,12,-3,62),(702,13,14,0,64),
                        (715,12,12,1,65),(728,10,15,4,65),(735,8,11,5,65)],
                       bronze,12,warp=lambda v,t,x:v+D*(6*step(621,587,v.y)*cos(3*x)))
            with g.part('Scutes',b):
                def greave(v,t,x):
                    return v+D*(6.61*cos(x)**2)
                for j in range(12):
                    t=j/11
                    y=584+t*108
                    x=50+13*t
                    z=lerpkeys([22.,15.,12.,8.1,7.6,8.7,11.6],t)
                    r=11.17-3.757*t+1.184*sin(t*tau)
                    g.loft([(y,r*.895,4.6,z-6,x),(y+5,r+1.6,6.11,z-4.9,x),
                            (y+10,r+.31,6.076,z-4.3,x),(y+13,r-1,4.17,z-3.68,x)],
                           scales if j%3 else 'slate',8,power=.616,warp=greave,
                           wt=bind(b,c,step(677,711,y)))
                g.line([(71,588,-.4),(74,603,-6),(74.2,619,-8),
                        (71,655,-5),(73,680,-3),(77,700,1)],
                       [1.32,2.1,1.43,1.17,.77],'brass',n=5,r=9)
                g.sweep([(63,675,-9),(63,686,-13),(64,690,-20),(64,698,-23)],
                        [2.717,5.32,3.83,.21],bronze,n=7,r=6)
                for j in range(3):
                    g.jewel((73.41,601+j*11,-2-j*2.7),4.99-j*.66,'bronze',X,n=6,rim='brass')
            # Digit I faces behind. The other toes open before a dive and
            # close in two stages as the foot trails on the upstroke.
            with g.part('Raptors',c):
                g.oval((65,720,6),(15,17,19),bronze,n=10,r=6)
                for j,(end,tip) in enumerate((
                        ((53,734,43),(48,751,55)),((77,735,59),(83,753,75)),
                        ((97,730,31),(111,745,40)),((51,722,-29),(43,735,-47)))):
                    d=(V(end)-V((65,720,4)))
                    d.y=0
                    f=d.normalized()
                    start=V((65,714,3))+f*4
                    pad=V(end)
                    centre=start.lerp(pad,.47)+D*4.77
                    t0=g.joint(f'Toe{i}_{j}',start,c,tail=centre)
                    t1=g.joint(t0+'End',centre,t0,tail=tip)
                    points=[start-D*5,centre,pad-D*1.6,pad+f*3]
                    g.sweep(points,[7,9.78,8.29,6.86,7.91,7.11,4.8],bronze,
                            [10,9,7,6.73,7.34,6.8,5.81],n=8,r=9,up=-D,
                            wt=lambda t,p:chain([c,t0,t1,t1],t))
                    for m in range(5):
                        w=.101+m*.148
                        p=path(points,w)-D*(6.4+.11*m)
                        g.oval(p,(7.18-m*.42,3.74,5.2),scales if m%2 else 'slate',7,4,
                               rot=ry(atan2(f.x,f.z)),power=.84,wt=chain([c,t0,t1,t1],w))
                    g.sweep([pad-D*2,pad+f*6-D*3,V(tip)-D*8-f*2.267,V(tip)],
                            [4.1,5.79,4.88,3.99,2.251,.13],'onyx',
                            [4.92,6.9,6.14,4.86,2.996,.149],n=7,r=8,up=-D,power=.857,wt=t1)
                    g.line([pad-D*7,pad+f*6-D*8.46,V(tip)-D*12-f*1.938,V(tip)-D*5],
                           [.317,.77,.491,.137],'ash',wt=t1,n=4,r=5)
                    if j==1:g.socket('Claw'+k,tip,t1)


def pinion(split=1.22,light=1.,density=.97):
    # The dark tip cuts diagonally across the barbules on each side.
    # A thin shadow along the leading edge separates neighbouring vanes.
    def pigments(p,n,u,v,c):
        ridge=np.abs(np.sin(u*tau))
        along=1.-v+.158*ridge
        flecks=.048*np.sin(240*along+.531*np.sin(ridge*16))+.037*np.sin(127*along)
        brightness=np.clip(.76+c[:,:,0]*.643+flecks,.616,1.269)
        b=np.clip((v-split-.101*ridge)*7.91,0.,1.)
        w=(.647+.341*np.sin(v*2.39))*(1.-.392*ridge**3)*brightness*light
        red=np.array([.667,.105,.147])
        velvet=np.array([.222,.096,.172])
        shade=red+(velvet-red)*b[...,None]
        stem=np.clip((.09-ridge)*22,0.,1.)*np.clip((.963-v)*13,0,1)
        w*=1.116-.547*stem
        return shade*w[...,None]
    return Paint('hair','fb',.966,density,1.038,filter=pigments,detail=1.4)


def fan(g):
    g.joint('Rudder',(0,424,-36),'Pelvis',tail=(0,512,-87))
    g.joint('Fan',(0,512,-87),'Rudder',tail=(0,662,-139))
    for i,s in enumerate(SIDES):
        g.joint('Fan'+str(i),(s*26,469,-55),'Rudder',tail=(s*94,636,-116))
    g.socket('Flare',(0,678,-142),'Fan')
    with g.part('Train','Rudder'):
        g.sweep([(0,414,-24),(0,438,-44),(0,463,-57),(0,485,-65)],
                [21,38,43,38],pinion(1.2,.558),[9,15,20,7],n=12,r=7,
                wt=lambda t,p:bind('Pelvis','Rudder',step(.041,.61,t)))
        for j in sorted(range(-7,8),key=abs,reverse=True):
            i=abs(j)
            s=-1 if j<0 else 1
            r=i/7
            x,y,z=[(0,679,-144),(14.6,651,-149),(30,648,-134),(51,641,-128),
                   (75,632,-113),(97,631,-99),(125,602,-96),(132,553,-78)][i]
            end=V((x*s,y,z))
            stem=V((43*r*s,439-8*r,-44+5*r))
            q=stem.lerp(end,.53)+V((s*r*-2,-8,-18+6*r))
            side='Fan'+('0' if s<0 else '1')
            joint='Fan' if i<=2 else side
            def wt(t,p):return bind('Rudder',joint,step(462,551,p.y))
            plumage.flight(g,[stem,q,end],15.76-2.37*r,pinion(.706+.019*i,.924+.036*cos(j),.863),
                           wt,notch=.43,quill='wine',rich=i!=1,twist=.216*s)
            if j%2==0:
                v=stem.lerp(q,.8)+V((s*r*7,16,-14.83))
                plumage.guard(g,[stem-Z*5,stem.lerp(v,.51)-Z*12,v],
                              16.61,pinion(.41,.653,.811),wt,rank=1.21,r=7)


def wings(g):
    # An outboard spar pitches independently of the beat. Four primary
    # joints can narrow the silhouette without collapsing the whole fan.
    ends=[(308,41,12.76),(357,52,16.33),(371,89,20.56),(365,133,20.61),
          (349,172,18.86),(328,207,18.2),(304,235,17.22),(281,255,16.17),
          (257,273,16.41),(236,292,16.53),(218,310,16.37),(204,321,15.92),
          (189,337,15.77),(173,348,15.23),(156,364,15.37),(138,376,15.63),
          (117,382,14.793),(96,382,13.61),(78,378,13.26),(62,366,12.03),
          (51,354,11.86)]
    front=[V(x) for x in [(157,144,-127),(134,172,-119),(114,210,-98),
                          (89,238,-81),(59,256,-60),(29,264,-38)]]
    tips=[V((x,y,-68-.349*x-21*cos(.124*j)+8.228*sin(.483*j))) for j,(x,y,_) in enumerate(ends)]
    def panel(t,f):
        a,b=path(front,t),path(tips,t)
        loft=V((10.24*sin(t*pi),6.12*cos(t*pi),-12.31*sin(t*pi)+4.41))
        return path([a,a.lerp(b,.519)+loft,b],f)
    for i,s in enumerate(SIDES):
        k=str(i)
        with g.part(scale=(s,1,1)):
            a=g.joint('Scapula'+k,(28,268,-29),'Chest',tail=(96,232,-86))
            b=g.joint('Carpal'+k,(96,232,-86),a,tail=(143,163,-119))
            c=g.joint('Pinion'+k,(143,163,-119),b,tail=(244,104,-182))
            fingers=[]
            indices=[.036,.204,.387,.567,.761,.935]
            for j,t in enumerate(indices):
                stem=c if j<2 else b if j<4 else a
                base=panel(t,.218)
                fingers.append(g.joint('Flight'+k+'_'+str(j),base,stem,tail=panel(t,1.)))
            g.socket('Wing'+k,tips[0],fingers[0])
            g.socket('Fringe'+k,tips[3],fingers[1])
            g.socket('Alula'+k,(174,118,-137),c)
            def flight(t):return chain(fingers,t)
            def spar(t):return chain([c,b,a],t)
            with g.part('Spars',lambda t,_:spar(1-t)):
                g.sweep(list(reversed(front)),[19,23,21,17,14,2.77],pinion(1.12,.796,.783),
                        [18,25,20,15,11.48,2],r=14,n=12)
                g.sweep([(18,297,-27),(37,283,-43),(60,267,-57),(86,243,-76),(113,223,-94)],
                        [8.44,26.83,29.91,19.737,4.173],pinion(1.12,.611,.738),
                        [12.42,22.17,21.03,16.14,7.44],n=12,r=9,wt=a)
                for j in range(3):
                    root=front[j]+V((-6,15,4))
                    end=V(((174,151,134)[j],119+14.7*j,-137+9.1*j))
                    mid=root.lerp(end,.719)+V((-5,-2,7))
                    plumage.guard(g,[root,mid,end],8.177-1.*j,pinion(.756,.773),spar(.21*j),
                                  r=7,n=8,rank=1.526)
            with g.part('Remiges',c):
                for j in range(len(ends)):
                    t=j/(len(ends)-1)
                    split=.706+.054*cos(j*.916)-.084*t
                    ink=pinion(split,.962-.269*t+.05*sin(2.824*j),.963-.17*t)
                    curve=[panel(t,x) for x in (0,.219,.46,.732,1)]
                    for v in curve:v.z+=.91*(j%3)
                    for u,l in enumerate((0,.6,.87,.7,0)):
                        curve[u]+=V((2.26,3.719,7.7))*l
                    plumage.flight(g,curve,ends[j][2],ink,flight(t),notch=.56+.282*cos(j),
                                   quill='wine',rich=j<13,twist=.366-.349*t)
            # Semiplumes are fuller under the primaries. Stagger the
            # outboard rows on both faces, then cap the leading edges.
            with g.part('Coverts'):
                for direction in (1,-1):
                    for layer,total in enumerate((21,16,13)):
                        for j in range(total):
                            t=(j+.316+.176*layer)/total
                            tip=[.511,.37,.229][layer]+.171*t+.036*sin(2.73*t)
                            start=.032+.014*layer
                            offset=4.46+3.46*layer
                            p=panel(t,start)+Z*direction*(9.6+offset)
                            mid=panel(t,blend(start,tip,.613))+Z*direction*(6.71+offset)
                            tail=panel(min(.999,t+.031*t),tip+.021*sin(11*t+layer))+Z*direction*(3.92+offset)
                            if direction>0:
                                mid.z+=5.76
                                tail.z+=4.71
                            w=[11.89,12.03,11.35][layer]*(1-.187*t)
                            ink=pinion([.572,.704,1.12][layer],.792+.116*layer-.219*t+.033*cos(j),.614)
                            plumage.guard(g,[p,mid,tail],w,ink,flight(t) if layer<2 else spar(t),
                                          twist=.237*sin(j+layer),r=5,rank=1.281)
                    for j in range(16):
                        t=.0611*j+.044
                        v=path(front,t)
                        z=direction*(13.67+13.14*step(.14,.719,t))
                        stem=v+V((-7,-3.36,z))
                        end=panel(t,.216+.063*t)+Z*z*.773
                        plumage.guard(g,[stem,stem.lerp(end,.533)+Z*direction*4.86,end],
                                      9.543,pinion(.673,.947+.114*sin(j),.644),spar(t),
                                      twist=.219*sin(7.85*t),r=5,rank=1.41)


                    for j in range(13):
                        t=.057+.078*j
                        p=path(front,t)
                        z=direction*(12.7+18.19*step(.14,.68,t))
                        stem=p+V((-11.623,-7.2,z*.647))
                        tip=panel(clamp(t+.03),.131+t*.02)+Z*z*.966
                        mid=stem.lerp(tip,.517)+Z*direction*6.86
                        plumage.guard(g,[stem,mid,tip],8.36,pinion(.692,.914+.039*sin(j),.603),
                                      spar(t),twist=-.24*sin(t*8.116),r=5,rank=1.39)


                # Roll a narrow row over the leading edge. From the
                # elevated arena camera this line joins the two faces.
                for j in range(19):
                    t=.069+.928*j/18
                    a0=path(front,t)
                    b0=path(front,max(.0,t-.198))
                    length=17.11+8.66*sin(t*pi)
                    normal=V((-.674,-.764,.231))
                    stem=a0+normal*length*.668
                    tip=b0+normal*(length*.964)-Z*(8.61+2.3*sin(j))
                    mid=stem.lerp(tip,.577)+normal*9.74-Z*3.1
                    g.sweep([stem,mid,tip],[4.3,9.3,11.38,8.33,4.4,.15],
                            pinion(.793,.961+.087*sin(j*.92),.641),
                            [3.71,6.99,6.2,5.041,.19],n=7,r=6,up=normal,
                            wt=spar(t),shape=lambda x,z,t,a:(x,z*(1-.38*abs(x))-.37*x*x))


def perform(p,t,clip):
    # Flight is phased from the sternum to the outermost vane. On the
    # downstroke the body is still dropping until the wings cup the air.
    a=tau*t
    idle=clip=='Idle'
    arrival=clip=='Arrive'
    dive=clip=='Dive'
    sing=clip=='Fan'
    fall=float(clip=='Fall')*step(.028,.956,t)
    spring=arrival*step(.476,.043,t)
    brake=arrival*pulse(t,.129,.428,.895)
    draw=(dive or sing)*pulse(t,.031,.272,.469)
    catch=dive*pulse(t,.112,.363,.522)
    throw=dive*pulse(t,.287,.516,.882)
    glide=dive*step(.355,.541,t)*step(.855,.696,t)
    pull=dive*pulse(t,.642,.811,.984)
    kick=dive*step(.393,.55,t)*step(.878,.703,t)
    swell=sing*pulse(t,.212,.419,.611)
    cry=sing*pulse(t,.359,.51,.698)
    arc=sing*pulse(t,.452,.682,.982)
    turn=idle*sin(a+.416)
    beat=3*a-.079*sin(3*a)+.139*sin(a)
    up=sin(beat)*idle
    flutter=sin(beat-1.09)*idle
    heave=cos(beat-.614)*idle
    hold=sin(a)*.37+turn*.47
    lift=.324-.058*heave-.024*up+.047*turn+.136*spring-.157*brake
    lift+=.223*catch-.207*throw-.043*glide+.099*pull+.171*swell-.093*arc-.271*fall
    lean=8.67+2.67*up-7.718*draw-7.63*catch-3.71*swell-19.48*kick
    lean+=4.4*spring+2.118*brake+6.46*cry-6.47*pull+13.22*fall
    twist=6.112*turn-12*draw+13*throw+3.16*arc-2.7*spring
    p.set('Pelvis',lean,twist,1.4*hold-6*draw+9.261*glide+11*fall,
          p=(.033*turn+.022*hold,lift,.026*hold-.09*draw+.223*glide+.043*cry-.111*spring))
    p.set('Spine',-4.13+1.41*heave+9.31*draw-6.36*swell+12*cry+25.67*glide+16.33*fall,
          -4.11*turn+8*catch-4*glide,1.63*hold-4.93*glide-6.33*fall)
    p.set('Chest',2.24-2.53*up+3.4*spring+2.31*brake-9*swell+4.41*cry+11*glide-6*pull,
          3.26+3.74*hold+7.61*draw-7.49*glide+3*fall,2.38*heave-3.1*hold+6.38*cry)
    p.set('Neck',-4.721+1.79*up-4.34*heave-1.95*draw-5.67*cry-9.17*glide+4.22*fall,
          -3.72-3.6*turn,2.82-3.51*hold+3.17*draw-7.6*cry)
    p.set('Head',2.1+3.89*turn+2.24*heave+5.33*spring+10.54*draw-11.4*catch
          -12.06*swell-5.41*glide+14.76*fall,8.64*hold-2.8*up-7*catch-7.68*glide,
          3.97*hold-1.31*flutter+5.6*draw+9*fall)
    blink(p,fall+draw*.427+cry*.821+idle*(pulse(t,.317,.338,.37)+pulse(t,.789,.807,.843)),3.8)
    p.set('Lip',3.1+16.52*cry+5.33*catch+3.1*glide+2.42*heave,
          p=(0,-.013*cry-.0031*catch,0))
    p.set('Quiff',-.47+2.8*heave-2.8*swell-5.71*throw-5.7*cry+7.11*pull,2.3*turn)
    p.set('Fringe',5.31*flutter-6.6*glide-3.97*arc,2.74*hold+2.411*heave,-4.1*up)
    p.set('Mane',4.41+4.17*flutter+7.1*throw+10*glide+6.1*cry-3.63*pull,-5.7*turn)
    p.set('Pendant',-32.01+5.33*heave-9.7*draw-23.7*kick+15*fall-11*brake-8.76*arc,
          -.077*twist,-3.1+2.3*flutter)
    p.set('Mantlet',12.23-3.6*up+44*glide+4.3*cry+5*arc,-.086*twist,2.6*turn)
    p.set('Rudder',19.71-4.47*heave+15.3*draw+32.78*glide+9.4*kick+7.41*brake
          +7.361*arc-10.31*fall,1.26*flutter-.351*twist,-4*turn-8*glide-8*fall)
    p.set('Fan',4.46+4.4*flutter+4.2*draw+8.77*throw+13.617*pull+6.4*cry,-5.4*hold,-3.44*turn)
    for i,s in enumerate(SIDES):
        k=str(i)
        p.set('Brow'+k,p=(0,(.0014*turn-.0031*draw+.0016*cry),0))
        p.set('Lock'+k,5.86*flutter+2.676*s*turn+6.713*glide+3.14*cry,0,s*(4.88+1.65*heave))
        p.set('Fan'+k,3.8+3.71*flutter+6.794*pull+8.09*glide,-s*(4.2*turn-3.61*glide),
              s*(2.61+2.113*heave+6.88*pull-9.17*glide+7.63*cry))
        # The ankle extends on every upstroke. Relaxing at a slightly
        # different time on the left keeps the feet off a mirrored path.
        thigh=-18.2-s*14.77+5.1*heave-4.71*s*turn+6.4*swell-9.72*draw-12.14*brake
        thigh+=5.4*catch-(27.71+3.51*s)*kick+4.6*pull-4*arc+8.6*fall
        shin=37.41+4.78*s-5.92*flutter-4.349*heave+6*brake+9.21*draw+8.3*swell
        shin+=4.86*catch-25.93*kick+12.47*pull-9.17*fall
        p.set('Thigh'+k,thigh,s*(3.74+4.21*kick),s*(3.17+2.3*brake+3.91*kick))
        p.set('Shin'+k,shin,1.1*s,-s*3.1)
        p.set('Foot'+k,15.7-2.66*s+4.496*up-7.2*draw-9.51*kick+11.7*pull-9*fall,2*s)
        for j in range(4):
            curl=13.7+4*sin(beat-1.62-j*.316)*idle+1.83*cos(j*1.96+s)
            curl+=11*draw-21*kick-11.46*brake+17*pull+9*arc+13*fall
            d=-.91 if j==3 else 1.
            spread=(1-j)*(1.81+4.3*kick+4.68*brake-.17*curl)
            p.set(f'Toe{i}_{j}',d*curl,-s*spread,s*d*(j-1)*curl*.396)
            p.set(f'Toe{i}_{j}End',d*curl*1.492,0,s*d*(j-1)*curl*.584)
        p.set('Clav'+k,1.54*up,s*(4*draw-4*cry),s*(-2.3+3.4*up+4.5*swell+4.7*pull))
        w=V((.587+.082*flutter-.107*s*hold,-.422-.127*up+.179*s+.076*turn,
             .418+.082*heave+.137*s))
        w=w.lerp(V((.484,-.672,.328)),spring)
        w=w.lerp(V((.889,.123+.172*s,.343)),brake)
        w=w.lerp(V((-.097,.173*s-.236,.683)),draw)
        w=w.lerp(V((.49,.337*s+.186,.741)),catch)
        w=w.lerp(V((.832,-.232-.193*s,-.157-.12*s)),throw)
        w=w.lerp(V((.667-.071*s,-.303-.218*s,-.194-.239*s)),glide*.89)
        w=w.lerp(V((.839,.379-.16*s,.176)),pull)
        w=w.lerp(V((.326,.714+.097*s,.524)),swell)
        w=w.lerp(V((.189,.081*s+.083,.926)),cry)
        w=w.lerp(V((.913,-.211,.159)),arc)
        w=w.lerp(V((.614,-.736,.257)),fall)
        twist_arm=-28.7+12.41*s+9.81*heave-18.2*draw+6.4*kick-10*pull+21.4*cry
        pole=V((.751,-.683,-.566-.161*s))
        if dive:
            pole=pole.lerp(V((.127,-.98,-.718)),step(.23,.419,t)*step(.881,.684,t))
        p.arm(i,w,pole,twist_arm,(1.6*hold,-8.332+19*cry+14*swell+6*catch,-7.1+10.7*up+24*cry+12.6*pull+15.36*glide))
        p.grip(i,clamp(.369+.084*heave-.093*s*idle+.197*draw-.163*catch+.221*glide-.285*cry+.34*fall),
               7.61+3.9*swell+4.06*cry+4.77*pull-3.6*draw)
        def flap(phase):
            x=beat-phase+.073*s
            return (.884*sin(x)+.169*sin(2*x-.7))*idle
        p.set('Scapula'+k,-4.3+6.17*heave+6.3*draw-4.86*catch-12*swell+6.317*glide,
              s*(4.11+3.51*turn+6.77*flutter+19*spring-10*brake+6.82*draw
                 +11.23*glide+4.63*swell-5.74*cry+13.87*fall),
              s*(-12.41+18.11*flap(0)+2.7*s*turn-27.41*spring+12*brake-11*draw+23.4*catch
                 -27.731*glide+6.8*pull+13.19*swell-5*cry-19*arc-35.3*fall))
        p.set('Carpal'+k,2.13+5.62*flutter+4.7*catch-6*cry,
              s*(2.1+4.46*flap(.91)+7.3*spring-7*brake+16.21*glide+3.1*swell-6*arc-5*pull),
              s*(-1.74+8.97*flap(.539)-11.3*spring+8.16*catch-11.4*glide+12.4*pull
                 +3.8*swell-12.47*cry+7.97*arc-19.68*fall))
        p.set('Pinion'+k,3.1+6.871*heave+3.1*pull,
              s*(2.8+7.118*flap(.59)+8.61*glide+3.89*cry-6.83*pull),
              s*(-1.22+8.516*flap(.814)-5.6*spring-7.7*glide-2.6*pull-6*arc-10.57*fall))
        for j in range(6):
            r=j/5
            v=flap(1.235-.419*r)
            close=(1-r)*glide-r*pull
            p.set('Flight'+k+'_'+str(j),4.817*v-3.14*arc+2.63*close,
                  s*(2.47*v+4.2*close+2.61*swell),
                  s*(6.78*v-7.46*close+4.81*r*fall-4.531*r*brake-3.129*r*cry))


def make():
    g=base()
    face(g)
    masque(g)
    crest(g)
    cuirass(g)
    sleeves(g)
    talons(g)
    skirt(g)
    fan(g)
    wings(g)
    for name,length in (('Idle',2.53),('Arrive',.78),('Dive',1.47),('Fan',1.72),('Fall',.61)):
        g.clips[name]=length,lambda p,t,name=name:perform(p,t,name)
    return g
