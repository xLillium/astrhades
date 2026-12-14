"""The Watchful Seal. Register a moving amethyst in the clawed socket
of a rooted monument. The two sides of the gem are intentionally different.
"""
from forms import *
from animation import pulse, value
from enamel import Relief

FOCUS=V((0,155,0))
SECTORS=((-27,18),(22,55),(61,102),(102.8,148),(151,202),(205,236),
         (238,286),(294,329))


def register():
    g=Studio("ward",660,59,606,2.2,45000)
    g.radius=.616
    g.joint('Stone',(0,606,0),'Root')
    g.joint('Lift',FOCUS,'Root')
    g.joint('Eye',FOCUS,'Lift')
    g.joint('Nimbus',FOCUS,'Lift')
    g.socket('Breast',(0,334,47),'Stone')
    g.socket('Focus',FOCUS+Z*42,'Eye')
    g.socket('Pupil',FOCUS+Z*45,'Eye')
    g.socket('Gem',FOCUS,'Eye')
    g.socket('Axis',FOCUS,'Nimbus')
    return g


def chipped(g,levels,amount,paint='basalt',sides=6):
    # A chamfered octagon. Width of front kites varies independently of
    # depth. Interrupt the silhouette with chips that span two edge loops.
    def surface(j,i,t,u):
        y,r,w=levels[j]
        v,h=divmod(i,sides)
        coords=((-w,r),(w,r),(r,w),(r,-w),(w,-r),(-w,-r),(-r,-w),(-r,w))
        a,b=coords[v],coords[(v+1)%8]
        s=(.334/sides if not h else h/sides)
        if h==sides-1:s=1-.31/sides
        p=V((blend(a[0],b[0],s),0,blend(a[1],b[1],s)))
        k=i*9.137+j*2.175
        score=cos(k)*cos(i*4.5546+j*.61)
        chip=amount*(.283+.296*cos(k+.39)+max(0.,score-.361)**1.17*3.71)
        p-=p.normalized()*chip
        p.y=y+.47*chip*cos(i*7.82-j*.841)*(0 if y==606 or y==268 else 1)
        return p
    g.patch(len(levels),sides*8,surface,paint,smooth=False)
    return g.groups[g.group][-1]


def linework(g,surface,xy,w=1.38,patina='brass',shadow=True):
    # Planar miter joints preserve the corners of the seal. Cut a dark
    # border into the stone and set a beveled metal ribbon within it.
    xy=[V((x,y,0.)) for x,y in xy]
    rows=[]
    for j,p in enumerate(xy):
        a,b=xy[max(0,j-1)],xy[min(len(xy)-1,j+1)]
        m,n=(p-a).normalized(),(b-p).normalized()
        slope=(m+n).normalized()
        edge=Z.cross(slope)
        edge/=max(.52,slope.dot(n if j<len(xy)-1 else m))
        rows.append((p,edge))
        cuts=int((b-p).length//22)
        for k in range(cuts):
            rows.append((p.lerp(b,(k+1)/(cuts+1)),Z.cross(n)))
    inv=g.rotation.inverted()
    normal=g.rotation@Z
    def inlay(j,i,t,u):
        p,edge=rows[j]
        inset=((1,.056),(.659,.563),(-.659,.563),(-1,.056),(-.84,-1.),(.84,-1.))[i]
        q=g.at(p+edge*(width*inset[0]))
        v=surface.pin(q,layer+height*inset[1],normal)
        return inv@(v-g.origin)
    if shadow:
        width=w*1.781
        layer,height=.26,1.7
        g.patch(len(rows),6,inlay,'onyx',smooth=False)
    layer,height=1.21,1.94
    width=w
    g.patch(len(rows),6,inlay,patina,smooth=False)


def pedestal(g):
    ash=Paint('basalt','all',.894,.914,1.261,detail=1.41)
    with g.part('Plinth','Stone'):
        chipped(g,[(573,99,53),(577,105,58),(585,109,60),(602,111,62),(606,109,61)],2.26,ash,10)
        chipped(g,[(568,91,47),(570,93.61,48),(577,94,49),(578,94,49)],.38,'onyx')
        chipped(g,[(572,95.3,49.7),(573,96.2,50),(576,96,50),(577,94.68,49)],.171,'brass')
        chipped(g,[(557,84,47),(560,89,51),(570,94,49),(573,92.63,49)],1.43,ash,9)
        chipped(g,[(542,72,41),(545,76,43),(556,79,44),(558,76,44)],1.2,ash,8)
    def face(p,n,u,v,c):
        # The contrasting inlay is built as relief below. Knock back stray
        # edge gold and weather the exposed facets.
        a=np.clip((c[...,0]-c[...,2]-.016)*5,0,1)[...,None]
        return c*(1-a)+np.array([.177,.157,.194])*a
    with g.part('Monolith','Stone'):
        ore=Paint('basalt',('front','back','right'),.858,1,1.118,filter=face,detail=1.1)
        pillar=chipped(g,[(268,1,.6),(276,21,15),(292,37,28.27),(301,37,28.12),(335,42,30),
                          (380,49,32),(401,51,34),(420,53,35),(452,55,36),(499,59,39),
                          (513,61,40),(538,66,42),(548,67,43)],.718,ore,8)
        relief=Relief(pillar)
        cap=chipped(g,[(488,58,37),(491,63,38),(503,65,41),(507,62,40)],.616,ash)
        # Cut inverted chevrons into the waist of the monument.
        for j,row in enumerate(cap.points):
            for p in row:
                p[1]+=33*clamp(1.11-min(abs(p[0]),abs(p[2]))*.025)**1.16
    with g.part('Inlay','Stone'):
        for index in range(4):
            with g.part(rot=ry(index*pi*.5)):
                for s in SIDES:
                    def cut(coords,*args):
                        linework(g,relief,[(x*s,y) for x,y in coords],*args)
                    if index%2:
                        cut([(0,401),(22,419),(25,482)],1.584)
                        cut([(0,449),(24,466)],1.364)
                        cut([(0,528),(31,502),(33,541)],1.68)
                        cut([(26,440),(27,473)],.59,'patina',False)
                        continue
                    cut([(0,310),(15,291),(8,277)],1.399,'gold')
                    cut([(0,324),(25,294)],1.4)
                    cut([(15,306),(25,320)],1.043)
                    cut([(10,313),(26,336),(11,352),(0,371)],1.469)
                    cut([(0,322),(10,336),(0,348)],1.124)
                    cut([(0,354),(17,336),(6,318)],1.182)
                    cut([(0,393),(13,364),(24,349),(28,406),(17,418),
                         (28,432),(28,446),(24,450),(26,502),(8,522),(6,541)],1.52)
                    cut([(0,409),(5,401),(0,393)],1.24,'gold')
                    cut([(4,383),(14,367),(26,358)],1.09)
                    cut([(14,367),(19,387),(9,401),(18,414)],1.21)
                    cut([(0,441),(9,418),(0,409)],1.373,'gold')
                    cut([(0,430),(12,402),(7,388)],1.093)
                    cut([(14,446),(19,441),(14,432),(9,442),(9,487),(21,501)],1.27)
                    cut([(0,508),(13,493)],1.02,'patina')
                    cut([(0,508),(9,519)],1.32)
                    cut([(22,545),(24,527),(39,514)],1.34)
                if index%2==0:
                    g.jewel((0,335,43),3.7,'amethyst',n=4)
                    g.jewel((0,401,52),2.71,'patina',n=4)



def talons(g):
    # Every projecting spur has a jagged spine, small outer scutes and a
    # separate obsidian nail set into the last articulated knuckle.
    def patinate(p,n,u,v,c):
        shade=np.minimum(c.mean(axis=2),.351)
        return (.767*shade[...,None]+.204*c)*np.array([.957,.969,1.088])
    bed=Paint('basalt','fb',.909,.936,1.26,filter=patinate)
    nail=Paint('onyx','fb',.777,1.069,1.104,filter=patinate,detail=1.46)

    def ebon(v,t,a):
        return v+V((sin(a*2.7+t*16)*sin(a),.7*sin(a*3+9*t),cos(a*3-t*4)))*.673
    def bone(pts,radii,depths=None,r=8,n=9):
        g.sweep(pts,radii,bed,depths,r=r,n=n,twist=.476,warp=ebon,power=.854,smooth=False)
    for i,s in enumerate(SIDES):
        k=str(i)
        with g.part('Rootstone','Stone',scale=(s,1,1)):
            bone([(44,391,0),(49,362,0),(62,338,0),(57,315,0),(77,284,0),(100,273,0),(122,238,0)],
                 [2.67,10,16.3,12.41,19.41,14.54,10.87],[5,18,26,23,27,17,11],r=15,n=11)
            for u in SIDES:
                with g.part(scale=(1,1,u)):
                    bone([(41,374,4),(48,351,18),(43,319,17),(59,291,25),(79,277,19),(93,275,14)],
                         [1,8.36,10.1,14.6,16.21,6],r=10)
                    bone([(33,309,14),(50,285,22),(68,282,31),(94,269,51)],
                         [7.6,11.86,8.69,9.24],r=9)
                    bone([(53,328,1),(61,341,5),(67,341,4),(73,331,.1)],
                         [7,10.17,6.6,.167],r=6)
                    g.line([(45,330,25),(55,309,33),(72,294,31),(81,284,24)],
                           [.37,1.41,1.113,.13],'ash',r=6,n=5)
        for j,(z,x,y) in enumerate(((0,128,236),(76,89,247),(-72,95,241))):
            a=k+str(j)
            z0=[0,39,-42][j]
            base=(s*x,y,z)
            top=((129,198,0),(78,219,85),(97,204,-89))[j]
            end=((108,152,0),(51,193,89),(69,179,-99))[j]
            g.joint('Curl'+a,base,'Stone')
            g.joint('Nail'+a,mirror(s,top),'Curl'+a)
            if j==0:g.socket('Hand'+k,mirror(s,end),'Nail'+a)
            with g.part('Spurs','Stone',scale=(s,1,1)):
                bone([(71,288,z0*.42),(98-j*5,273,z0),(x-7,y+11,z*.941),(x,y,z)],
                     [6.8,15.14,9.41,11.48],r=10)
                g.oval((x,y,z),(11.77,10.74,11.47),bed,n=9,r=5,warp=None,smooth=False,power=.681)
            with g.part('Knuckles','Curl'+a,scale=(s,1,1)):
                bone([(x,y+1,z),(x+(top[0]-x)*.371,y-15,blend(z,top[2],.54)),top],
                     [9,11.943,8.831,7.23,9.62,8.161],r=8)
                for side in (-1,1):
                    g.line([(x-2,y+3,z+9.3*side),(x-1.6,y-9,blend(z,top[2],.316)+10.5*side),
                            (top[0]-.21,top[1]+4,top[2]+7*side)],
                           [1.681,2.733,.14],'slate',n=5,r=6)
                g.oval(top,(9.974,7.166,9.43),'onyx',n=9,r=5,power=.725,smooth=False)
            with g.part('Nails','Nail'+a,scale=(s,1,1)):
                mid=V(top).lerp(V(end),.447)
                mid.y-=3.93
                mid.x+=4.34
                pts=[top,mid,end]
                g.sweep(pts,[8.6,10.1,7.56,6.16,4.36,2.318,.181],nail,n=10,r=10,twist=-.417,
                        power=.81,smooth=False)
                g.sweep([V(top)+V((-5,0,6.733)),mid+V((-2.77,0,5.641)),V(end)],
                        [1.24,2.2,1.1,.19],'slate',n=6,r=8,smooth=False)



def segment(f,r,z=0):
    return FOCUS+V((sin(f)*r,-cos(f)*r,z))


def aureole(g):
    # Sections seat on a recessed, purple inner rim. Separate shell and
    # cartouche surfaces expose engraved edges even in rear profile.
    liner=[(-11,-9),(-10,1),(-9,9),(-6,10),(3,10),(8,9),(8,-9),(6,-10),(-6,-10)]
    block=[(-12,-10),(-12,10),(-8,13.16),(8,13.16),(12.47,8.29),
           (12.47,-8.29),(8,-13.16),(-8,-13.16)]
    def age(p,n,u,v,c):
        tint=np.clip((c[...,0]-c[...,2]-.033)*7,0,1)[...,None]
        return tint*c+(1-tint)*np.array([.569,.388,.227])
    metal=Paint('brass','fb',.854,1.15,1.236,filter=age)
    for k,(begin,end) in enumerate(SECTORS):
        a,b=radians(begin),radians(end)
        key='Halo'+str(k)
        g.joint(key,segment((a+b)*.5,83),'Nimbus')
        with g.part('Eclipse',key):
            def arc(j,i,t,u):
                x,z=pattern[i]
                t0=(t*12-1.0)*.1
                cut=((cos(i*3.1+k*.77+j)*1.4+.12*x*sin(1.7*k))*(1-step(.002,.216,min(t,1-t))))
                if j in (0,12):
                    x*=.893
                    z*=.79
                return segment(blend(a,b,t+cut/83/(b-a)*.392),83.39+x+.21*cos(t0*7+k),z)
            pattern=liner
            g.patch(13,len(liner),arc,'indigo',smooth=False)
            pattern=block
            g.patch(13,len(block),arc,metal,smooth=False)
        with g.part('Relief',key):
            for side in SIDES:
                r0=83.39
                def carve(points,r,n,rim='gold'):
                    g.line([segment(blend(a,b,f),r0+offset,side*13.408) for f,offset in points],
                           r,rim,n=6,r=n,smooth=False)
                for edge in (-1,1):
                    carve([(t,edge*7.82) for t in (.055,.29,.5,.71,.945)],.99,8,'gold')
                for leaf in (-1,1):
                    def band(coords,*args):
                        carve([(.5+leaf*t,y) for t,y in coords],*args)
                    band([(.443,.0),(.366,4.41),(.236,4.93),(.121,1.098),(.051,-5.844)],
                         [.34,1.12,1.42,1.24,.767],10)
                    band([(.391,3.8),(.429,-1.7),(.322,-5.38),(.219,-4.43),
                          (.201,-1.08),(.248,.948),(.266,-1.46)],[.93,1.33,1.11,1.071,.41],14)
                    band([(.147,6.595),(.054,1.73),(0,-2.889)],[.52,1.37,.916],5,'gilt')
            g.jewel(segment(.5*(a+b),86.949,13.269),2.443,'patina',n=4)
            g.socket('Shard'+str(k),segment((a+b)*.5,84.86,14),key)


def amethyst(g):
    # Stagger the facets around a decagonal table. Reflect the closed
    # rear study onto all gemstone planes. The front iris remains mobile.
    with g.part('Watchstone','Eye',pos=FOCUS):
        def crystal(j,i,t,u):
            lat=(t-.5)*3.017
            lon=u*tau+(.193 if j%2 else 0)
            r=41.37+cos(3.579*i-.42*j)*.876
            return V((r*sin(lon)*cos(lat),r*sin(lat),r*cos(lon)*cos(lat)))
        g.patch(9,12,crystal,Paint('amethyst','back',.989,2.14,.795),smooth=False)
    for i,s in enumerate(SIDES):
        k=str(i)
        g.joint('Iris'+k,FOCUS,'Eye')
        with g.part('Iris','Iris'+k,pos=FOCUS,scale=(s,1,1)):
            def glint(x,y,d):return V((x,y,sqrt(max(0,42.167**2-x*x-y*y))+d))
            for width,height,depth,thickness,color in ((19.76,55.25,-1.06,1.37,'amethyst'),
                                                        (13,48,.23,1.2,'magic')):
                # The elliptical glass is sunk into its setting.
                def lens(j,i,t,u):
                    r=sin(t*pi*.972+.031)**.841
                    return glint(r*(.49+.51*cos(u*tau))*width,height*(t-.5),
                                 depth+thickness*r*sin(u*tau))
                g.patch(18,10,lens,color,smooth=False)
            for n in range(13):
                a=(n-6)*.1989
                y=sin(a)*21.379
                x=.733*cos(a)*13
                l=21.5+3.717*sin(n*3.76)
                outer=glint(l*cos(a),l*1.164*sin(a),-.166)
                middle=glint(x*1.18,y*1.048,.541)
                g.leaf([glint(x,y,.76),middle,outer],
                       1.316+.547*cos(2.917*n),'magic' if n%4==0 else 'amethyst',r=4,n=4)
            g.sweep([glint(x,y,1.727) for x,y in ((.09,-21.71),(3.9,-8.5),(4.631,-1.7),(3.71,7),(.1,21.72))],
                    [.1,.591,1.14,1.42,.97,1.26,.07],'magic',n=6,r=16)
    with g.part('Slit','Eye',pos=FOCUS):
        # The dark centre remains continuous as the refracted streaks part.
        def slit(j,i,t,u):
            a=u*tau
            r=sin(t*pi*.959+.064)**.971
            return glint(cos(a)*4.529*r,43*(t-.5),1.334+sin(a)*1.881)
        g.patch(25,10,slit,'void',smooth=True)
        g.oval((-1.764,-7.13,44.247),(.811,2.24,.553),'amethyst',7,5)



def perform(p,t,clip):
    # The roots are still. The eye follows a different path from its frame,
    # with a moment of near stillness just before the lash of violet light.
    a=t*tau
    rest=float(clip=='Idle')
    appear=float(clip=='Arrive')
    cast=float(clip=='Hex')
    fall=float(clip=='Fall')
    breath=rest*sin(a)
    flick=rest*(pulse(t,.277,.297,.392)-.603*pulse(t,.659,.687,.813))
    form=appear*(1-step(.053,.624,t))
    surround=appear*pulse(t,.384,.591,.927)
    wind=cast*pulse(t,.018,.411,.528)
    snap=cast*pulse(t,.447,.517,.65)
    recoil=cast*pulse(t,.515,.656,.879)
    collapse=fall*step(.19,.997,t)
    breakage=fall*step(.048,.931,t)
    p.set('Lift',p=(0,.021*breath+.173*form+.036*surround+.064*wind-.016*snap+.037*recoil+.223*breakage-.091*collapse**2,0))
    p.set('Eye',7.46*breath+4.113*rest-15.138*wind+10.163*recoil-42.36*form+112*collapse,
          11.36*rest*sin(2*a+.144)+7.139*flick+41.61*form+17*collapse,
          4.354*breath-3.676*wind+15*breakage,p=(0,.01*rest*cos(a),-.051*wind+.083*snap-.022*recoil))
    spin=29.3*breath+cast*value(t,(0,0),(.392,-24.19),(.639,57.16),(1,0))
    p.set('Nimbus',3.611*breath+4.51*recoil,3.141*breath-13.716*wind+3.46*snap,
          spin+74*form-9.14*surround+37*breakage)
    for k,(begin,end) in enumerate(SECTORS):
        u=(begin+end)*.5
        angle=radians(u)
        r=(.005+.0046*sin(2*a+u))*rest+.019*wind+.023*snap+.005*recoil+.031*form
        side=1 if k%2 else -1
        castoff=fall*step(k*.014,.836+.018*k,t)
        scatter=fall*step(.211+.009*k,.864+.017*k,t)
        rise=fall*step(.046,.669,t)*(.184+.262*max(0.,-cos(angle+radians(37))))
        r+=.076*castoff
        swing=sin(a+angle)
        p.set('Halo'+str(k),side*(2.41*rest*swing+4.64*wind+9.4*snap+14.47*form+67*castoff),
              side*(1.71*rest*swing+4.11*snap+21.64*form+64*castoff),
              side*(1.261*wind+1.81*snap+4.74*form+35*castoff),
              p=(r*sin(angle),r*cos(angle)+.312*castoff-.058*collapse**2+rise,
                 side*(.008*rest*swing+.041*wind+.011*recoil+.088*form+.426*scatter)))
    for i,s in enumerate(SIDES):
        k=str(i)
        p.set('Iris'+k,y=s*(1.136*abs(flick)+.713*breath+3.496*wind-1.727*snap+4.869*form+19*collapse))
        for j in range(3):
            idx=k+str(j)
            twine=rest*sin(a+1.319*j+s*.48)
            open_=1.772*twine+3.14*wind+7.61*snap-2.74*recoil+6.143*form+32*breakage
            p.set('Curl'+idx,.271*open_*(1 if j==1 else -1),0,-s*open_*.481)
            p.set('Nail'+idx,-.238*open_*(1 if j==1 else -1),0,-s*open_)


def make():
    g=register()
    pedestal(g)
    talons(g)
    aureole(g)
    amethyst(g)
    for name,length in (('Idle',6.),('Arrive',.78),('Hex',2.4),('Fall',.58)):
        g.clips[name]=length,lambda p,t,name=name:perform(p,t,name)
    return g
