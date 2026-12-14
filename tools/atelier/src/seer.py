"""The Funerary Oracle. Incised ivory and gilt over a bruised indigo habit."""
from forms import *
from anatomy import *
from animation import pulse,value,q

def indigo(p,n,u,v,c):
    return np.minimum(c,np.array([.349,.277,.541]))*np.array([.89,.907,1.048])

cloth=Paint('indigo','portrait',.931,1.08,1.054,filter=indigo)
silk=Paint('velvet','fb',.922,1.109,1.061)


def veil(g):
    g.joint('Veil',(0,77,0),'Head',tail=(0,140,0))
    with g.part('Cowl','Head'):
        # Back of the skull, dark inset and a pointed hood, open below
        # the circlet. A separate midnight lining runs down to the chin.
        g.loft([(22,1.08,1.05,-14),(26,4.27,5.22,-12),(33,8,11,-7),
                (43,14.4,17.4,.336),(53,19.73,24.38,8),(60,24,30.4,12.4),
                (70,28.83,33.42,15.1),(84,29.3,25.9,10),(111,32.51,25.6,4),
                (131,39,28,2),(144,29.34,26,4),(150,18.3,15,2)],
               Paint('indigo','all',.959,1.14,.899,filter=indigo),n=25,warp=lambda p,t,a:p+V((sin(3*a),0,cos(5*a)))*sin(pi*t))
        g.loft([(62,17,22,18),(83,27.8,25,17),(114,28.2,22,17),
                (132,29.9,23,13),(145,26,21,11),(157,24,20,9)],'void',n=20)
        profile=[(64,27,34,14),(74,30,36.73,13),(94,34,37,11),(116,39,37,8),
                 (130,42.23,38,7),(138,38.04,38,7),(145,31,34,8),(152,22,31,9)]
        wt=gradient(1,(104,'Head'),(136,'Veil'))
        def drape_edge(p,t,k,a):
            p.y+=t*t*(5.2*cos(a)-4.5*sin(a)**2)
            p.z+=4*t*t
            return p
        gap=[.118,.609,.751,.817,.768,.621,.119]
        def frame(name,p,u,v):
            x,y,z=p.transpose(2,0,1)
            if name=='front':
                radius=np.interp(y,[60,92,115,130,148],[25.5,26,28,32,14])
                u=305+np.sign(x)*np.maximum(abs(x),radius)
            return u,v
        border=drape(g,profile,gap,lambda t:tau-lerpkeys(gap,t),
                     Paint('indigo','all',.92,1.423,.921,sample=frame,filter=indigo),
                     wt=wt,n=42,r=19,depth=[1.57,2.1,3.04,3.41],thickness=4.3,
                     folds=7,edge=('indigo',1.711),warp=drape_edge)
        for k in (0,1):
            g.line([border(j/18,k,-.227) for j in range(19)],.748,'brass',wt=wt)
            g.line([border(j/18,.014 if not k else .986,-.121) for j in range(19)],.586,'velvet',wt=wt)
        for j in range(5):
            g.ring((0,129+j*5.31,18-j*1.24),(22.7+j*.37,21.6+j*.629),
                   (2.37,4.29),'slate',rot=rx(.193*j)@rz(.172*(-1)**j),n=16,k=5,wt='Neck')
    # The painted ornaments continue round the cheek as thin relief.
    def ivory(p,n,u,v,c):
        dark=np.clip((.27-c[:,:,0])/.16,0,1)
        return c+(np.array([.614,.492,.306])-c)*dark[...,None]*.61
    surface=countenance(g,(0,95,52.8),(.974,1.,1.),Paint('ivory','front',.957,2.91,1.031,filter=ivory),
                        'magic',mask=True)
    with g.part('Filigree','Head',(0,95,52.8),scale=(.974,1.,1.)):
        for s in SIDES:
            for trail in [[(3,-10),(8,-15),(12,-17),(14,-21)],
                          [(11,3),(12,7.9),(15.1,12.11),(13,19),(10.1,29)],
                          [(15,12),(18.1,9.3),(21,4)]]:
                g.line([surface(s*x,y,.29) for x,y in trail],.346,'brass',n=5,r=len(trail)*2)
    with g.part('Diadem','Head'):
        def circlet(a):
            return V((30.8*sin(a),75-3.82*cos(a),13.1+36.78*cos(a)))
        for d in (-1,1):
            g.line([circlet(j*tau/44)+D*d*.744 for j in range(45)],1.174,'gold' if d<0 else 'brass')
        for j,v in around(12,pi/6):
            pos=circlet((j+1)*pi/6)
            g.sweep([pos-D*8.21,pos,pos+D*6.66],[.141,2.382,.174],'brass',r=4,n=6,smooth=False)
        star=V((0,71,55))
        for j in range(8):
            d=rz(j*pi/4)@D
            g.leaf([star,star+d*5,star+d*(19.5 if j%4==0 else 11.84)],3.16,'gold',n=5,r=4,thick=.637,
                   smooth=False)
        g.jewel(star,4.22,'amethyst',n=6)
        g.sweep([(0,71,49),(0,71,56)],[4.13,3.23],'gold',n=7,r=2)


def bodice(g):
    weight=gradient(1,(192,'Chest'),(221,'Spine'),(258,'Pelvis'))
    with g.part('Habit',weight):
        g.loft([(116,14,13,16),(129,20,19,15),(141,22,23,14),
                (149,47,37,9),(156,58,43,9),(169,61,46,9),(181,58.8,46,9),
                (194,55,44,10),(213,51,43,11),(230,49,41,11),
                (237,49,40,11),(243,43,36,13),(248,44,37,13),(253,43,38,13),
                (272,49,40,12),(281,47,39,9),(299,43,33,7)],cloth,n=24,
               warp=lambda p,t,a:p+V((sin(a),0,cos(a)))*1.684*sin(14*a+t*3.2))
        for s in SIDES:
            g.line(sx(s,[(23,187,52),(21,209,52),(16,228,53),(10,248,49)]),1.766,'indigo',r=8)
            g.line(sx(s,[(20,187,52),(18,209,52),(13,228,53),(7,248,49)]),.641,'brass',r=8)
    with g.part('Gorget','Chest'):
        def curve(t,a):
            r=blend(32.4,68.7,t)*sin(a)
            y=136+6*t+(11+38*t)*abs(cos(a))**2.51+2.99*cos(a)
            z=9.8+(blend(37,52,t)+5.43*sin(pi*t))*cos(a)
            return V((r,y,z))
        # Two skins and a raised rolled return on the rim. Project the relief
        # only from the gilded part of the collar, clear of the hood and gem.
        def collar(j,i,t,u):
            a=tau*(u-.5)
            if j<9:return curve(j/8,a)
            return curve(1-(j-9)/5,a)+V((-1.4*sin(a),2.3,-1.47*cos(a)))
        def inlay(name,p,u,v):
            x,y,z=p.transpose(2,0,1)
            x=np.sign(x)*np.clip(abs(x),11.54,64.7)
            far=np.maximum(0,(abs(x)-32)/36)
            v=np.clip(v,155-13*far,190-39*far-14*(1-far)*abs(x)/50)
            return 305+(x if name=='front' else -x),v
        def electrum(p,n,u,v,c):
            return np.array([.937,.652,.312])*(.278+c[:,:,0]**1.076)[...,None]
        g.patch(15,48,collar,Paint('brass','fb',.956,1.45,.998,sample=inlay,
                filter=electrum,detail=1.19),loop=True)
        for t in (0,.18,.88,1):
            g.line([curve(t,j*tau/54) for j in range(55)],1.37 if t in (0,1) else .653,'gold')
        for i in range(26):
            g.line([curve(t,i*tau/26) for t in (.18,.44,.68,.889)],.511,'gold',n=5)
        for s in SIDES:
            with g.part('Mantle','Clav'+str(0 if s<0 else 1)):
                g.sweep(sx(s,[(34,158,5),(54,154,6),(78,157,6),(96,151,7)]),
                        [6,12,8,.95],Paint('indigo','fb',.943,1.201,1.013,filter=indigo),[25,37,35,15],n=16,r=11)
                g.line(sx(s,[(45,150,33),(64,161,45),(77,162,41),(94,151,24)]),.973,'brass',r=8)
        with g.part(pos=(0,175,64.5),rot=rz(pi/6),scale=(.771,1.12,1)):
            g.jewel((0,0,0),12.26,'amethyst',n=6)
            g.oval((0,0,7),(2.371,5.26,1.18),'magic',6,4)
        g.socket('Breast',(0,176,73.5),'Chest')

def sleeves(g):
    for i,s in enumerate(SIDES):
        bones=arms(g,i,(31,166,1),(57,168,0),(125,166,0),(195,165,1),(220,164,1))
        clav,upper,lower,palm=bones
        wt=rolling_arm(g,i,bones,16)
        with g.part('Sleeves',wt):
            g.sweep(sx(s,[(40,171,3),(54,169,1),(62,168,1),(78,168,0),(99,167,1),
                          (112,165,1),(119,166,1),(126,166,0),(132,166,0),
                          (139,165,1),(148,165,2),(159,164,2),(173,164,2),(187,164,2),(195,165,1)]),
                    [17,20,19,15,14,13,16,13,14,12,14,13,10,9,7],
                    Paint('indigo','fb',.953,1.08,1.046,filter=indigo),
                    [23,21,20,17,14,15,16,15,16,13,15,13,11,10,8],n=16,r=25,
                    warp=lambda p,t,a:p+V((0,cos(a),sin(a)))*1.421*sin(a*5+11*t))
            for x in (88,91):
                g.ring((x*s,166,0),14.7,.931,'brass',normal=X,n=14,k=5)
        with g.part('Cuffs',lower,pos=(170*s,165,1),rot=axis(X*s)):
            g.loft([(-24,14.3,15),(-23,15,16),(-20,14.3,15),(0,11.44,12.4),
                    (16,9,10),(19,9.3,10.3),(21,8.4,9.4)],
                   Paint('leather','fb',.87,1.29,1.243),16)
            for x,r in ((-23,15.2),(-18,14.36),(15,10.08),(20,9.7)):
                g.ring((0,x,0),r,.91,'brass',n=16,k=5)
            for j,v in around(6):
                d=v.cross(D)
                g.line([v*13.8-D*17,v*12+d*5-D*4,v*10.78+D*11,v*12-d*5-D*4,v*13.8-D*17],
                       .557,'bronze',n=4)
        hand(g,i,62.9,22.17,15.1,Paint('slate','fb',.69,1.24,1.074,filter=lambda p,n,u,v,c:np.minimum(.259,c)),'slate',
             nail='onyx',claws=.42)


def robes(g):
    for i,s in enumerate(SIDES):
        base=g.joint('Robe'+str(i),(s*26,279,0),'Pelvis',tail=(s*47,404,-5))
        end=g.joint('Fray'+str(i),(s*47,404,-5),base,tail=(s*61,532,-12))
        wt=gradient(1,(270,'Pelvis'),(320,base),(376,base),(437,end))
        with g.part('Train',wt,scale=(s,1,1)):
            def torn(k,a):
                return -23*abs(sin(tau*5.7*k))-.52*abs(cos(27*a))*18+11*cos(k*tau*2)
            drape(g,[(270,44,37,12),(301,55,42,8),(360,64,46,2),(435,74,49,-6),
                     (532,84,59,-1)],[.08,.38,.561,.616],[pi+.073,pi+.035,pi-.079],
                  Paint('indigo','all',.944,.918,.961),n=37,r=15,folds=6,
                  depth=[1.54,3.8,5.6],hem=torn,thickness=3.1)
            for d in SIDES:
                with g.part(scale=(1,1,d)):
                    # The dropped split stole and its embroidered hem.
                    drape(g,[(276,50,43,9*d),(304,55,48,8*d),(380,70,53,5*d),
                             (438,74,57,-1*d),(470,77,59,-1*d)],
                          [.01,.094,.141],[1.07,.818,.649],silk,
                          n=15,r=12,folds=2,thickness=2.8,
                          hem=lambda k,a:-38*k,depth=1.836,edge=('bronze',.641))
            # The shorter over-robe falls to a longer point behind the knee.
            drape(g,[(258,42,35,12),(277,53,41,12),(328,62,47,5),
                     (377,72,54,4),(422,78,58,1)],
                  [.312,.352,.459],[2.816,2.733,2.49],
                  Paint('indigo','all',.987,1.113,.984),n=23,r=11,folds=3.5,
                  hem=lambda k,a:-36*cos(a),thickness=3.8,depth=1.86,
                  trim=('bronze',.918),edge=('bronze',.783))
            # A looped sash hangs off each square intaglio.
            for j in range(3):
                pts=[(21,258+j*6,48),(39,277+j*7.9,42),(54,294+j*9,27),
                     (59+j*2.7,305+j*11,0),(53,293+j*9,-24),
                     (39,276+j*7,-31),(20,257+j*6,-34)]
                g.sweep(pts,[5,9,10,9,8,7,5],silk,4.6,n=9,r=14,
                        up=Z,twist=.181,power=.769,wt='Pelvis')
        with g.part('Belt','Pelvis'):
            with g.part(pos=(s*21,265,54),rot=ry(.298*s)@rz(.59*s)):
                g.jewel((0,0,0),9.382,'brass',n=4)
                g.ring(Z*5,.392*9,1.12,'gold',normal=Z,n=8,k=5)
    with g.part('Belt','Pelvis'):
        for j in range(4):
            g.ring((0,245+j*7.3,12),(44+j*.692,36.64+j*.846),(2.3,4.87),
                   Paint('velvet','portrait',.84,1.06,1.014),rot=rz((j%2-.5)*.311),power=.923,n=26,k=6)
        g.loft([(242,42,36,12),(248,45,38,12),(259,46,39,12),(272,48,38,12),(289,52,43,9)],
               silk,n=24,power=.922)
        for s in SIDES:
            with g.part(scale=(s,1,1)):
                for j in (0,1):
                    pts=[(-25,263+j*9,45),(0,258+j*9,53),(22,255+j*9,50),(41,251+j*9,33),(45,249+j*9,7)]
                    g.sweep(pts,[1,4,4,3,2],silk,2.38,n=7,r=10)
                    g.line([V(e)+Z*2-D*2.52 for e in pts],.592,'bronze',r=9,n=4)


def slippers(g):
    for i,s in enumerate(SIDES):
        thigh,shin,foot=legs(g,i,(25,285,1),(25,411,4),(30,557,-3),(36,582,40))
        with g.part('Bindings',gradient(1,(281,'Pelvis'),(313,thigh),(394,thigh),
                             (426,shin),(546,shin),(566,foot)),scale=(s,1,1)):
            g.loft([(274,20,22,6,26),(323,24,26,4,26),(369,21,23,3,26),
                    (408,17,19,5,26),(429,16,18,3,26),(468,19,21,0,25),
                    (494,16,19,-1,26),(523,11,15,-3,29),(549,9,13,-4,30),
                    (565,9,13,-4,30)],Paint('slate','fb',.606,.67,1.341),n=12)
            for j in range(11):
                t=j/10
                g.ring((25+5*t,456+91*t,-4*t),(19-10*t,22-9*t),(1.2,5.37),
                       'slate' if j%3 else 'hair',rot=rz(.434-.18*(j%4)),n=12,k=5)
            g.sweep([(30,544,-4),(30,562,-4),(30,574,0),(33,580,14),(35,583,29),(36,584,34)],
                    [9,9,10,12,13,12],'slate',[13,13,15,10,6,4.7],n=12,r=11,power=.838,wt=foot)
            for j in range(5):
                x=26+j*5.28
                g.sweep([(x,582,24),(x+1,585.9,33),(x+1.6,586.1,42-j*1.07),
                         (x+1.6,586.6,45.21-j*1.71)],
                        [2.8,3.07,2.93,2.13],'slate',[4.3,4,3.71,2.71],up=D,r=5,n=6,wt=foot)

def perform(p,t,clip):
    # The hands orbit a suspended violet sun. Its light draws the gaze first,
    # then the shoulders. The robe is still rising as the mask descends.
    a=tau*t
    idle=float(clip=='Idle')
    enter=clip=='Arrive'
    fold=enter*step(.564,.208,t)
    billow=enter*pulse(t,.122,.518,.878)
    fan=float(clip=='Fan')
    fall=float(clip=='Fall')*step(.01,.961,t)
    wave=sin(a)*idle
    slip=sin(a*2-.92)*idle
    prayer=sin(a-.567)*idle
    breath=cos(a-.664)
    draw=fan*pulse(t,.022,.312,.46)
    high=fan*pulse(t,.128,.417,.609)
    release=fan*pulse(t,.342,.504,.814)
    finish=fan*pulse(t,.474,.667,.989)
    p.set('Pelvis',-4+2.32*wave+4.43*high+5.33*release+19*fall,2+6*wave+16*high-13*release,
          2.67*wave-4*draw+7*fall,p=(.036*wave,.264+.048*breath+.186*high-.076*finish-.226*fall,
                                    .024*wave-.106*high+.13*release))
    p.set('Spine',-4*draw+12*release+10*fall,-9.6*wave+11*draw-12*release,1.08*breath-4*finish)
    p.set('Chest',4-3*wave-9.83*draw+8.37*release,8+4*wave-4*finish,-2.61+3*high-9*fall)
    p.set('Neck',1-5*high+3*draw-9*release+10*fall,1.68*wave-9.31,-2.8*wave+1.68)
    p.set('Head',7.1+4.8*wave+3.1*prayer+8*draw-14*high-9*release+12*fall,
          -1-8*breath-10*high+14*release,3+6*prayer-4.1*draw)
    if enter:
        p.add('Pelvis',6*fold,27*fold,p=(0,-.183*fold+.112*billow,0))
        p.add('Head',21*fold-6*billow,-14*fold)
        p.add('Chest',4*fold-8*billow,-19*fold)
    p.set('Veil',-3-7*wave+12*draw+3*release-12*billow,8*wave-19*fold,2.1*finish)
    for i,s in enumerate(SIDES):
        p.set('Clav'+str(i),1,s*(1.46+4*release-6*draw),s*(-2-3*wave-2*draw+3*high))
        w=V((-.101+.079*prayer-.048*s*breath,-.152+(.254+.024*slip)*s+.066*wave,
             .714+.039*s+.064*breath+.031*s*slip))
        pole=V((.766,-.58+.322*s,-.183))
        w=w.lerp(V((-.193,.234*s-.208,.588+.027*s)),draw)
        w=w.lerp(V((.467,.59+.174*s,.513)),high*.838)
        w=w.lerp(V((.226,-.025+.021*s,.961)),release)
        w=w.lerp(V((.913,-.211,.154)),finish)
        w=w.lerp(V((-.126,.184*s-.351,.684)),fold)
        w=w.lerp(V((.424,.143*s-.316,.592)),billow*.693)
        w=w.lerp(V((.571,-.782,.276)),fall)
        w.x+=.137*sin(fall*pi)
        twist=-55.33+23.47*s+7.13*wave+19*draw+34*release
        p.arm(i,w,pole,twist,(3.8*wave,-6.27+12.63*release,-8.6+7.11*prayer+15*high+18*release))
        p.grip(i,.236+.073*sin(a-s)+.271*draw-.131*release+fall*.383,8.64+2.6*release)
        p.set('Thigh'+str(i),5+5*s+1.7*wave+7*draw,-2.4*s,s*1.35)
        p.set('Shin'+str(i),11+6*s+4*wave+9*high+6*release)
        p.set('Foot'+str(i),16.33-4.3*wave+5*s,3*s)
        p.set('Robe'+str(i),4+3.1*wave+4*high+9*release,5.64*wave-5.4*draw,-s*(4+2.7*wave+7.61*release+8.64*billow))
        p.set('Fray'+str(i),4+6*sin(a-1.6)+6*release+9*finish,-6.8*breath+6*s*finish,s*(1+4*wave-6*finish))


def make():
    g=Studio('seer',610,22,590,2.40,52000)
    g.radius=.46
    g.view['left']=(321,1,0)
    g.view['right']=(289,1,0)
    trunk(g,(0,270,8),(0,221,10),(0,188,12),(0,149,9),(0,102,17),(0,95,52))
    bodice(g)
    veil(g)
    sleeves(g)
    robes(g)
    slippers(g)
    for name,length in (('Idle',4.41),('Arrive',.78),('Fan',1.533),('Fall',.61)):
        g.clips[name]=length,lambda p,t,name=name:perform(p,t,name)
    return g
