"""Nema, keeper of the lantern at the drowned quay."""
from forms import *
from anatomy import *
import locks,plumage
from enamel import Relief
from animation import pulse, value, q


def base():
    g=Studio('nema',751,56,730,2.03,100000,atlas=3072)
    g.view['left']=(381,1,0)
    g.view['right']=(372,1,0)
    g.radius=.274
    g.capsule_height=1.82
    trunk(g,(0,387,0),(0,328,5),(0,254,7),(0,205,5),(0,169,12),(0,141,42))
    g.socket('Breast',(-30,222,54),'Chest')
    return g


def pigment(p,n,u,v,c):
    # The drawings have white hair just outside either cheek. Isolate
    # warm skin and keep the flush underneath makeup and loose wisps.
    x,y,z=p.transpose(2,0,1)
    strength=np.clip((c[...,0]-c[...,2]-.07)*7,0.,1.)
    warmth=np.clip(.728+c[...,0]*.561,.82,1.202)*strength+1.-strength
    cheek=np.exp(-((y-151.79)/5.76)**2-((abs(x)-19.19)/7.33)**2)
    crease=np.exp(-((y-137.831)/4.716)**2-((abs(x)-14.04)/9.47)**2)
    chin=np.exp(-((y-178.41)/4.57)**2-(x/6)**2)
    shadow=np.clip((129.-y)*.076,0,1)*.243
    value=warmth-shadow-crease*.293+.05*chin
    return (np.array([.542,.291,.184])*value[...,None]+cheek[...,None]*np.array([.056,-.032,-.023]))


def complexion(p,n,u,v,c):
    alpha=np.clip((c[...,0]-c[...,2]-.089)*6,0,1)
    warm=np.array([.564,.308,.21])
    return warm+(c-warm)*alpha[...,None]*.114


def earring(g,i,s):
    k=str(i)
    g.joint('Coin'+k,(s*29.84,156.41,17.87),'Head')
    with g.part('Earrings','Coin'+k,(s*29.77,166.773,24.817),rot=ry(.386*s)):
        g.jewel((0,-12.891,-4.73),2.13,'gold')
        g.ring((0,-10.517,-2.14),(3.511,2.973),.536,'brass',normal=X,n=10,k=5)
        g.ring((0,-8.927,.321),1.811,.573,'gold',normal=Z,n=8,k=5)
        g.oval(O,(7.219,8.243,1.423),'brass',16,6,power=.793)
        g.ring(O,(7.048,8.14),.746,'gold',normal=Z,n=18,k=5)
        for j in range(8):
            with g.part(rot=rz(j*pi/4)):
                g.leaf([(0,0,1.67),(.31,-3.141,1.536),(0,-6.32,.82)],1.08,'gilt',n=4,r=4)
        g.jewel((0,0,1.54),1.863,'gilt',n=6)
        g.oval((0,0,-1.519),(4.516,4.632,.841),'patina',10,4)


def visage(g):
    center=(0,140.27,41.41)
    size=(1.34,1.14,1.428)
    basecoat=Paint('skin','front',.814,4.3,1.04,filter=pigment,detail=.486)
    def lip(p,n,u,v,c):
        lower=np.clip((p[...,1]-166.338)/2.3,0,1)
        return np.array([.341,.133,.107])+np.array([.157,.081,.078])*lower[...,None]
    rouge=Paint('wine','none',density=2.8,filter=lip,detail=.223)
    surface=countenance(g,center,size,basecoat,'pearl',
                        lips=rouge,white='moon',animated=True,smile=1.327,fullness=.784,nose_width=1.103)
    Eyelids(g,center,size,surface,basecoat,depth=1.119)
    body=Paint('skin','portrait',.781,2.16,1.054,filter=complexion,detail=.443)
    for i,s in enumerate(SIDES):
        k=str(i)
        with g.part('Lids','Brow'+k,center,scale=size):
            brow=[]
            for x,y in [(4.24,-4.641),(6.37,-6.468),(10.67,-7.471),(14.89,-8.19),
                        (17.43,-7.886),(19.64,-5.892)]:
                brow.append(surface(x*s,y+.331*s,.73))
            g.sweep(brow,[.198,1.078,1.19,.998,.82,.473,.036],'pearl',
                    [.37,.94,.838,.811,.27],n=8,r=14)
            g.sweep([brow[0]+D*.217,brow[1]+D*.431,brow[2]+Z*.64,brow[3]-D*.697,brow[5]],
                    [.11,.348,.417,.14],'ivory',n=5,r=12)
        def tide(p,n,u,v,c):
            x,y,z=p.transpose(2,0,1)
            glow=np.clip((y-138.)*.264,0,1)**1.331
            return np.array([.037,.181,.277])+glow[...,None]*np.array([.024,.556,.514])
        jewel=Paint('sea','none',density=6,filter=tide,detail=.171)
        iris_glass(g,surface,center,size,s,'void',jewel,'moon',radius=3.362)
        g.socket('Eye'+k,mirror(s,(14.056,140.25,43)),'Head')
        with g.part('Ears','Head',scale=(s,1,1)):
            g.oval((29.223,147.2,10),(5.5,12.62,6.311),body,12,8,rot=rz(.219))
            g.oval((31.157,147.51,13.49),(3.424,7.416,3.376),rouge,10,7,rot=rz(.281))
            g.line([(30,155,15),(32,150,17.4),(34.5,142,15),(32,137,14),(29,138,14)],
                   [.971,1.538,1.17,1.413,.42],body,n=7,r=11)
        earring(g,i,s)
    with g.part('Neck','Neck'):
        g.loft([(145,14,17,11),(162,19,21,11),(172,18.8,19.74,9),(183,17.67,18,8),
                (193,18.31,18.47,7),(201,22.96,21.21,6),(209,31.38,26,6),(216,32,25,5),(222,33,23,6)],
               body,26,wt=gradient(1,(165,'Head'),(187,'Neck'),(203,'Neck'),(222,'Chest')))



def gilt(p,n,u,v,c):
    a=np.clip(.193+.437*c[...,0]+.469*c[...,1],.46,.979)
    return np.stack((a,a*.783,a*.552-.113),axis=2)


def indigo(p,n,u,v,c):
    # Source highlights become irregular, dark velvet weave under the leaf.
    b=np.clip(.78+c[...,2]*.74,.547,1.261)
    return b[...,None]*np.array([.073,.123,.274])


# (radius, row) for the pointed crown, flared outer edge and underside.
BRIM=((.72,56),(3.081,56.92),(11.74,63.84),(25,76.4),(36.13,84.19),
      (42,87.29),(53,91.74),(75,99.316),(116,112.3),(145.57,123.33),
      (149.4,125.06),(150,126.35),(149.61,127.51),(143,126.477),
      (117,118.19),(75,105.97),(41,96.41),(31,93.71),(.83,88.36))
DROPS=(-2.734,-2.36,-2.061,-1.821,-1.522,-1.207,-.977,-.786,-.636,.691,.931,1.186,1.497,1.811,2.117,2.411,2.769)


def canopy(r,a,y=None):
    if y is None:y=lerpkeys(BRIM[:12],r)
    ripple=.94*sin(3*a+.71)*(r/150)**1.384
    return V((5.21-r*.026+r*sin(a), y+.093*r*sin(a)-.157*r*cos(a)+ripple,r*cos(a)*.972-2.67))


def hat(g):
    g.joint('Crown',(3,97,5),'Head')
    with g.part('Rainshade','Crown'):
        def surface(j,i,t,u):
            r,y=BRIM[j]
            return canopy(r,(u-.5)*tau,y)
        g.patch(len(BRIM),72,surface,Paint('indigo','all',.894,1.94,1.08,filter=indigo,detail=.696))
        for r,w,metal in ((149.36,1.537,'gold'),(35.81,1.574,'brass'),(39.56,.914,'gilt')):
            def trim(j,i,t,u):
                a=t*tau
                h=u*tau
                normal=V((sin(a),.3,cos(a))).normalized()
                return canopy(r,a)+w*(normal*sin(h)+D*cos(h))
            g.patch(72 if r>50 else 40,6,trim,metal,loop=True)
        for k in range(8):
            a=k*pi*.25
            pts=[canopy(r,a-.116*t)-D*.58 for r,t in ((3,0),(13,1),(24,.71),(33,-.176))]
            g.leaf(pts,1.475,'gold',n=6,r=6,up=-D)
    with g.part('Acanthus','Crown'):
        # Raised, chased acanthus cut in low relief between crown and rim.
        # Heavier leaves on the crown narrow to hairlines on the lip.
        for k in range(8):
            a=k*tau/8
            def thread(motif,r,w,metal='brass',h=.847,n=5):
                pts=[canopy(rad,a+theta)-D*.359 for theta,rad in motif]
                g.sweep(pts,w,metal,h,n=n,r=r,up=-D,power=.865)
            thread([(-.415,115),(-.272,132),(-.069,128),(.094,110),(.121,81),
                    (.005,68),(-.133,77),(-.073,95),(.014,87),(.004,81)],
                   22,[.744,1.883,3.073,4.27,3.178,2.472,2.96,2.1,1.6],'gold')
            thread([(-.094,126),(.146,116),(.29,121),(.37,133),(.449,133)],
                   10,[.211,3.81,2.677,2.136,.773],'brass')
            thread([(-.007,116),(.043,89),(-.058,79),(-.082,91)],9,
                   [.473,1.472,1.032,.118],'gilt')
            for n,(da,r) in enumerate(((.121,129),(.217,109),(.226,87),(.266,72))):
                end=r-11
                thread([(da-.111,r+10),(da-.037,r),(.329,end-3),(.367,end-10)],6,
                       [1.01,2.53+n*.36,4.046+n*.24,1.566,.186],
                       'gold' if n%2 else 'brass',1.112)
            thread([(-.301,114),(-.211,114),(-.125,109),(-.077,99)],7,
                   [.483,3.087,3.7,1.733,.193],'brass')
            thread([(-.046,138),(-.021,142),(.024,142),(.079,139)],5,[.316,1.621,.226],'gilt')
    for j,a in enumerate(DROPS):
        root=canopy(148.6,a)
        length=(23,27,17,26,34,41,21,32,28,21,29,39,26,32,16,31,21)[j]
        end=root+D*length
        g.joint('Toll'+str(j),root,'Crown',tail=end)
        with g.part('Dew','Toll'+str(j),root,rot=ry(a*.627)):
            g.ring((.0,.11,.44),2.477,.567,'gold',normal=X,n=9,k=5)
            g.line([(0,2,0),(0,length-3.,0)],.437,'brass',n=5)
            r=3.14+.897*sin(j*4.53)**2
            g.oval((0,length,0),(r,1.323*r,1.128),'gold',9,5,
                   warp=lambda p,t,a:V((p.x*(.917+p.y*.214),p.y,p.z)))
            g.oval((0,length+.771,1.04),(r*.631,r*.786,.621),'brass',7,4)
            g.oval((0,length+.714,1.51),(.841,r*.613,.312),'gilt',5,4)



def tidehair():
    return locks.silk((.341,.312,.369),(1.,.976,.921),period=7,density=1.54,amount=.351)


def hair(g):
    silver=tidehair()
    moon=locks.silk((.519,.487,.529),(1.,.976,.911),period=6,density=1.36,amount=.321)
    with g.part('Tresses','Head'):
        # The soft back mass under the crown tapers toward the bare shoulder.
        g.loft([(90,11,15,4),(96,26,28,5),(107,33,38,5),(119,36,29,1),(134,34,28,-6),
                (151,35,22,-13),(168,39,19,-16),(179,48,21,-16),(197,48,17,-20),(207,26,8,-19)],
               silver,23,warp=lambda v,t,a:v+Z*(sin(7*a+4*t)-cos(10*a-9*t))*(1.217+1.339*t))
        for j in range(10):
            d=(j+.5)/10
            a=d*pi-pi/2
            x=34.81*sin(a)
            z=-3.-30.04*cos(a)
            bend=-9*sin(a)-6.12*cos(d*9)
            tip=-2.307+11.47*cos(j*2.143)
            length=197.12+9.34*cos(a)+6.441*sin(j*9.693)
            pts=[(.817*x,100,.727*z),(x,127,z),(.983*x+4,146,z-6),(x*1.14-3,161,z+1),
                 (x*1.044-4.,182,z-6),(x+bend,193,z-3),(x+tip,length,z-2.418)]
            locks.tuft(g,pts,10.36+3.18*sin(j*3),silver,part=sin(j)*.25,tilt=.724,up=-Z,
                       n=9,r=18,depth=.828)
        for j in range(4):
            h=j*4
            locks.tuft(g,[(-27,151+h,-19),(-34,163+h,-27),(-25,171+h,-32),
                          (-12,176+h,-40),(6,167+h,-39),(22,160+h,-34),(32,152+h,-26)],
                       5.18,silver if j%2 else moon,tilt=.541,up=-Z,n=8,r=14)
    for i,s in enumerate(SIDES):
        k=str(i)
        g.joint('Curl'+k,(s*24.,137,34),'Head')
        with g.part('Tresses','Head',scale=(s,1,1)):
            for j in range(3):
                bend=1.6*j
                pts=[(11.14+3*j,98,26-j*2.83),(18+4*j,111-j,37-2*j),
                     (24+j*4,120-j,34-j),(30+j*3,129,26-3*j),
                     (39+j*1.81,139,17-j*3),(43+j*2,149,7-j*3),
                     (39+3*j,157,-7),(33,160,-13)]
                if not i:
                    pts[1]=(19+4*j,104,38-2*j)
                    pts[3]=(32+j*3,131,29-j*4)
                    pts[4]=(44+j*2,143,18-j*3)
                locks.tuft(g,pts,6.744 if not j else 5.86,silver if j else moon,
                           tilt=-.47-.131*j,n=8,r=18,part=.281,depth=.741)
            locks.tuft(g,[(25,121,26),(30,129,27),(44,140,21),(50,153,15),(49,160,6),
                          (56,173,0),(52,187,-4),(43,191,0)],3.564,moon,part=.316,
                       up=X,tilt=1.168,n=7,r=17)
            for j in range(3):
                pts=[(29+j*3,136,6-j*11),(35+j*2,153,2-j*9),(37+4*j,164,-1-j*9),
                     (46+3*j,175,6-j*9),(43+j,188,12-j*9),(34,200-j,24-j*9)]
                locks.tuft(g,pts,9.779-j,silver,n=8,r=14,tilt=.981,depth=.964)
            for j in range(3):
                pts=[(1,105+j*1.21,36),(7+j,106+j*1.26,40),(15+j,109+j*1.54,39-j*.77),
                     (20+j,115+j*1.37,36-j*.77),(22+j,122+j,35.6-j*1.12),(25+j,128,33-j)]
                locks.tuft(g,pts,3.719-1.071*j,silver if j else moon,tilt=-.491,up=Z,r=11,n=7)
            # Punctuate one side with the pair of gold pins from the icon.
            if i==0:
                for j in range(2):
                    g.line([(29+3*j,104,32-j*4),(34+2*j,113,28-j*5),(35+3*j,122,24-j*4)],
                           [.81,1.426,.86],'brass',n=6,r=8)
            offset=6 if i==0 else 0
            curl=gradient(1,(133,'Head'),(148,'Curl'+k))
            pts=[(17,111,32),(22,119,33),(26,128,34),(24.5,141,32),(22,149,36),
                 (25,157,39),(28,167,40),(24,177+offset,37),(25+2*i,186+offset,34),
                 (31,192+offset,40),(28,196+offset,43)]
            if not i:pts=pts[:8]+[(19,184,39),(22,189,42)]
            locks.tuft(g,pts,2.36,moon,wt=curl,tilt=.523,n=8,r=32,depth=.884)
            g.line([(26,118,22),(31,129,33),(29,135,39),(25,142,40),(24,150,39)],
                   [.96,.74,.87,.42,.056],moon,n=5,r=12,wt=curl)
            if not i:
                for j in range(3):
                    pts=[(41,174,-5+j*3),(48,180,4+j*4),(44,191,20+j*3),
                         (39,197,36+j*3),(40+j*4,205,44+j*3),(32,215,47+j*3)]
                    locks.tuft(g,pts,7.44-j,silver,tilt=.691+j*.28,up=X,n=8,r=13)
    braid(g,silver,moon)


def braid(g,silver,moon):
    joints=[(42.4,184.31,-3),(43,193,51),(48,223,63),(56,249,68),
            (63,278,61),(67,313,49),(69,346,49),(71,375,61),(78,406,76)]
    keys=[]
    # The long section rests against the shoulder as the head turns.
    parent='Chest'
    for j,knot in enumerate(joints):
        name='Lock'+str(j)
        g.joint(name,knot,parent)
        keys.append((knot[1],name))
        parent=name
    wt=gradient(1,*keys)
    with g.part('Plait',wt):
        for j,(a,b) in enumerate(zip(joints,joints[1:])):
            u,v=V(a),V(b)
            m=axis(v-u,X if j==0 else Z)
            w=10.461 if j==0 else 12.781-j*.479
            for n in range(3):
                def piece(t):
                    f=tau*n/3+2.67*t+1.079*j
                    radius=(.671+.493*sin(t*pi))*w*.426
                    return u.lerp(v,t)+m@V((radius*sin(f),0,radius*cos(f)))
                path_=[piece(t) for t in (0.,.21,.49,.79,1.)]
                g.sweep(path_,[w*.39,w*.636,w*.719,w*.581,w*.377],
                        moon if n==0 else silver,n=7,r=10,twist=.914,up=m.col[2])
            if j in (0,1,2,3,4,6):
                with g.part(pos=v,rot=m,weight='Lock'+str(j+1)):
                    r=w*.931
                    g.loft([(-4,r*.921,r*.921),(-3,r,r),(2.81,r,r),(4,r*.904,r*.904)],
                           'brass',n=12,power=.971)
                    for h in (-2.621,2.621):
                        g.ring((0,h,0),r,.803,'gold',n=12,k=5)
        for j in range(5):
            n=j-2
            path_=[(70,376,61),(72+3*n,392,69),(79+4*n,406,76),
                   (75+5*n,419,78+n*3),(74+3*n,431+3*n,81+n*4),(78+n*5,437+2*n,84+3*n)]
            if j==4:path_=path_[:3]+[(94,411,76),(99,404,78)]
            locks.tuft(g,path_,5.9,silver if j!=1 else moon,tilt=n*.578,r=13,n=7,depth=.95)



def velvet(p,n,u,v,c):
    # Subdue the gold where a second folded edge occludes the inlay.
    value=np.clip(.716+c.mean(axis=2)*.611,.72,1.126)
    return value[...,None]*np.array([.128,.162,.301])


def ocean(p,n,u,v,c):
    hue=np.clip((c[...,1]-.143)*1.77,.16,.768)
    return np.array([.027,.211,.267])+hue[...,None]*np.array([.081,.213,.232])


def bodice(g):
    skin=Paint('skin','none',.924,1.61,1.078,filter=complexion,detail=.4)
    velvetcoat=Paint('blue','portrait',.963,1.293,1.172,filter=velvet,detail=1.064)
    wt=gradient(1,(253,'Chest'),(308,'Spine'),(352,'Pelvis'))
    with g.part('Bodice',wt):
        g.loft([(191,18,17,6),(198,33,23,5),(203,55,26,4),(211,67,28,2),
                (224,66,34,2),(239,56,39,4),(253,54,46,8),(267,52,43,9),
                (279,50,42,9),(297,44,36,9),(311,46,36,9),(333,44,37,8),(342,39,33,8)],
               skin,32,power=.91,
               warp=lambda p,t,a:p+D*(4.1*abs(sin(a))*step(.46,.13,t)))
        for s in SIDES:
            g.line(sx(s,[(1,218,32),(13,212,31),(28,210,29.24),(43,206,23),(57,208,16)]),
                   [.96,1.71,1.614,1.846,.31],skin,n=6,r=8)
        def neckline(v,t,a):
            v.y+=step(.537,.0,t)*(sin(a)*21.6+6.47*max(0.,-cos(a)))
            w=1.415*sin(11*a-3*t)+1.125*sin(5*a+8*t)
            v.x+=w*sin(a)
            v.z+=w*cos(a)
            v.z+=max(0,cos(a))**2*step(.76,.19,t)*(-3.731*exp(-(v.x/10)**2))
            return v
        shape=[(238,62,47,5),(241,62,48,5),(248,60,51,7),(258,58,56,8),
               (268,58,56.836,9),(279,56,54,8),(286,54,50,7),(294,54,46,4),
               (301,55,46,6),(312,55,45,6),(321,49,42,6),(341,42,34,6)]
        g.loft(shape,velvetcoat,n=42,power=.89,warp=neckline)
        cloth=g.groups[g.group][-1]
        profile=cloth.points
        for n in range(2):
            def ribbon(j,i,t,u):
                a=t*tau
                k=V(profile[0,j])
                outward=V((k.x,0,k.z-5)).normalized()
                return k+outward*(.91+1.66*sin(u*tau))+D*(4.6+5.46*signed(cos(u*tau),.617))
            if not n:
                g.patch(42,8,ribbon,Paint('brass','portrait',.717,1.944,1.094,filter=gilt),loop=True)
            else:
                g.patch(42,5,lambda j,i,t,u:ribbon(j,0,t,.25+.75)+
                        V((sin(u*tau)*1.11,cos(u*tau)-10.53,cos(u*tau))),'gold',loop=True)
        for side in (-1,1):
            # The blue-green silk gathers at the shoulder and feeds behind
            # the broad belt. Use the actual bodice contours for the folds.
            tree=Relief(cloth)
            coords=[(-30,231+6*(side<0)),(-27,246+4*(side<0)),(-17,266),(-5,290),(14,313),(37,326)]
            curve=[V((x,y,0.)) for x,y in coords]
            offset=Z*side
            def wrap(j,i,t,u):
                p=path(curve,t)
                m=10
                k=(i if i<=m else 2*m+1-i)/m
                direction=path(curve,min(1,t+.005))-path(curve,max(0,t-.005))
                p+=direction.cross(Z).normalized()*(k-.5)*lerpkeys([16,29,39,43,32,12],t)
                p.x=min(42.4,p.x)
                p.y=min(332.6,p.y)
                p.y=max(240.5+(p.x*.37)+6*(side<0),p.y)
                d=4.46+1.41*cos(k*5*pi+t)+1.137*sin(k*7*pi-2*t)-2.38*(i>m)
                return tree.pin(p,d,offset)
            g.patch(15,22,wrap,Paint('sea','fb',.883,1.391,1.111,filter=ocean),lining=True)
        # Cinch. Closely registered filigree across front and back.
        g.loft([(319,45,41,7),(322,48,42,7),(326,48,42,7),(336,46,41,7),
                (348,48.8,43,7),(351,47,42,7)],Paint('blue','all',.931,2.14,1.23),n=38,power=.873)
        for h in (322.3,347.1):
            g.ring((0,h,7),(48.,42.61),(1.2,1.78),'brass',n=32,k=6,power=.871)
        for n in range(9):
            def spiral(a,y):
                a+=n*tau/9
                return V((signed(sin(a),.873)*48.1,y,7+signed(cos(a),.873)*42.15))
            points=[(-.354,334),(-.239,329),(-.127,331),(.006,337),(.092,341),(.247,341),
                    (.314,335),(.248,329),(.163,331),(.214,335)]
            g.line([spiral(a,y) for a,y in points],[.943,1.761,2.079,1.033,.671],'brass',r=14,n=6)


def armsleeves(g):
    dermis=Paint('skin','fb',.924,1.333,1.043,filter=complexion,detail=.577)
    def tint(p,n,u,v,c):
        tone=np.clip((abs(p[...,0])-148)*.049,0,1)[...,None]
        return velvet(p,n,u,v,c)*(1-tone)+ocean(p,n,u,v,c)*tone
    cloth=Paint('blue','fb',.961,1.48,1.063,filter=tint)
    for i,s in enumerate(SIDES):
        k=str(i)
        names=arms(g,i,(28,213,3),(64,221,2),(149,227,-3),(233,225,2),(263,226,2))
        weight=rolling_arm(g,i,names,21)
        with g.part('Sleeves',weight,scale=(s,1,1)):
            g.sweep([(29,215,2),(49,217,2),(60,221,1),(70,221,1),(85,223,1),(99,225,0),(110,225,1)],
                    [17,20,23,22.633,18.963,17.119,12.41],dermis,
                    [18,23,24,24.681,21,19,15],n=16,r=14)
            def crease(v,t,a):
                v.y+=sin(6*a+5.14*t)*sin(pi*t)*1.131
                q=exp(-((t-.386)/.079)**2)
                v.y+=2.56*sin(89*t+a*1.6)*q
                v.z+=1.14*cos(4*a+t*8)*sin(t*pi)
                return v
            g.sweep([(97,225,0),(111,226,1),(128,227,0),(144,227,-2),(151,228,-2.61),
                     (157,227,-2),(169,226,-1),(185,227,0),(199,227,1),(215,225,2),(234,225,2)],
                    [17,18.176,16.9,15.65,14.86,15.54,16.87,15.821,13.43,11.548,10.22],
                    cloth,[19,18.62,17.76,16.76,16.14,16.33,16.785,15.12,14.68,13.353,12.76],
                    n=16,r=27,warp=crease)
            for x,y,z,r,d,h in ((100,225.36,0,18.46,19.71,2.59),(229.6,225,2,10.84,13.191,1.52)):
                g.ring((x,y,z),(d+.467,r+.383),(1.918,h),'brass',normal=X,n=18,k=6,wt=weight)
            g.oval((149,227,-3),(14.6,15.711,15.167),cloth,n=12,r=7,wt='Pronator'+k)
        hand(g,i,71.81,30.41,17.126,dermis,'skin',nail='brass',rich=True)



def skirts(g):
    g.joint('Gather',(0,358,5),'Pelvis')
    g.joint('Skirt',(0,457,5),'Gather')
    g.joint('Train',(0,556,5),'Skirt')
    g.joint('Sash',(0,419,60),'Gather')
    g.joint('Fringe',(0,523,78),'Sash')
    wt=gradient(1,(351,'Pelvis'),(426,'Gather'),(537,'Skirt'),(653,'Train'))
    sash=gradient(1,(351,'Pelvis'),(401,'Gather'),(464,'Sash'),(576,'Fringe'))
    def fold(p,t,a):
        f=step(.02,.84,t)
        k=15*a-.521*sin(6*a+1.6*t)-.54*t
        w=(cos(k)-.29*sin(2*k)+.1*cos(k*3.35))*(2.49+f*3.114)+1.08*sin(a*22+t)
        p.y+=step(.574,1.,t)*(5.43*sin(a*7+.72)+11*abs(cos(a)))
        return p+V((sin(a),0,cos(a)))*w
    def purple(p,n,u,v,c):
        tone=.286+.038*np.cos(87*u-.891*v+3.*np.sin(34*u))+.031*np.cos(144*u+v)
        return tone[...,None]*np.array([.367,.464,.957])
    with g.part('Gown',wt):
        profile=[(339,39,33,6),(344,45,38,5),(354,49,43,4),(375,59,46,2),
                 (397,66,50,-1),(426,72,54,-3),(479,79,61,-4),(536,91,67,-5),
                 (579,101,74,-6),(626,111,85,-6),(640,113,88,-6),(651,115,89,-6)]
        g.loft(profile,Paint('blue','all',.936,1.237,1.146,filter=purple),n=84,warp=fold)
        line=g.groups[g.group][-1].points[-1]
        def braid(j,i,t,u):
            v=V(line[j])
            h=V((v.x,0,v.z+6)).normalized()
            return v-D*(4.48+signed(cos(u*tau),.39)*5.82)+h*(.716+1.206*signed(sin(u*tau),.41))
        g.patch(84,6,braid,'brass',loop=True)
        for u in (-1,1):
            # Two layers of blue-green fabric below the outer blue gauze.
            with g.part(scale=(1,1,u)):
                drape(g,[(342,45,43,5),(356,58,51,3),(397,69,55,3),(453,83,66,2),
                         (506,86,74,0),(544,97,82,-1),(599,103,91,-2)],
                      [-.291,-.377,-.451], [.293,.387,.473],
                      Paint('sea','fb',.96,1.186,1.06,filter=ocean),wt=sash,r=13,n=17,folds=3,
                      depth=[1.54,3.519,5.243],wave=4,hem=lambda k,a:31*(k-.5),
                      trim=('brass',1.731),edge=('patina',.736))
    for i,s in enumerate(SIDES):
        k=str(i)
        g.joint('Panel'+k,(s*71,399,0),'Gather')
        with g.part('Peplos',scale=(s,1,1)):
            def texture(p,n,u,v,c):
                return velvet(p,n,u,v,c)*(.846+.072*np.cos(68.*u+3.1*v)+.089*np.sin(u*19-v))[...,None]
            silk=Paint('blue','all',.918,1.149,1.19,filter=texture)
            weight=gradient(1,(349,'Pelvis'),(399,'Gather'),(479,'Panel'+k))
            panels=[(341,47,45,6),(365,60,55,3),(393,76,59,-1),
                    (423,81,66,-2),(463,87,72,-2),(497,98,78,-3),(529,106,82,-5)]
            def hem(x,a):
                return -66*(2*x-1)**2+5*cos(31*x)
            def pleat(x,t,a):
                return (2.31*sin(32*t+4.1*a)+.63*cos(41*t+11*a))*step(.09,.578,t)*(1.32 if s<0 else .44)
            start=[.11 if i else -.114,.191,.297,.344]
            end=[pi-.14 if i else pi+.1,pi-.244,pi-.357]
            fit=drape(g,panels,start,end,silk,n=29,r=16,wt=weight,folds=5,depth=[1.76,3.61,4.118],
                      hem=hem,flare=pleat,trim=('gold',1.348),edge=('brass',1.093),fitted=True)
            # Miter the lowest band directly against the tessellated hem.
            def border(j,h,t,u):
                f=.973+.033*signed(cos(u*tau),.424)
                return fit(f,t,-.41-.503*sin(u*tau))
            g.patch(30,6,border,'brass',wt=weight)
            if not i:
                for edge in (0,1):
                    def fall(j,h,t,u):
                        k=.031+.029*signed(cos(tau*u),.419)
                        return fit(t,k if edge==0 else 1-k,-.303-.667*sin(tau*u))
                    g.patch(17,6,fall,'brass',wt=weight)


def quay(g):
    skin=Paint('skin','none',density=.911,filter=complexion,detail=.457)
    for i,s in enumerate(SIDES):
        thigh,knee,foot=legs(g,i,(31,389,3),(36,549,8),(39.2,688,0),(47.96,721,58))
        wt=gradient(1,(402,'Pelvis'),(469,thigh),(534,thigh),(565,knee),(677,knee),(692,foot))
        with g.part('Shins',wt,scale=(s,1,1)):
            g.loft([(385,24,27,3,31),(419,29,33,1,31),(454,26,29,3,32),(504,21,24,7,35),
                    (541,18,22,9,36),(562,16.9,22.72,6,36.4),(589,19.71,23.77,3,37),
                    (612,17.63,21.82,.1,37),(655,12.884,15.919,0,39),(676,11.616,14.611,0,39.2),
                    (690,12.523,14.62,.31,39.2),(699,13.31,18,3,39.9),(711,14.46,19,3,40),
                    (720,13.16,18.447,4,40.5),(723,11.1,14.71,4,40.1)],skin,n=14)
        with g.part('Sandals',foot,scale=(s,1,1)):
            g.sweep([(39,712,-16),(40,708,-7),(40,707,7),(41,707,17),
                     (43,711,27),(44.5,714,37),(46,716,47),(47,718,51)],
                    [6,12.72,14.04,14.617,14.661,16.16,16.91,13.65],skin,
                    [6,12.869,15.44,15.814,10.36,8.314,6.617,5.61],n=14,r=12,up=D)
            for j in range(5):
                x=(34.931,42.76,49.51,55.383,60.479)[j]
                w=(4.86,3.61,3.334,3.17,2.426)[j]
                z=(66.143,65.1,62.7,59.426,56.67)[j]
                g.oval((x,718.644+.234*j,(z+42)*.5),(w,4.219-j*.18,(z-42)*.5),skin,n=8,r=6,power=.819)
                g.oval((x,715.48+.274*j,z-4.631),(w*.681,.481,2.749),'patina',n=6,r=4,power=.761)
            g.sweep([(39,725,-19.8),(39.86,725,-13),(39.61,725,4),(42,725,17),(43,725,34),
                     (46.68,725,47),(47.41,725,58),(44.81,725,66.38),(43.82,725,68.526)],
                    [7,13.719,14.49,14.41,17.96,19.34,18.68,14.81,4.27],
                    'leather',4.938,up=D,power=.534,r=15,n=12)
            g.ring((39.22,677,0),(12.611,15.664),(1.916,4.317),'brass',power=.897,n=16,k=6)
            g.ring((39.2,684,0),(12.71,15.621),(1.413,1.471),'leather',power=.891,n=16,k=6)
            for a in SIDES:
                g.sweep([(40,708,-16.321),(40+a*11,702,-11),(40+a*12,697,0),(40+a*13.47,704,12),
                         (41+a*14.971,719,21)],3.81,'blue',1.414,up=X,n=6,r=9)
            for x,y,z,w in ((42,697,24,14.71),(45.61,708.86,42.617,17.39)):
                g.sweep([(x-w,724,z),(x-w,714,z),(x-.71*w,y+2,z),(x,y,z),
                         (x+.69*w,y+2,z),(x+w,714,z),(x+w,724,z)],4.57,'blue',1.746,n=7,r=11,up=Z)
            g.line([(39.2,675,16),(40,690,15.71),(42,696,24),(44,701.3,32),
                    (45.4,706.3,42.72),(46,710.21,48.43)],[2.391,2.521,2.11,1.718],'brass',n=6,r=11)
            g.jewel((45.4,705.27,43),3.49,'gold',normal=-D,n=6)



def shoulder(g):
    g.joint('Mantle',(-31,220,38),'Clav0')
    g.joint('Cover',(-54,202,4),'Clav0')
    cyan=plumage.vane((.064,.371,.416),(.99,.721,.291),.663,.911,1.08)
    blue=plumage.vane((.061,.149,.322),(.522,.784,.814),.786,.731,1.1)
    deep=plumage.vane((.043,.238,.322),(.378,.838,.937),.821,.781,.93)
    light=plumage.vane((.067,.387,.571),(.956,.779,.343),.337,.931,1.01)
    with g.part('Kingfisher'):
        for back in (False,True):
            with g.part(scale=(-1,1,-1 if back else 1)):
                weight='Cover' if back else 'Mantle'
                # Deep primary fan. Arc over the shoulder and flare at
                # the sides before the smaller, bright breast feathers.
                start=(31,222,38 if back else 49)
                for j in range(13):
                    u=j/12
                    a=-1.477+2.659*u
                    r=104+11.64*cos(3*u)
                    d=V((r*cos(a)*.924,81.97*sin(a),-14.139*sin(a)))
                    d.y=max(-38.,d.y*.623 if a<0 else d.y)
                    d.x+=9.7-17.113*u
                    origin=V(start)
                    origin.y+=5 if back else 0
                    end=origin+d
                    end.z=max(17.31,end.z-24.76-11*u)
                    mid=origin.lerp(end,.569)+V((3,-4.74,4.35))
                    plumage.guard(g,[origin+Z*2,mid,end],11.181+2.514*cos(u*3.67),
                                  (blue,deep,cyan,deep)[j%4],weight,twist=.516*u,n=7,r=7)
                for layer in range(3):
                    count=10-layer
                    for j in range(count):
                        u=(j+.21*layer)/(count-1)
                        a=-1.374+(2.276+.261*layer)*u
                        d=V(((93-24.381*layer)*cos(a)*(.982 if back else 1.),
                             (57-13.466*layer)*sin(a),-9+5*sin(a)))
                        if a<0:d.y*=.704
                        m=V(start)+Z*(1.381+4.676*layer)
                        paint=((deep,blue,cyan,blue),(cyan,deep,blue,deep),(light,light,cyan,light))[layer][j%4]
                        plumage.guard(g,[m,m+d*.167,m+d*.667+D*1.6+Z*5.87,m+d],
                                      11.6-layer*2.21,paint,weight,twist=.3*u,r=6)
        for j in range(9):
            u=(j-4)*.249
            start=V((-49,203,32*u))
            end=V((-131+11.131*sin(j*3),198+18.417*u*u,39*u))
            plumage.guard(g,[start,start.lerp(end,.58)-D*11.41,end],10.31,
                          (deep,blue,cyan)[j%3],'Cover',r=6,twist=1.617)
    for i,side in enumerate((1,-1)):
        origin=(-30,222,66 if not i else -54)
        with g.part('Sunclasp','Mantle' if not i else 'Cover',pos=origin,scale=(1,1,side)):
            g.oval((0,0,-3),(12.71,12.41,6.491),'brass',14,6)
            g.ring(O,11.43,1.134,'gold',normal=Z,n=17,k=5)
            for k in range(12):
                with g.part(rot=rz(k*pi/6)):
                    g.leaf([(0,0,3.8),(0,5.51,3.481),(0,11.512,.774)],2.041,'gilt',r=4,n=4)
            g.jewel((0,0,3.117),3.249,'gold',n=6)



def lantern(g):
    handle=V((-252,236.311,2.1))
    g.joint('Latch',handle,'Palm0')
    g.joint('Lamp',handle+D*29.91,'Latch')
    g.socket('Light',handle+D*81,'Lamp')
    g.socket('Flame',handle+V((0,81,36)),'Lamp')
    with g.part('Latch','Latch',handle):
        g.ring((0,14.894,0),(20.311,15.38),2.117,'brass',normal=Z,n=17,k=6,power=.529)
        g.ring((0,14.894,1.832),(20.311,15.38),.673,'gold',normal=Z,n=17,k=5,power=.529)
    with g.part('Riverlight','Lamp',handle):
        g.ring((0,30,0),(5,7.381),1.517,'gold',normal=X,n=13,k=6)
        g.loft([(33,3,3),(35,7,7),(36,11,11),(42,17,17),(46,16.3,16.3)],'gold',n=12,smooth=False)
        g.loft([(37,9,9),(43,16,16),(68,36,36),(74,35.6,35.6),
                (109,14.46,14.46),(126,2.54,2.54)],'mint',n=8,smooth=False)
        for h,r,w in ((43,15.91,2.188),(70,36.16,2.421),(112,14,1.861)):
            g.ring((0,h,0),r,w,'gold',n=8,k=6)
        for j in range(8):
            with g.part(rot=ry(j*pi/4)):
                g.line([(0,41,14.73),(0,70,36.374),(0,111,14.381),(0,127,2.476)],
                       [2.77,2.117,1.736,1.44],'brass',n=6)
                g.leaf([(0,70,37.11),(0,84,29.414),(0,98,22.017)],2.662,'gilt',n=4,r=4)
                if j==0:g.loft([(119,7,7),(126,6,6),(137,.2,.2)],'brass',n=6,smooth=False)
                if j%2==0:
                    g.jewel((0,70,37.463),6.87,'moon',n=4,depth=.423)
                    g.leaf([(0,70,38),(0,58,29),(0,46,19)],2.84,'gold',n=4,r=4)



def perform(p,t,clip):
    # The lamp is an offering, held quietly at the same height while
    # the player decides. The return is led by the eyes and elbow.
    a=tau*t
    idle=float(clip=='Idle')
    gift=float(clip=='Gift')
    breath=sin(a)*idle
    rise=cos(a)*idle
    motion=sin(2*a+.118)*idle
    lift=gift*step(.127,.481,t)*step(.961,.611,t)
    accept=gift*step(.031,.37,t)*step(.877,.531,t)
    dip=gift*pulse(t,.019,.137,.293)
    sweep=gift*pulse(t,.614,.771,.96)
    p.set('Pelvis',.453*rise,-4.717+1.516*breath+6.721*lift,
          -2.146+1.07*breath+2.059*lift,p=(.009+.007*breath-.013*lift,-.006-.012*dip-.004*rise,.004*lift))
    p.set('Spine',1.596-.741*breath+4.713*dip+1.979*lift,-4.74+1.81*rise-3.63*accept,1.336-.854*breath)
    p.set('Chest',-1.947-1.281*breath-3.286*lift,1.871*breath-6.44*accept,1.593+.536*motion-4.113*lift)
    p.legs(dz=.029)
    p.set('Neck',-1.06+.738*breath+3.341*dip+2.234*sweep,3.98+1.23*motion+4.31*lift,.519*rise)
    glint=idle*pulse(t,.48,.596,.833)
    p.set('Head',-3.29+1.82*rise+2.71*glint+5.73*dip+2.38*accept-2.62*lift+4.73*sweep,
          6.37+3.71*motion-9.76*glint+7.61*accept-5.17*lift+3.748*sweep,
          -2.431-.814*motion-2.41*glint+4.37*lift)
    wink=idle*(pulse(t,.131,.147,.179)+pulse(t,.679,.697,.733))
    blink(p,wink+gift*(pulse(t,.073,.103,.154)+pulse(t,.646,.674,.731)),4.081)
    for i,s in enumerate(SIDES):
        k=str(i)
        p.set('Brow'+k,z=s*(1.281+1.96*motion+3.16*accept+2.09*lift),
              p=(0,.000411*rise+.00171*glint+.001216*lift,0))
        p.set('Curl'+k,2.1*motion+3.046*breath-5.23*dip+3.18*lift,
              1.7*breath+1.6*rise+4.65*lift,s*(2.14*rise+3.17*glint))
        p.set('Coin'+k,3.932*rise+4.17*glint-6.71*lift+13.13*sweep,
              -5.14*motion+4*s*breath,3.14*motion+6.351*lift-8.388*sweep)
    p.set('Lip',.65*breath+1.72*lift,p=(0,.000469*breath+.000381*lift,.00012*lift))
    p.set('Crown',.537*rise-1.586*lift-.79*sweep,0,.472*motion)
    for j,f in enumerate(DROPS):
        lag=idle*sin(2*a+.41*sin(f))
        sway=idle*cos(a+f*.391)
        p.set('Toll'+str(j),4.381*lag+2.16*sway-5.71*dip+6.086*sweep,
              sin(f)*3.147*lag+11.46*lift,2.72*sway+3.4*lag+5.42*accept-7.944*sweep)
    # Shoulder line, loose wrist and the two free pendula of the lamp.
    p.set('Clav0',-1.33-1.89*lift,2.794+1.45*breath+6.463*lift,-2.14-1.68*motion-4.91*lift)
    p.arm(0,(.331+.044*breath-.076*lift,-.153+.046*motion+.188*lift-.069*dip,.739+.037*rise+.062*lift),
          (.531,-1.02,-.16),-.04,(3.7,-6.11+4.12*lift,-12.31-2.18*rise))
    p.grip(0,.981,1.54)
    thumb=V((-.409*71.81,-.254*17.126,.239*30.41))
    p.set('Thumb0',rot=thumb.rotation_difference(V((-26.,-15.,7.41))))
    p.set('Latch',y=90)
    p.place('Lamp',rotation=q(2.81*breath+2.17*rise+7.82*sweep-4.81*lift+3.46*dip,
                              -11.77+8.617*rise+9.759*accept,4.14*motion+2.36*dip-4.311*lift+2.11*accept))
    p.set('Clav1',1.31+1.7*breath,-1.597-1.17*motion-5.79*accept,1.3+1.73*breath+3.399*lift)
    p.arm(1,(.329+.036*rise-.195*lift+.137*accept+.101*sweep+.078*idle*pulse(t,.383,.61,.812),-.876+.031*motion+.609*lift+.093*accept,
             .229-.041*breath+.344*lift+.231*accept+.17*dip),
          (.641,-.534,-.384),-23.4-71*lift-19.66*accept,(-2.87+4.731*breath,-4.22-16.73*lift,7.77+4.551*motion+5.55*accept))
    p.grip(1,.231+.072*motion+.11*dip-.168*lift,4.37+3.847*lift)
    p.set('Mantle',-1.937*breath+6.471*lift,-1.13+3.71*rise-8.486*lift,3.44+2.17*motion+4.72*lift)
    p.set('Cover',2.141*breath+3.343*accept,2.43*rise-3.22*lift,-2.37+1.571*motion+3.711*lift)
    # The braid's length is carried by the shoulder. Counter the head
    # before adding progressively delayed motion toward the end.
    p.place('Lock0',rotation=p.world('Chest')[0]@q(-1.27*breath-2.11*lift,1.413*rise,1.66*motion))
    for j in range(1,9):
        loose=idle*sin(2*a-.707*j)
        sail=idle*sin(a-.51*j)
        p.set('Lock'+str(j),(.921*sail-.741*loose+1.017*accept+1.436*sweep)*(.338+.008*j*j),
              2.118*loose-3.137*lift+1.117*sweep,
              (.681*sail+1.068*loose+2.51*accept-1.39*lift)*(.338+.008*j*j))
    p.set('Gather',-.617*breath-1.17*lift,-1.61*motion-3.741*lift,1.284-1.19*rise)
    p.set('Skirt',.473*motion+1.269*lift,-1.17*breath+2.83*lift,.909*rise)
    p.set('Train',-.4*breath+1.683*sweep,3.48*rise+4.89*sweep,1.74*breath-3.671*lift)
    p.set('Sash',-2.831-.941*motion-2.33*lift,1.937*rise-2.61*sweep,.831*rise)
    p.set('Fringe',-2.11-2.41*rise-2.11*sweep,4.47*motion+3.681*lift,-3.18*motion+4.17*lift)
    for i,s in enumerate(SIDES):
        p.set('Panel'+str(i),.71*rise-.551*lift,-.951*breath+2.46*accept,s*(1.51+.84*motion+2.39*lift))


def make():
    g=base()
    visage(g)
    hat(g)
    hair(g)
    bodice(g)
    armsleeves(g)
    skirts(g)
    quay(g)
    shoulder(g)
    lantern(g)
    for name,length in (('Idle',4.8),('Gift',2.86)):
        g.clips[name]=length,lambda p,t,name=name:perform(p,t,name)
    return g
