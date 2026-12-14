"""Bront, Keeper of the Chain. Massive shoulders, squared basalt, fine metal.
The fillets between adjoining plates carry the orange light of the forge.
"""
from forms import *
from anatomy import *
from animation import pulse, value, q

stone=Paint('basalt','portrait',.979,1.26,1.087)


def hide_ornaments(p,n,u,v,c):
    # Exclude the cross-view horns and shoulder chain from bare skin.
    grey=np.mean(c,axis=2)
    amount=np.clip((grey-.482)*5.14,0,1)
    amount=np.maximum(amount,np.clip((c[:,:,0]-c[:,:,2]-.048)*4.6,0,1)*
                     np.clip((c[:,:,1]-.228)*5.33,0,1))
    return c+(np.array([.213,.191,.228])[None,None,:]-c)*amount[...,None]



mane=Paint('fur','fb',.899,1.08,1.04,filter=hide_ornaments)


def horns(g,s):
    line=sx(s,[(29,113,35),(51,112,36),(74,109,33),(83.5,98,28),
               (79,85,32),(62,73,46),(50,61,61),(45,45,68),(47,28,66)])
    radius=[12.3,12.6,13.2,12.9,11.4,8.35,6.1,4.2,.413]
    def carved(x,z,t,a):
        f=1-.014*cos(17*a+2*t)-.008*sin(12*a-5*t)+.014*cos(t*113)
        return x*f,z*f
    # Longitudinal keratin striations darken on the recurved tips.
    def horn_tone(p,n,u,v,c):
        dark=np.array([.094,.071,.074])[None,None,:]
        return c+(dark-c)*(.674*np.clip((56-p[:,:,1])/16,0,1))[...,None]
    g.sweep(line,radius,Paint('bone','fb',.962,1.27,1.047,filter=horn_tone),n=20,r=36,shape=carved)
    for t in (.26,.272,.358,.425,.465,.511,.642,.718):
        R=lerpkeys(radius,t)
        g.ring(path(line,t),R-.08,.368 if t<.5 else .248,
               'bone' if t<.584 else 'onyx',normal=path(line,t+.01)-path(line,t-.01),n=13,k=4)
    with g.part(pos=(s*42.1,112,35.6),rot=axis((s,-.039,.02))):
        g.loft([(-9,12.7,12.7),(-8,14.4,14.4),(-5,14.7,14.7),
                (5,14.3,14.3),(8,14.6,14.6),(9,12.4,12.4)],Paint('brass','fb',.854,.858,1.121),16)
        for t in (-7.1,7.1):g.ring((0,t,0),14,1.26,'gold',n=16,k=6)
        for j,v in around(6):
            p=v*14
            m=v.cross(D)
            g.line([p+m*5,p*1.042+D*4.68,p-m*5],.631,'gilt',n=5)
            g.line([p+m*5,p*1.042-D*4.68,p-m*5],.631,'bronze',n=5)
            g.oval(p,(2,1.86,2),'gold',7,3)
    # Auricle with a raised rolled rim, ear canal and small notches.
    p=sx(s,[(26,132,34),(38,136,35),(48,138,33),(57,138,29),(68,135,23)])
    ear=g.joint('Ear'+str(SIDES.index(s)),p[0],'Head',tail=p[-1])
    with g.part(weight=ear):
        g.sweep(p,[5,8,9,5.7,.321],mane,[4.7,5.2,4.47,3,.18],n=10,r=8)
        g.sweep([v+Z*3.93 for v in p[1:]],[3.62,5.84,3.8,.12],'leather',
                [1.71,1,.97,.18],n=9,r=7)
        for j in range(3):
            lock(g,sx(s,[(37+j*5,139,32),(42+j*5,142,34),(47+j*6,147-j*2,36)]),3,'fur',r=3)


def head(g):
    g.joint('Jaw',(0,151,46),'Head',tail=(0,179,79))
    with g.part('Mask','Head'):
        # The near-black socket plane falls away sharply below the cheek.
        g.loft([(88,3,7,22),(93,16,19,21),(100,25,26,21),(109,31,33,23),
                (118,32,34,25),(128,34,32,26),(137,32,33,27),(145,31,34,27),
                (154,28,32,30),(162,23,26,33),(171,19,24,36),(182,12,16,40)],
               Paint('fur','fb',.932,1.57,1.104,filter=hide_ornaments),n=26,power=.879)
        g.loft([(113,12,9,49),(123,16,13,51),(132,15,12,55),(139,13.9,13,64),
                (148,16.9,15,72),(156,18,14.3,75),(166,18.3,14.6,74),
                (171,18,13.3,72),(175,14,9,70)],
               Paint('basalt','portrait',.977,2.1,1.049),20,power=.723)
        with g.part('Muzzle','Jaw'):
            g.loft([(160,16,19,64),(171,19,21,65),(178,17.4,19,64),(184,12,13,64)],
                   mane,16,power=.725)
            g.sweep([(-18,175,75),(-12,172.5,83),(0,173,85.3),(12,172.5,83),(18,175,75)],
                    [.19,1.96,2.61,1.96,.19],'mouth',[1,3.7,3.7,3.7,1],n=8,r=14)
            for k in range(-3,4):
                x=k*3.99
                g.sweep([(x,175,85-x*x*.013),(x,171.9,86.2-x*x*.013),
                         (x*.987,171-abs(k)*.935,86-x*x*.013)],[1.84,1.64,.473],'teeth',n=6,r=3)
            for j in range(-3,4):
                x=j*3.75
                lock(g,[(x,174,79-abs(j)*.61),(x,184,78-abs(j)*.87),
                        (x*.65,203-abs(j)*4.19+sin(j*3),73-abs(j))],
                     5.38,'fur' if j%2 else 'slate',r=5,edge='ash',twist=j*.24)
        g.loft([(149,8,8,83),(151,14,10,84),(155,15.8,11,85),
                (162,14.7,11,84),(167,10,8,83)],
               Paint('basalt','front',.67,1.88),20,power=.722,
               warp=lambda p,t,a:p+D*(2.4*sin(a)**2*cos(t*pi)))
        for s in SIDES:
            horns(g,s)
            # Faceted supraorbital ridges, recessed sockets, inner ember.
            g.sweep(sx(s,[(8,143,58),(18,145,54),(26,143,47),(31,134,41)]),
                    [6,9,9,4],stone,[5.8,8,7.2,6],n=10,r=7,power=.816)
            m=ry(s*.48)@rz(-.46*s)
            g.oval((19.2*s,135,56.9),(8.97,5.4,3.97),'onyx',12,6,rot=m)
            g.oval((19.2*s,135.85,59.52),(5.09,2.76,2.78),'ember',12,6,rot=m)
            g.oval((18.57*s,135.85,60.89),(3.86,1.84,2.1),'flame',10,5,rot=m)
            g.oval((18.58*s,135.35,62.087),(.97,2.36,1.05),'bright',8,5)
            g.sweep(sx(s,[(2,129,58),(8,128,60),(17,124,56),(26,120,49),(33,117,43)]),
                    [5,8,7.7,6.9,.352],Paint('basalt','front',.866,1.67,1.114),
                    [5.1,7.1,7.1,5.5,.87],n=10,r=10,power=.778)
            g.sweep(sx(s,[(10,138,62),(15,144,63),(20,151,58),(22,157,48)]),
                    [3,5.4,6.63,3.5],stone,n=8,r=5)
            g.oval((8.36*s,159,94),(4.43,4.9,2.76),'void',10,6,rot=ry(.42*s)@rz(s*.437))
            g.line(sx(s,[(2,157,95.3),(7,153,95.2),(12,153.4,93.9),(15,156,91),(14,162,89)]),
                   [.5,1.33,1.49,1.12,.51],'ash',r=8)
            g.sweep(sx(s,[(9,164,92),(14,166,91),(17,169,87),(18.7,175,82)]),
                    [1.71,3.97,4.75,.419],stone,n=9,r=6)
            g.socket('Breath'+str(SIDES.index(s)),(s*8.46,159.7,97.3),'Head')
        g.joint('Ring',(0,157,95.6),'Head',tail=(0,173.08,95.6))
        with g.part(weight='Ring'):
            g.ring((0,164.1,95.6),9.38,1.61,'gold',normal=Z,n=30,k=10)

    with g.part('Ruff','Head'):
        # Crown crest and short side breaks keep the mane continuous from
        # the high game camera through to a rear three-quarter portrait.
        for j in range(-4,5):
            x=j*5.31
            for k in range(4):
                z=42-k*14
                y=94+1.6*abs(j)+.37*j*j
                lock(g,[(x*.8,y+7,z+5),(x*.95,y-1.6,z-1),
                        (x*1.117+sin(7*j+k)*2.1,y-6+3*sin(j*4.45+5*k),z-14)],
                     6.91,('fur','slate','ash','fur','slate')[(j+2*k)%5],up=-D,
                     edge='fur',twist=.262*j,n=7,r=5)

        # The locks are parted at the centre, allowing the horn ferrules
        # and both ears to show against the sweep of the mane.
        for s in SIDES:
            for j in range(5):
                x=j*5.5+1
                lock(g,sx(s,[(x*.624,119+.77*j,55-j*1.7),(x*.861,101+j,46-j*1.1),
                             (x+8,85+2.42*j,29-j*1.75)]),6.74,
                     'ash' if j==2 else 'fur',edge='slate',r=6,twist=.388*s)
            for j in range(4):
                x=17+j*4.68
                lock(g,sx(s,[(x*.97,140,51-j*4.17),(x,157,52-j*3.71),
                             (x+6,179-j*4,51-j*3.31)]),7.42,
                     'fur' if j%2 else 'slate',edge='ash',r=5,twist=-.541*s)
            for j in range(6):
                a=j*.78
                for m in range(3):
                    x=6.4+j*4.74
                    y=m*22+99+j*1.4
                    z=1.5-m*16+1.24*j
                    lock(g,sx(s,[(x*.86,y,z+4),(x*1.11,y+17,z-8.3),
                              (x+(j-2.37)*4,y+39+4.3*sin(a+m),z-26.1)]),10.4,
                         ('slate','fur','ash','fur')[(j+m)%4],up=-Z,r=6,twist=s*.568)
        lock(g,[(0,143,-27),(0,173,-47),(0,198,-48)],13.62,'slate',up=-Z)


def build_body(g):
    g.radius=.73
    g.capsule_height=2.84
    trunk(g,(0,364,0),(0,312,0),(0,256,1),(0,184,9),(0,131,28),(0,136,68))
    g.socket('Breast',(0,233,73),'Chest')
    torso=gradient(1,(162,'Neck'),(204,'Chest'),(252,'Chest'),(310,'Spine'),(352,'Pelvis'))
    with g.part('Cuirass',torso):
        # The chest is a continuous superellipse under the collar, divided
        # into interlocking plates by the pectoral fold and the linea alba.
        def anatomy(p,t,a):
            x,y,z=p
            groove=exp(-(x/5.6)**2)
            cap=exp(-((y-251)/24)**2)
            fold=exp(-((y-274)/5)**2)
            ab=exp(-((y-300)/33)**2)
            slope=cos(a)
            if slope>0:
                cut=-groove*(5.2*cap+3.68*ab)-3.4*fold
                belly=ab*(2.4*cos((y-281)*.265)+3.42*sin(x*.093)**2)
                pec=cap*(6.34*sin(x*.062)**2)
                p.z+=(cut+belly+pec)*slope
            else:
                p.z+=(-slope)*(groove*5.47-3.63*cap*sin(3*a)**2)
            return p
        g.loft([(155,35,31,9),(162,51,43,8),(170,74,51,4),(178,86,54,1),
                (191,96,60,-1),(203,102,67,-1),(217,101,68,-1),(230,97,69,-1),
                (240,94,71,0),(251,92,72,0),(261,90,70,0),(268,86,68,0),
                (274,84,66,0),(281,81,69,1),(287,80,68,1),(294,78,66,1),
                (300,73,65,2),(306,71,63,2),(313,69,60,1),(319,68,59,1),
                (327,67,58,1),(335,67,59,0),(347,68,60,0),(359,69,61,0),
                (378,65,58,-1),(397,57,51,-3),(405,52,47,-3),(415,35,34,-4),
                (421,17,14,-4),(423,3,3,-4)],
               Paint('basalt','portrait',1,1.3,1.058,filter=hide_ornaments),48,warp=anatomy,power=.897)
        g.sweep([(0,219,0),(0,182,1),(0,161,9),(0,125,23)],
                [53,52,43,29],mane,[53,49,46,34],n=24,r=11)
        # Throat flutes flow under the ring, the back widens to the trapezius.
        for j,v in around(18):
            y=158+5*cos(7*j)
            lock(g,[v*32+D*(y-28)+Z*22,v*43+D*y+Z*9,
                    v*49+D*(y+26+cos(j*5.42)*5.17)+Z*2],
                 10.77,'fur' if j%4 else 'ash',up=v,n=8,r=6,twist=sin(j)*.5)
        for s in SIDES:
            for j,(row,r) in enumerate(((284,21),(307,20))):
                g.oval((s*19,row,61),(r,12,10),stone,n=12,r=7,power=.792,rot=ry(.201*s)@rz(.128*s))
            for j in range(3):
                g.sweep(sx(s,[(34,312-j*15,52),(55,305-j*17,42),(73+j*3,290-j*16,22)]),
                        [4,9,10,5],stone,[5,9,12,7],n=10,r=6,power=.779)
            g.sweep(sx(s,[(2,253,66),(19,248,62),(42,246,55),(69,235,37),(84,214,21)]),
                    [8,19.5,23,22,10],stone,[4,13.3,17.6,15,7],n=18,r=14,power=.73)
    with g.part('Gorget','Chest'):
        def bow(p,t,a):
            p.y+=6+8.8*cos(a)+18.9*cos(a*2)
            return p
        g.loft([(173,58,66),(175,62,69.5),(179,63.5,70),(189,67.48,72.5),
                (194,70,73),(197,71.5,74.37),(199,70,74.17)],
               Paint('bronze','fb',.467,.96,1.101),n=44,warp=bow)
        # Elliptical border and inlaid meander in the foremost visible face.
        def rim(y,a):
            f=(y-174)/27
            return V(((62+f*10)*sin(a),y+6+8.8*cos(a)+18.9*cos(2*a),
                      (70+f*5.7)*cos(a)))
        for row in (175,198):
            g.line([rim(row,tau*j/60) for j in range(61)],1.86,'gold',n=6)
        for j in range(22):
            points=[rim(y,tau*(j+x-.5)/22) for x,y in
                    ((0,182),(.77,182),(.77,189),(.44,189),(.44,186),(.23,186),(.23,193),(1,193),(1,182))]
            g.line(points,.934,'gilt',n=5)

def arms_and_cuffs(g):
    for i,s in enumerate(SIDES):
        bones=arms(g,i,(50,204,0),(95,211,-3),(165,221,-4),(250,211,0),(279,211,1))
        clav,upper,lower,palm=bones
        weight=rolling_arm(g,i,bones,31)
        with g.part('Arms',weight):
            # Sweep one continuous form from deltoid through the arm into
            # the cuff. A multiplicative crease keeps the inner elbow soft.
            arm=Paint('basalt','fb',1,1.016,1.064,filter=hide_ornaments)
            g.sweep(sx(s,[(61,211,2),(79,209,-1),(96,208,-2),(109,210,-2),
                          (125,219,-3),(137,220,-3),(152,221,-4),(165,220,-4),
                          (177,222,-5),(191,220,-4),(207,218,-2),(221,214,1),
                          (236,212,1),(255,210,1)]),
                    [25,32,36.5,35,28.6,32,30.2,23.12,26,29.3,25,20,17,14],arm,
                    [39,45,46,41,33,34,32,24.9,30,31,26,22,18,17],n=24,r=26,
                    shape=lambda x,z,t,a:(x*(1+.051*sin(4*a+6*t)),z*(1+.038*sin(4*a+.678))),
                    power=.872)
            for trail in ((0,1),(1,-1)):
                j,m=trail
                g.sweep(sx(s,[(106,220,4*m),(124,220,m*18),(144,221,m*22),
                              (156,226,m*19),(167,227,m*11)]),
                        [14,19,21,15,8],arm,[12,15,15,9,6],n=12,r=9,power=.788)
                g.sweep(sx(s,[(177,224,4*m),(193,214,12*m),(214,212,11*m),
                              (235,206,6*m)]),[11,22,18,8],arm,[11,14,13,6],n=10,r=6)
            for j in range(2):
                g.sweep(sx(s,[(179+j*21,221,-8),(181+j*17,202,-9),(165+j*20,187,-12)]),
                        [8,11,7,.21],arm,[9,10,7,.48],n=7,r=5,smooth=False,wt='Pronator'+str(i))
        with g.part('Cuffs',lower):
            with g.part(pos=(s*227,213,0),rot=axis((s,-.074,.039))):
                g.loft([(-14,21,22),(-12,23,24),(-9,23,24),(-7,21.6,22.4),(7,21,22),
                        (9,22.8,23.2),(12,22,23),(15,19,21)],
                       Paint('bronze','fb',.692,1.04,1.066),18)
                for t in (-11.6,10.6):g.ring((0,t,0),(22.5,23.4),2.13,'gold',n=18,k=6)
                for t in (-7.6,7.6):g.ring((0,t,0),(21,22.9),.841,'brass',n=18,k=5)
                for j,v in around(8):
                    g.ring(v*23.58,(5.91,8.52),2.39,'brass',
                           normal=D if j%2 else v,rot=None if j%2 else axis(v,D),n=10,k=5,power=.639)
            # A separate broad chain rides on the arm, covering the biceps.
        with g.part('Chains',upper):
            with g.part(pos=(s*131,220,-3),rot=axis((s,.141,0))):
                for j,v in around(13):
                    g.ring(v*35.1,(5.67,11.76),2.49,'brass',n=12,k=6,power=.603,
                           rot=axis(v,D)@ry(pi*.5) if j%2 else axis(D)@ry(tau*j/13+pi*.5))
        hand(g,i,71.5,36,26.8,Paint('fur','fb',.879,1.14,1.12,filter=hide_ornaments),'basalt',claws=.44,rich=True)
        for j in range(7):
            a=pi*(j/7-.5)
            v=V((0,-cos(a),sin(a)))
            with g.part('Hands',palm):
                lock(g,[V((265*s,212,0))+v*9,V((258*s,210,0))+v*15,
                        V((248*s,201,0))+v*17],4.33,'fur',up=v,n=5,r=4)


def feet(g):
    for i,s in enumerate(SIDES):
        thigh,shin,foot=legs(g,i,(40,382,-1),(57,502,19),(61.6,613,-4),(66,648,19))
        with g.part('Pillars',gradient(1,(479,thigh),(525,shin),(585,shin),(634,foot))):
            def twist(v,t,a):
                v.x*=s
                return v
            # Double curve of the pastern keeps the hock clear of the calf.
            g.loft([(364,26,29,-2,36),(382,35,39,-4,40),(399,36,43,-5,42),
                    (422,37,44,-2,46),(445,36,43,3,47),(461,35,42,6,48),
                    (475,31,38,10,50),(487,26,29,12,53),(498,24,26,16,56),
                    (505,25,27,15,56),(514,27,30,7,55),(522,28,32,-1,54),
                    (534,27,28,-10,54),(549,21,22,-18,54),(558,19,21,-24,54),
                    (565,20,22,-23,54),(572,18,19,-22,54),(588,17,19,-14,57),
                    (599,18,20,-8,58),(614,21,20,-4,61),(625,23,21,-1,63)],
                   Paint('basalt','all',.983,1.11,1.068),n=20,power=.874,warp=twist)
            g.loft([(484,7,6,34,59),(489,12,12,36,59),(499,15,14,37,59),
                    (510,13,13,32,59),(525,9,8,26,59),(531,2,2,22,59)],stone,
                   n=11,power=.789,warp=twist,wt=shin)
            for j,v in around(14):
                y=632+sin(j*3.86)*4
                pts=[V((59*s,591-j%3*3,-11))+v*16,V((62*s,610,-5))+v*21,
                     V((66*s,y,0))+v*(26.17+2.03*cos(7.7*j))]
                lock(g,pts,7.54,'fur' if j%3 else 'slate',up=v,n=6,r=4,edge='ash' if j%4==0 else None,
                     wt=bind(shin,foot,.48))
        with g.part('Cloven',foot):
            for d in SIDES:
                with g.part(pos=(65*s+d*13.9,0,1),rot=ry(s*.103+d*.06)):
                    g.loft([(607,7,8,-9,-d*5),(615,10,16,-7,-d*4),(626,12.3,21,-3,-d*2),
                            (641,13,26.6,2,-d*.61),(650,13.2,28,3.8),(654,12.8,27,4),
                            (655,11.4,25,4)],Paint('slate','all',.739,.967,1.173),n=16,power=.692,
                           warp=lambda p,t,a:p-D*(1.9*(1-cos(a))*step(.6,1,t)))

def bucranium(g,center,size=1,normal=Z):
    # Front (+Z) at the face of the hammered medallion. Point ears and
    # recurved horns repeat the Keeper's profile in the chased buckle.
    m=Z.rotation_difference(V(normal).normalized()).to_matrix()
    with g.part(pos=center,rot=m,scale=size):
        g.loft([(-11,5,1.3,1),(-9,9,3,1),(-4,8.4,4,1),(-2,6.9,4,1),
                (4,4.8,3,1),(10,4,2.4,.74),(13,5.1,2.4,1),(14,3,1,1)],'brass',10)
        for s in SIDES:
            g.sweep(sx(s,[(6,-7,1),(13,-8,0),(16,-12,0),(13,-19,0)]),
                    [3.4,2.7,1.6,.1],'gold',n=8,r=6)
            g.leaf(sx(s,[(6,-5,1),(11,-6,1),(16,-4,0)]),2,'gold',n=5,r=4)
            g.line(sx(s,[(2,-3,4.74),(4,-4,4.72),(7,-5,3.54)]),[.51,1.7,.68],'gilt')
            g.oval((4.8*s,-2,4.01),(1.24,.748,.78),'onyx',7,3)
            g.oval((2.3*s,10,3),(1.18,1.86,.979),'bronze',6,3)
        g.line([(0,-8,4),(0,-1,5),(0,9,4)],[1.23,1.86,.467],'gold')


def kilt(g):
    g.joint('Hem',(0,368,54),'Pelvis',tail=(0,435,63))
    g.joint('HemEnd',(0,435,63),'Hem',tail=(0,536,66))
    g.joint('Train',(0,369,-53),'Pelvis',tail=(0,510,-68))
    g.joint('Links',(0,365,19),'Pelvis',tail=(0,415,39))
    g.joint('Broadcloth',(-83,173,-62),'Clav0',tail=(-82,263,-72))
    g.joint('Rags',(-82,263,-72),'Broadcloth',tail=(-94,408,-96))
    g.joint('Pennant',(-63,224,69),'Chest',tail=(-64,326,68))
    with g.part('Apron','Pelvis'):
        # Rounded underlayer. The bottom of the torso is exposed when
        # he folds over the knees and the back of the kilt lifts.
        def hide(p,t,a):
            wave=1+(.013*sin(9*a+2*t)+.019*sin(21*a-.5*t))*(1-step(.35,1,t))
            p.x*=wave
            p.z*=wave
            return p
        g.loft([(357,60,54),(378,64,61,-1),(399,61,55,-3),(410,52,46,-4),
                (418,41,37,-4),(423,30,26,-4),(426,13,12,-4),(427,3,3,-4)],
               'leather',n=46,power=.91,warp=hide)
        for d in SIDES:
            with g.part(weight=gradient(1,(369,'Pelvis'),(402,'Hem'),(426,'Hem'),(455,'HemEnd'))
                        if d==1 else gradient(1,(372,'Pelvis'),(416,'Train'))):
                # Longer central tab with a scalloped, broken lower outline.
                ribbon(g,[(0,362,49*d),(0,395,61*d),(0,442,65*d),(0,477,66*d),(d,526,67*d)],
                       [34,31,29,25,20,16.3],8,
                       Paint('crimson','front' if d==1 else 'back',.909,.962,1.122),
                       up=Z*d,flute=.694,folds=2,rag=17.4,n=40,r=20)
                for j in range(7):
                    x=(j-3)*7.5
                    ribbon(g,[(x,442,61*d),(x*.95,470,67*d),
                           (x*.977,510-abs(x)*1.13+11*sin(8*j),69*d)],
                           [1.1,4.83,3.8,1.1],2.14,'wine' if j%2 else 'crimson',n=10,r=5,rag=5)
        for i,s in enumerate(SIDES):
            # A metal plate, its binding and the torn facing share one
            # rigid hinge. Blending across the waist here stretches the
            # gold edging when the pelvis tips forward during Quake.
            wt='Thigh'+str(i)
            # The side tassets are swept over the leg instead of pulling
            # the apron outwards as the thigh advances.
            with g.part(pos=(s*47,0,0),weight=wt):
                def tasset(p,t,a):
                    p.x*=s
                    reach=max(0,s*p.x/42)
                    p.y+=step(.71,1,t)*(12*sin(a*7)+7*sin(a*17)+9*sin(a*4)+48*reach)
                    p.x+=s*7*t*t
                    return p
                g.loft([(359,22,44),(380,28,54),(403,34,55),(425,38,53),
                        (435,39,51),(441,40,49),(447,42,49)],
                       Paint('crimson','portrait',.83,1.096,1.151),n=44,power=.784,warp=tasset)
                for m in SIDES:
                    with g.part(pos=(-s*10,0,m*59)):
                        def tab(p,t,a):
                            p.y+=t*t*(9*(1-abs(sin(a))))
                            return p
                        g.loft([(362,5.1,3,-20*m),(375,7.2,3.4,-12*m),(388,7.46,3.6,-5*m),
                                (402,7.18,3.41,-2*m),(426,6.8,3.32,-1*m),(453,7.6,3),
                                (461,7,3)],'leather',12,power=.425,warp=tab)
                        g.line([(-6.44,375,-9*m),(-6.51,389,-2*m),(-6,424,m*2),(-6.49,459,m*3),
                                (0,468,m*3),(6.3,459,m*3),(6.1,424,m*2),(6.51,389,-2*m),
                                (6.44,375,-9*m)],.984,'brass')
                        g.oval((0,454,m*3),(2.42,3.18,1.94),'gold',8,4)
                        g.oval((0,391,-m*.45),(2.04,2.38,1.76),'brass',8,4)
                def plate(p,t,a):
                    p.x*=s
                    p.y-=t*t*18*abs(sin(a))
                    return p
                g.loft([(352,22,42),(365,25,45),(383,32,49),(417,43,47),(428,46,46),
                        (431,44,45)],Paint('bronze','all',.741,.927,1.08),n=28,power=.868,warp=plate)
                for j in range(2):
                    g.line([(s*(44-5*j)*cos(a),430-18*abs(cos(a))-7*j,
                             (46+.14*cos(a*7))*sin(a)) for a in np.linspace(-1.77,1.77,21)],
                           1.837 if j==0 else .927,'gold' if j==0 else 'brass')
    with g.part('Sash','Pelvis'):
        def bow(x):
            return 13*step(1.047,.54,abs(x))
        def peak(p,t,a):
            p.y+=(2*t-1)*bow(a)
            return p
        g.loft([(333,69,60),(336,72,65),(342,72,65),(354,73,66),
                (363,74,67),(369,75,68),(373,72,64)],
               Paint('leather','portrait',.986,1.18,1.071),n=72,power=.927,warp=peak)
        for d in SIDES:
            points=[]
            for j in range(81):
                a=tau*(j/80-.5)
                points.append(((73+1.5*d)*signed(sin(a),.927),353+d*(17+bow(a)),(66+d*2)*signed(cos(a),.927)))
            g.line(points,2.72,'brass',n=7)
            g.line([V(x)-D*(3.46*d) for x in points],.886,'gold',n=5)
        for s in SIDES:
            for j in range(6):
                a=(j-1.6)*.231
                p=V((s*(19+15.3*cos(a)),354-19*sin(a),60+6.37*sin(a)))
                m=V((-s*sin(a),-cos(a),.24))
                for d in SIDES:
                    g.leaf([p,p+m*5.2+X*(s*d*2.15),p+m*8.46+X*(d*s*5.48)],
                           2.463,'gold' if d==1 else 'brass',n=5,r=4)
            g.leaf(sx(s,[(0,325,67),(2.15,327,68),(0,335,69)]),3.49,'gold',n=5,r=4)
        bucranium(g,(0,355,69))
    with g.part('Chains','Links'):
        belt=[(-71,347,0),(-61,362,42),(-34,382,62),(3,398,77),
              (43,411,70),(75,417,54),(91,414,21),(91,414,-21),
              (77,416,-52),(35,410,-71),(-8,396,-74),(-42,381,-61),(-66,362,-36),(-73,345,0)]
        g.chain(belt,34,7.04,twist=.414)

def shoulder(g):
    # A thick fall of wool lies over the right trapezius, with a shorter
    # tail below the bronze brooch and two unequal torn strips at the rear.
    with g.part('Mantle',bind('Chest','Clav0',.41)):
        ribbon(g,[(-63,243,67),(-68,214,56),(-79,182,32),(-83,171,0),
                  (-83,179,-39),(-84,211,-62),(-81,268,-75)],
               [18,23,26,27,24,24,24],12,Paint('crimson','fb',.893,1.08,1.213),
               folds=3,flute=.871,n=32,r=22,tilt=.081)
        for j in range(5):
            dx=(j-2)*8.57
            ribbon(g,[(-65+dx*.7,223,65),(-79+dx*.87,182+dx*.178,39),
                      (-86+dx,166+dx*.33,3),(-84+dx,176+dx*.191,-32),(-81+dx,230,-71)],
                   [2.41,6.42,6.99,6.1,3],4.6,'crimson' if j%2 else 'red',
                   folds=1,n=10,r=10,tilt=.075)
        for j,d in enumerate((-1,1)):
            wt=gradient(1,(179,'Clav0'),(242,'Broadcloth'),(261,'Broadcloth'),(307,'Rags'))
            ribbon(g,[(-83+d*10,190,-61),(-84+d*12,239,-75),
                      (-88+d*12,291,-81),(-92+d*16,331,-86),
                      (-94+d*14,365+j*46,-97+j*4)],
                   [16,17.4,18,16,15,12.7],8,
                   Paint('crimson','back',.79,1,1.21),
                   n=30,r=14,rag=19.84,flute=.941,wt=wt)
        ribbon(g,[(-65,211,61),(-67,237,73),(-70,271,65),(-72,314,63)],
               [12,16,16,19,18],6.1,Paint('crimson','front',.91,1,1.173),
               n=30,r=11,rag=17.33,wt='Pennant',flute=.841,folds=2)
        for d in SIDES:
            for j in range(3):
                g.leaf([(-65,243+11*j,73),(-65+d*5.7,255+11*j,75),
                        (-66+d*6.86,266+11*j,69)],
                       3.742,'gold',wt='Pennant')
        p=V((-66,230,71))
        m=V((-.366,-.121,1)).normalized()
        g.oval(p,(20,20,6.3),'bronze',18,7,power=.753,rot=Z.rotation_difference(m).to_matrix())
        g.ring(p+m*4.452,18.3,1.852,'gold',n=24,normal=m)
        bucranium(g,p+m*6.269,.788,m)
    with g.part('Chains',bind('Chest','Clav1',.76)):
        strap=[(44,231,69),(55,211,63),(68,177,49),(75,166,19),
               (76,165,-14),(72,176,-49),(61,203,-65),(44,229,-69)]
        g.chain(strap,15,7.23,twist=.37)
        for d in SIDES:
            g.jewel((47,224,d*68),8,'ruby',normal=(.48,0,d))


def make():
    g=Studio('bront',677,28,655,3.20,100000,atlas=3072)
    g.view['left']=(350,1,0)
    g.view['right']=(334,1,0)
    build_body(g)
    head(g)
    arms_and_cuffs(g)
    feet(g)
    kilt(g)
    shoulder(g)
    for name,length in (('Idle',3.6),('Arrive',1.02),('Move',.9),('Dash',1.8),('Sweep',1.8),('Quake',2.),
                        ('Surge',1.7),('Guard',2.),('Fall',.61)):
        g.clips[name]=(length,lambda p,t,name=name:perform(p,t,name))
    return g

def perform(p,t,clip):
    # Motion starts at the hips. The collar is carried by the chest, the
    # horn tips settle last and the cloth whips past them on reversal.
    a=tau*t
    idle=clip=='Idle'
    walk=clip=='Move'
    guard=clip=='Guard'
    enter=clip=='Arrive'
    flight=enter*(1-step(.24,.487,t))
    land=enter*pulse(t,.349,.504,.751)
    bark=enter*pulse(t,.472,.717,.933)
    stride=sin(a)*walk
    support=cos(a)*walk
    breath=sin(a-.38) if idle or guard else 0
    release=pulse(t,.32,.5,.75)
    pull=pulse(t,.017,.333,.468)
    rush=pulse(t,.371,.523,.861)
    stretch=step(.251,.469,t)*step(.89,.71,t)
    dash=float(clip=='Dash')
    quake=float(clip=='Quake')
    sweep=float(clip=='Sweep')
    surge=float(clip=='Surge')
    fall=step(.01,.92,t)*(clip=='Fall')
    brace=.86*guard+.14*sin(2*a)*guard
    slam=quake*step(.324,.501,t)*step(.922,.596,t)
    drive=dash*stretch
    toss=surge*step(.31,.525,t)*step(.84,.559,t)
    follow=(toss+sweep*pulse(t,.353,.557,.933))
    twist=sweep*(value(t,(0,0),(.346,52),(.428,32),(.553,-59),(.69,-48),(1.,0)))
    wind=(sweep+quake+surge)*pull
    bend=drive+dash*pull*.38
    shoulder=wind*(-.78)+slam+.41*toss
    y=-.086+.016*breath-.049*abs(support)-.138*bend-.582*slam-.072*brace+.028*wind-.354*fall-.292*land+.032*bark
    p.set('Pelvis',3+48.7*slam+5*bend+14*fall,9-9*stride+.32*twist-2*slam,1.8-4*support-1.6*slam,
          p=(-.043-.086*support+.032*follow,y,-.041-.083*wind+.036*bend+.243*slam))
    p.set('Spine',6+3*walk+14*bend+24*shoulder+7*slam-5*brace+11*fall,
          -6+.39*twist+13.8*stride-6.49*fall,1.5*support-1.6*breath-3.1*follow-9*fall)
    p.set('Chest',-4-3*breath+9*shoulder+7*bend+4*walk-4*brace+12*fall,
          -16+9*stride+.32*twist+14*slam+11*drive+13*fall,2-2*slam+1.6*breath-9*follow+5*bend+5*stride)
    p.set('Neck',-1-.86*breath-11*shoulder-17*slam+4*drive-12*brace-5*walk+7*fall,6-.32*twist-6*stride)
    p.set('Head',2+sin(a+.17)*2.1-9*shoulder+2.6*bend-10*brace+14*fall,
          7+2.3*breath-.31*twist-7*stride-9*drive,1.8-3.1*support-3*follow-6*fall)
    p.set('Jaw',3+1.9*breath+8*walk+18*brace+9*bend+14*wind+16*follow+11*slam+7*fall)
    sniff=idle*pulse(t,.42,.531,.689)
    flare=idle*pulse(t,.581,.644,.836)
    p.add('Neck',-4.1*sniff+4.3*flare,4.7*sniff,-3.3*flare)
    p.add('Head',-3.1*sniff+2.35*flare,-6*sniff-3.7*flare,3.1*sniff)
    p.add('Jaw',4*flare)
    # The ring hangs under its fastening. It catches up after the head
    # changes direction, with a much smaller return on the second swing.
    p.set('Ring',-8.3-5.3*sin(a-.67)+4*sniff-7*flare-7*support-23*slam-
          17*drive-12*follow+5.7*pulse(t,.714,.812,.973)*quake,-.062*twist-3*stride)
    if enter:
        p.add('Spine',12.46*land-6*bark,6.16*flight-6*land,2*bark)
        p.add('Chest',10.7*land-7.5*bark,10*flight,-4*flight)
        p.add('Neck',-8.5*land-5.8*bark)
        p.add('Head',7.9*land-6*bark)
        p.add('Jaw',15*bark)
    p.legs(.09,0,-.139,step_length=.294*walk,lift=.156*walk,phase=t)
    if enter:
        p.set('Root',p=(0,1.187*(1-clamp(t/.438)**2),0))
    for i,s in enumerate(SIDES):
        flick=idle*pulse(t,.255+.257*i,.291+.257*i,.354+.257*i)
        p.set('Ear'+str(i),3*support, s*(4.7*breath+9.3*flick+16*drive+9*wind+18*brace),
              s*(2*sin(2*a+.7*s)+11*flick-6*flare-18*slam-5*follow))
        p.set('Clav'+str(i),0,s*(6.9*stride+8*shoulder+13*drive-7*brace),
              s*(-4+2.8*breath+7*wind+6*slam+4*follow+2*stride-7*fall))
        wrist=V((.363-.023*s+.011*breath,-.734+.19*s+.036*breath,
                 .421+.187*s+.052*breath))
        pole=V((.727,-.409,-.612))
        turn=-8+3*s-6*slam
        curl=.719-.068*s
        if enter:
            wrist=wrist.lerp(V((.687,-.012+.123*s,.221)),flight)
            wrist=wrist.lerp(V((.326,-.698,.541)),land)
            wrist=wrist.lerp(V((.715,-.538,-.169)),bark)
            curl+=.126*land+.189*bark
        if walk:
            wrist=V((.318-.049*s*support,-.752-.136*stride*s,.221-.486*s*stride))
            pole=V((.813,-.194,-.677))
            turn=-12.2*s*stride
        if dash:
            wrist=wrist.lerp(V((.241,-.522,.183)),pull)
            wrist=wrist.lerp(V((.317,-.646-.144*s,-.354-.139*s)),stretch)
            pole=V((.813,-.131,-.689)).lerp(V((.77,.164,-.61)),rush)
            curl+=.28*rush
        if quake:
            # Reach the top of the arc ahead of the chest. Let the fist fall
            # around the shoulder on a smooth radius, keeping the elbow bent.
            rise=step(.012,.274,t)
            drop=step(.256,.463,t)
            tilt=blend(atan2(wrist.y,wrist.z),blend(1.155,.25235,drop),rise)
            radius=blend(sqrt(wrist.y**2+wrist.z**2),blend(.907,.9573,drop),rise)
            # Travel outside the sweep of the horns on the way up.
            reach=blend(wrist.x,.39-.503*drop+.076*sin(pi*drop),rise)+.069*sin(pi*rise)
            arc=V((reach,sin(tilt)*radius,cos(tilt)*radius))
            wrist=wrist.lerp(arc,step(.922,.596,t))
            wrist.x+=.151*pulse(t,.68,.791,.91)
            pole=V((.939,-.269,-.613)).lerp(V((.971,-.146,-.234)),rise*(1-drop))
            curl+=.31*step(.075,.225,t)*step(.871,.66,t)
        if sweep:
            out=pulse(t,.072,.44,.812)
            pole=V((.79,-.077,-.718))
            wrist=wrist.lerp(V((.731 if s==1 else -.041,.092 if s==1 else -.35,
                                .487 if s==1 else .691)),pull)
            wrist=wrist.lerp(V((.516 if s==1 else .571,.021 if s==1 else -.241,
                               .822 if s==1 else -.211)),out)
            wrist=wrist.lerp(V((-.518 if s==1 else .388,-.27 if s==1 else -.669,
                               .727 if s==1 else -.347)),pulse(t,.474,.621,.914))
            if s<0:wrist.z+=.208*pulse(t,.073,.193,.342)
            turn+=s*(-24)*follow
            curl-=.41*out
        if surge:
            wrist=wrist.lerp(V((-.198,-.352,.766)),pull)
            wrist=wrist.lerp(V((.916,.231,.267)),toss)
            if s<0:
                lead=pulse(t,.05,.235,.466)
                wrist.z+=0.186*lead
                wrist.x+=0.086*lead
            turn+=16*toss
            curl-=.644*toss
        if guard:
            wrist=V((-.149+.026*breath,.251+.041*s,.748))
            pole=V((.78,-.42,-.19))
            curl=.92
        wrist=wrist.lerp(V((.451,-.861,-.046)),fall)
        wrist.x+=.191*sin(pi*fall)
        p.arm(i,wrist,pole,turn,(1.2,-4.8-3*s+6*drive,2-7*brace))
        p.grip(i,max(.036,min(.97,curl-.581*fall+.109*sniff-.126*flare)),3.1+4*follow)
    p.set('Links',1.03*breath-3*stride+4.4*follow+1.3*wind,
          2.7*support+.154*twist,1.72*stride-.039*twist)
    settle=quake*pulse(t,.438,.656,.922)
    p.set('Broadcloth',17.1*flight+13.49*walk+18*bend-7*wind-5.7*slam+3*breath-26*settle,2*breath-.25*twist,4+3.8*support)
    p.set('Rags',5+24*flight+12*land+16*walk+21*drive+12*pulse(t,.352,.483,.721)*quake-13.77*settle+
          4.7*sin(a-1.2),-.371*twist,4+9*stride)
    p.set('Pennant',-8*bend-7*follow-3*breath,4*support+2*breath,.113*twist+3*stride+12*surge*pulse(t,.026,.228,.492))
    p.set('Hem',-8.3-9*flight-14*land-7*drive-102*slam-5*settle-5*abs(support),-7*stride,4*stride-.052*twist)
    p.set('HemEnd',5.51*breath+16*drive-9*support+2*slam+12.16*settle,8*stride-.28*twist,-3.6*support)
    p.set('Train',8+19*drive+8*walk+5.3*slam-24.76*settle+4*breath,9*support,.21*twist+3*stride)
