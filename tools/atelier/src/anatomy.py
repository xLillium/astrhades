"""Biped landmarks. Each model supplies its own longitudinal profile and
joint centres, in the coordinates of the approved front and side drawings.
"""
from forms import *


def trunk(g,hips,spine,chest,neck,head,focus):
    parent='Root'
    for name,p in zip(('Pelvis','Spine','Chest','Neck','Head'),(hips,spine,chest,neck,head)):
        parent=g.joint(name,p,parent)
    g.socket('Focus',focus,'Head')


def legs(g,i,hip,knee,ankle,toe):
    s=SIDES[i]
    parent='Pelvis'
    names=('Thigh'+str(i),'Shin'+str(i),'Foot'+str(i))
    for name,p,end in zip(names,(hip,knee,ankle),(knee,ankle,toe)):
        parent=g.joint(name,mirror(s,p),parent,tail=mirror(s,end))
    return names


def arms(g,i,clav,shoulder,elbow,wrist,knuckle):
    s=SIDES[i]
    parent='Chest'
    names=('Clav'+str(i),'Arm'+str(i),'Elbow'+str(i),'Palm'+str(i))
    for name,p,end in zip(names,(clav,shoulder,elbow,wrist),(shoulder,elbow,wrist,knuckle)):
        parent=g.joint(name,mirror(s,p),parent,tail=mirror(s,end))
    g.socket('Hand'+str(i),mirror(s,knuckle),parent)
    return names


def hand(g,i,length,width,depth,paint,skin,*,nail='onyx',claws=0,rich=False,knuckle=0):
    """Metacarpal volume, tendon ridges, thumb saddle and three phalanges.
    Work in lengths to keep the circular cross sections normal to each digit.
    """
    s=SIDES[i]
    joint='Palm'+str(i)
    p=g.bones[joint][0]
    h=depth/length
    w=width/length
    def m(x,y,z):return V((x,y*h,z*w))
    with g.part('Hands',joint,p,scale=(length*s,length,length)):
        g.sweep([m(-.052,0,0),m(.081,.007,0),m(.19,.012,0),m(.32,-.022,.008),
                 m(.391,-.014,-.011),m(.453,.028,-.016),m(.484,.047,-.034)],
                [n*h for n in (.414,.442,.492,.462,.421,.312,.139)],paint,
                [n*w for n in (.381,.392,.445,.507,.498,.462,.346)],n=14,r=12,power=.803)
        # Thenar pad and angled thumb. The last two digits arc in first.
        g.sweep([m(.079,.037,.134),m(.156,.141,.227),m(.232,.173,.341),m(.339,.219,.398)],
                [n*h for n in (.187,.387,.401,.221)],skin,[n*w for n in (.101,.223,.201,.096)],n=9,r=6)
        g.joint('Thumb'+str(i),m(.237,.193,.347),joint,tail=m(.452,.382,.584))
        with g.part(weight='Thumb'+str(i)):
            g.sweep([m(.21,.125,.318),m(.352,.231,.501),m(.469,.335,.591),
                     m(.59,.409,.591),m(.646,.447,.586)],[n*h for n in (.24,.301,.252,.226,.139)],
                    skin,[n*w for n in (.136,.156,.121,.113,.077)],n=9,r=8,power=.863)
            g.leaf([m(.495,.216,.661),m(.583,.257,.683),m(.656+.036*claws,.444,.641)],
                   .077*w,nail,thick=.724,n=6,r=4,up=D)
        for j in range(4):
            u=(.34-.223*j)
            spread=(1.5-j)*.025
            start=m(.464-.014*j,.004+.027*abs(j-1),u)
            end=(.964,1.,.959,.861)[j]
            fingertip=m(end,.275+.03*j+knuckle,u+spread)
            mid=blend(start,fingertip,.49)
            mid.y-=.036*h
            a=g.joint(f'Digit{i}_{j}',start,joint,tail=mid)
            b=g.joint(a+'End',mid,a,tail=fingertip)
            r=(.99,1,.97,.905)[j]*w
            g.oval(start,(.129*r,.221*r,.121*r),skin,8 if rich else 6,5,power=.84)
            with g.part(weight=lambda t,_:bind(a,b,step(.284,.638,t))):
                g.sweep([start-X*.044,start.lerp(mid,.26)-D*.014,mid,
                         mid.lerp(fingertip,.238)+D*.012,
                         mid.lerp(fingertip,.798),fingertip],
                        [r*x for x in (.167,.181,.135,.154,.127,.109,.081,.061)],skin,
                        [r*x for x in (.111,.124,.099,.103,.096,.091,.064)],
                        n=9 if rich else 7,r=9,power=.854)
                g.leaf([mid.lerp(fingertip,.51)-D*.146*r,fingertip-D*.114*r-X*.019,
                        fingertip+X*(.019+.102*claws)+D*(.12*claws-.038)*h],
                       .073*r,nail,n=6,r=4,thick=.784,up=D,wt=b)
                if rich:
                    g.sweep([m(.128,-.36,u*.713),m(.274,-.423,u*.903),
                             m(.394,-.368,u*.983),m(start.x,-.14,u)],
                            [r*x for x in (.024,.042,.053,.077,.064)],skin,
                            [r*x for x in (.014,.055,.083,.089,.059)],n=6,r=6,wt=joint)
                    g.oval(mid,(.146*r,.158*r,.112*r),skin,8,4,wt=a)


def weight_arm(names,s,shoulder,elbow,wrist,spread=19):
    a,b,c,d=names
    def wt(t,p):
        x=s*p.x
        if x<shoulder+spread:return bind(a,b,step(shoulder-spread,shoulder+spread,x))
        if x>elbow+spread:return bind(c,d,step(wrist-spread*.43,wrist+spread*.43,x))
        return bind(b,c,step(elbow-spread*.778,elbow+spread*.778,x))
    return wt


def rolling_arm(g,i,names,spread=18):
    """Skin the proximal forearm to the untwisted bone and the wrist to
    the palm. Keeps the elbow rounded on characters with bare arms."""
    a,b,c,d=names
    s=SIDES[i]
    shoulder,elbow,wrist=[abs(g.bones[n][0].x) for n in (b,c,d)]
    helper=g.joint('Pronator'+str(i),g.bones[c][0],c,tail=g.bones[c][0].lerp(g.bones[d][0],.54))
    def wt(t,p):
        x=s*p.x
        if x<shoulder+spread:return bind(a,b,step(shoulder-spread,shoulder+spread,x))
        if x<elbow+spread*.71:return bind(b,helper,step(elbow-spread*.71,elbow+spread*.71,x))
        if x>wrist-7:return bind(c,d,step(wrist-7,wrist+7,x))
        return bind(helper,c,step(elbow+spread*.71,wrist-7,x))
    return wt


def ribbon(g,pts,width,depth,shade,*,up=Z,folds=3,tilt=0,rag=0,flute=.42,n=20,r=None,**kw):
    """A closed, pleated and slightly irregular length of fabric."""
    def folds3(u,v,t,a):
        roll=(.63*sin((u+t*.083)*pi*folds+.348*sin(u*8+t*4))
              +.27*cos((u-t*.23)*pi*(folds+2))+.1*sin(t*9+u*3))
        return u,v*.47+roll*flute-u*u*.346
    def fray(v,t,a):
        sea=(.59*sin(5*a+1)+.26*sin(9*a-.3)+.15*cos(17*a))
        v.y+=rag*(sea-abs(sin(a))*.8)*step(.76,1,t)
        return v
    g.sweep(pts,width,shade,depth,n=n,r=r,up=up,twist=tilt,power=.527,
            shape=folds3,warp=fray,**kw)


def lock(g,pts,w,mid,*,up=Z,edge=None,n=7,r=6,twist=0,thick=.63,**kw):
    """Fold a small tuft about a central ridge and fork into a secondary barb."""
    def flute(x,z,t,a):
        return x,z*(1+.18*cos(a*3+.73))+.093*cos(a*5)*sin(t*pi)
    g.sweep(pts,[.682*w,w,.901*w,.477*w,.055],mid,
            [.571*w*thick,w*thick,.677*w*thick,.044],n=n,r=r,twist=twist,
            up=up,shape=flute,phase=.06,**kw)
    if edge:
        line=list(map(V,pts))
        normal=V(up).normalized()*w*thick
        g.line([path(line,t)+normal*(.881*(1-step(.28,1,t))) for t in (.067,.34,.573,.72,.932)],
               [.064*w,.196*w,.153*w,.045*w],edge,n=4,**kw)

def drape(g,profile,start,end,paint,*,wt=None,n=32,r=12,folds=6,depth=4,
          thickness=2,wave=0,hem=None,flare=None,warp=None,trim=None,edge=None,fitted=False):
    """Pattern panel closed around its lining. Half-arcs start at centre
    front. Angles can be keyed by height to give a split or a train.
    """
    rings=[V(v) for v in profile]
    def cloth(t,k,inside=0):
        y,rx,rz,z=path(rings,t)
        w=lerpkeys(start,t)
        arc=lerpkeys(end,t)-w
        a=w+k*arc
        spacing=tau*k*folds+.362*sin(k*5+t*4)+.226*sin(1.7*t+k*21)
        ripple=(.69*cos(spacing)+.27*sin(spacing*2-.25*t)+.18*cos(spacing*3+.69))
        f=lerpkeys(depth,t)*ripple-thickness*inside
        if hem:y+=step(.55,1,t)*hem(k,a)
        if flare:f+=flare(k,t,a)
        p=V(((rx+f)*sin(a),y+wave*sin(9*k+1.91*t)*t,(rz+f)*cos(a)+z))
        return warp(p,t,k,a) if warp else p
    def shape(j,i,t,u):
        k=i if i<=n else 2*n+1-i
        return cloth(t,k/n,float(i>n))
    g.patch(r+1,n*2+2,shape,paint,wt=wt,lining=True)
    if trim:
        shade,w=trim
        # A hem runs across the bottom row. A longitudinal skin gradient
        # must see t=1 at both ends, including the first point on the edge.
        joint=wt or g.weight
        fixed=(lambda _,p:joint(1.,p)) if callable(joint) else joint
        g.line([cloth(1,i/n,-.09) for i in range(n+1)],w,shade,wt=fixed)
    if edge:
        shade,w=edge
        for k in (0,1):g.line([cloth(j/r,k,-.09) for j in range(r+1)],w,shade,wt=wt)
    if fitted:
        # Keep embroidery against the real tessellated fabric. The analytic
        # folds include detail between samples which the tiling does not.
        def fit(t,k,inside=0):
            x=clamp(k)*n
            y=clamp(t)*r
            cx=min(n-1,int(x))
            cy=min(r-1,int(y))
            a=cloth(cy/r,cx/n,inside).lerp(cloth(cy/r,(cx+1)/n,inside),x-cx)
            b=cloth((cy+1)/r,cx/n,inside).lerp(cloth((cy+1)/r,(cx+1)/n,inside),x-cx)
            return a.lerp(b,y-cy)
        return fit
    return cloth

def countenance(g,p,scale,shade,eye,*,mask=False,lips=None,white=None,iris=None,wt='Head',animated=False,iris_size=1.,
                smile=0.,fullness=0.,nose_width=1.,jaw=0.):
    """Continuous cheek, brow, nasal bridge, lip and chin contours. The origin
    is at the midpoint between the eyes on the plane of the face. The narrow
    eyelids follow that same surface so the iris never floats off the cheek.
    """
    with g.part('Visage',wt,p,scale=scale):
        sections=[(-38,6,9,-23),(-32,16,17,-23),(-24,21,21,-23),(-18,22,22,-22),
                  (-11,22.72,22,-22),(-7,22.76,22.68,-22),(-4,22.62,22.53,-22),
                  (-2,22.57,22.49,-22),(0,22.4,22.38,-22),(2,22.3,22.5,-22),
                  (5,22,22.36,-22),(8,21.26,21.97,-22),(11,20.56,21.74,-22),
                  (12.7,20.03,21.71,-22),(14.6,19.5,21.76,-22),(16.4,18.86,21.7,-22),
                  (18.6,18.18,21.57,-22),(20,17.73,21.33,-22),(21.7,17.28,21.37,-22),
                  (23.19,16.56,21.54,-22),(24.65,15.87,21.41,-22),(26.42,14.7,21.32,-22),
                  (28.2,13.43,20.53,-22),(30.75,11.44,18.23,-20),(33,9.21,15.66,-18),
                  (34.87,7.36,12.41,-16),(36.62,4.92,8,-14),(37.49,1.96,4,-13)]
        if jaw:
            sections=[(y,w*(1+jaw*step(14.,31.,y)),d,z) for y,w,d,z in sections]
        if animated:
            # Add support loops at the corners of the nose and the mouth.
            for k in (21.7,14.6,11,0):
                for i in range(len(sections)-1):
                    if sections[i][0]==k:
                        sections.insert(i+1,tuple((a+b)*.5 for a,b in zip(sections[i],sections[i+1])))
                        break
        levels=[a[0] for a in sections]
        width=[(a,b) for a,b,*_ in sections]
        radius=[(a,c) for a,_,c,_ in sections]
        shift=[(a,z) for a,_,_,z in sections]
        power=.823 if mask else .884
        def gauss(t):return exp(-t*t)
        def carve(x,y):
            ax=abs(x)
            eye=ax-11
            # Supraorbital ridge, orbit and the small roll of the cheek.
            d=1.896*gauss((y+5.9+.197*eye)/3.43)*gauss((ax-10.61)/8.65)
            d-=2.49*gauss((y+.141*eye)/3.13)*gauss(eye/7.15)
            d+=1.89*gauss((y-6+.332*eye)/5.38)*gauss((ax-13.2)/6.7)
            d-=1.342*gauss((y-15-.232*eye)/7.39)*gauss((ax-15)/4.2)
            # Narrow bridge, nasal tip, wing crease and philtrum.
            d+=gauss(x/(2.57*nose_width))*lerpkeys([(-15,0),(-5,1.25),(1,3.8),(8,6.37),
                                        (12.7,8.66),(14.6,8.15),(16.4,3.76),(18.6,.24),(24,0)],y)
            d+=3.82*gauss((ax/nose_width-3.54)/1.66)*gauss((y-13.82)/2.21)
            d-=.92*gauss((ax/nose_width-5.01)/1.1)*gauss((y-14.9)/2.31)
            d+=.81*gauss((ax-1.72)/.96)*gauss((y-18.27)/2.78)
            d+=.66*gauss(ax/9.81)*gauss((y-19.83)/6.8)
            m=1. if mask else 1.24+fullness*.374
            d+=m*gauss((y-21.61+.84*gauss((ax-2.61)/1.725))/1.17)*gauss(ax/7.3)
            d-=.742*gauss((y-23.04)/.479)*gauss(ax/7.73)
            d+=1.336*m*gauss((y-24.65)/1.253)*gauss(ax/6.02)
            d+=1.16*gauss((y-30.61)/3.03)*gauss(x/7.44)
            return d
        def surface(x,y,offset=0):
            w=lerpkeys(width,y)
            z=lerpkeys(shift,y)+lerpkeys(radius,y)*max(0.,1-abs(x/w)**(2/power))**(.5*power)
            return V((x,y,z+carve(x,y)+offset))
        def sculpt(j,i,t,u):
            y,w,d,z=sections[j]
            # Densest loops in the centre of the face.
            a=pi*(u*2-1)
            a=copysign(abs(a/pi)**1.537*pi,a)
            x=w*signed(sin(a),power)
            return V((x,y,z+d*signed(cos(a),power)+carve(x,y)*step(.1,.55,cos(a))))
        g.patch(len(levels),86 if animated else 72,sculpt,shade)
        for s in SIDES:
            # Lid and orbital rim are shallow almond-shaped closed ribbons.
            for j,(tint,breadth,depth) in enumerate((('void',2.52,.38),(eye,1.887,.879))):
                def almond(row,col,t,u):
                    x=s*(4.4+12.88*t)
                    h=(sin(t*pi)*.97+.026)**.727
                    y=-.213*(abs(x)-11.1)+h*sin(u*tau)*breadth
                    return surface(x,y,depth+h*.661*cos(u*tau))
                g.patch(12,8,almond,tint,wt='Veil' if j and animated else wt)
            for d in ((1,) if animated else SIDES):
                pts=[]
                for j in range(10):
                    t=j/9
                    x=s*(3.92+14.1*t)
                    h=(sin(t*pi)*.97+.026)**.693
                    y=-.209*(abs(x)-11.1)+d*h*(2.61 if d==-1 else 2.78)
                    pts.append(surface(x,y,.416))
                g.line(pts,[.147,.713,.822,.438,.116],('bronze' if mask else 'hair') if d<0 else shade,n=5)
            if iris:
                with g.part(weight='Veil' if animated else wt):
                    g.oval(surface(10.47*s,.1,1.26),(2.523*iris_size,1.927*min(1.151,iris_size),.757),iris,n=10,r=6,rot=ry(.36*s))
                    g.oval(surface(10.51*s,.1,1.97),(1.24*iris_size,1.552,.481),'onyx',n=9,r=4)
                    g.oval(surface(10.51*s-.82,-.557,2.25),(.581,.556,.381),white or 'ivory',n=8,r=4)
            nostril=surface(2.94*s*nose_width,15.4+.643*fullness,.136-.241*fullness)
            g.oval(nostril,(1.27*nose_width,.451,.648),'bronze' if mask else 'mouth',
                   n=7,r=5,rot=ry(.22*s)@rz(-.04*s))
        if lips and animated:
            g.joint('Lip',(0,24,0),wt,tail=(0,30,0))
            # Follow the cheek surface all the way to the corners. The
            # coloured vermilion and its dark seam share a line of contact.
            def lipline(t):
                x=(2*t-1)*8.64
                arc=max(.016,1-(x/8.71)**2)**.876
                y=23.07+.376*gauss(x/1.794)-.325*(1-arc)+.163*gauss((abs(x)-4.21)/2.143)
                y-=smile*(.873-.173*x/8.64)*(1-arc)**1.926
                return x,arc,y
            for d in SIDES:
                def ribbon(j,i,t,u):
                    f=(i if i<6 else 11-i)/5
                    x,amount,y=lipline(t)
                    width=(1.555+1.073*gauss((abs(x)-2.922)/1.619)) if d<0 else 2.73
                    y+=amount*d*f*width*(1+fullness*.308)
                    z=(.655-.825*f*f+.468*sin(f*pi))*amount
                    if i>=6:z-=.683
                    return surface(x,y,z)
                g.patch(19,12,ribbon,lips,lining=True,
                        wt=wt if d<0 else lambda t,p:bind(wt,'Lip',lipline(t)[1]))
            g.line([surface(x,y,.677*amount) for x,amount,y in [lipline(j/18) for j in range(19)]],
                   [.064,.218,.348,.227,.081],'mouth',n=6,wt=lambda t,p:bind(wt,'Lip',lipline(t)[1]*.476))
        else:
            g.line([surface(x,23.09+.354*gauss(x/2.16),.714) for x in range(-8,9,2)],
                   [.064,.414,.482,.398,.099],'leather' if mask else 'mouth',n=5)
        return surface


class Eyelids:
    """Skin the upper lids and lashes over a curved orbit. Three small
    translation channels encode the motion from open to closed, including
    the change in depth toward the corners. The pupil stays rigid.
    """
    def __init__(self,g,p,scale,surface,skin,wt='Head',depth=0):
        self.body=wt
        self.g,self.skin=g,skin
        self.front=surface
        self.depth=depth
        self.scale=scale
        self.origin=g.at(p)
        with g.part(pos=p,scale=scale):
            g.joint('Veil',(0,0,0),wt,tail=(0,0,-4))
            for name,a,b in [('Blink',(0,-3,0),(0,3,0)),('BlinkIn',(0,-4,0),(0,-4,-4)),
                             ('BlinkOut',(0,-7,0),(0,-7,4))]:
                g.joint(name,a,wt,tail=b)
            for i,s in enumerate(SIDES):
                g.joint('Brow'+str(i),(s*7,-7,0),wt,tail=(s*18,-8,-4))
                self.lid(s)

    def edge(self,t):
        x=3.76+14.52*t
        arch=sin(pi*t)**.818
        y=-.209*(x-11.1)
        return x,arch,y-2.67*arch,y+2.3*arch

    def travel(self,x):
        x,h,a,b=self.edge(clamp((abs(x)-3.76)/14.52))
        dz=self.front(x,b,.64).z-self.front(x,a,.64).z
        return (b-a)*self.scale[1],dz*self.scale[2]

    def weight(self,x,r=1.):
        dy,dz=self.travel(x)
        down=dy*r/10
        bulge=abs(dz)*r/12
        if down+bulge<.0005:return self.body
        weights={self.body:1-down-bulge,'Blink':down,'BlinkOut' if dz>0 else 'BlinkIn':bulge}
        return {bone:w for bone,w in weights.items() if w>0}

    def lash(self,t,p):
        return self.weight((p.x-self.origin.x)/self.scale[0])

    def lid(self,s):
        g=self.g
        # The top of the eyelid blends into the orbital ridge. Its leading
        # edge rolls down with the lash line and tucks under the lower lid.
        n=6
        weights=[]
        def upper(j,i,t,u):
            v=(i if i<=n else 2*n+1-i)/n
            x,h,top,_=self.edge(t)
            opening=top-3.86*v*(.1+.9*h**.58)
            z=.718-1.51*v*v+(.244+self.depth)*sin(v*pi)-.46*(1-h)**3
            z+=self.depth*h*(1-v)
            if i>n:z-=.74
            weights.append(self.weight(x,(1-v)**.89))
            return self.front(s*x,opening,z)
        src=iter(weights)
        with g.part('Lids',self.body):
            g.patch(18,2*n+2,upper,self.skin,wt=lambda t,p:next(src),lining=True)
            line=[]
            for j in range(17):
                x,h,a,b=self.edge(j/16)
                line.append(self.front(x*s,a,.826+self.depth*h))
            line[15:]=[self.front(x*s,y,.81) for x,y in
                       ((17.23,-1.92),(18.3,-1.94),(20,-3.38),(21,-4.43))]
            g.line(line,[.147,.513,.732,.64,.084],'hair',n=6,wt=self.lash)
            for x in (11,13,16):
                x,h,a,_=self.edge((x-3.76)/14.52)
                p=self.front(s*x,a,.92+self.depth*h)
                g.leaf([p,p+V((.7*s,-.28,1.42)),p+V((2.61*s,-1.23,2.4))],.411,'onyx',
                       wt=self.weight(x),r=3,n=4)


def blink(p,amount,depth=1.23):
    p.set('Veil',p=(0,0,-depth*p.g.scale*step(.813,.994,amount)))
    amount=clamp(amount)*p.g.scale
    p.set('Blink',p=(0,-10*amount,0))
    p.set('BlinkOut',p=(0,0,12*amount))
    p.set('BlinkIn',p=(0,0,-12*amount))



def iris_glass(g,face,center,scale,s,rim,hue,gleam,*,radius=3.14,height=2.84,shift=0):
    """Cut each corneal patch against both eyelid curves and follow
    the cheek around its horizontal orbit. Use this at portrait distance.
    """
    with g.part('Glance','Veil',center,scale=scale):
        def glass(name,r,w,depth):
            def arc(j,i,t,u):
                x=10.334+shift*s+(2*t-1)*r
                v=clamp((x-4.4)/12.88)
                h=(sin(pi*v)*.97+.026)**.727
                mid=-.213*(x-11.1)
                span=sin(pi*(t*.992+.004))**.465*w
                top=max(-.214-span,mid-1.866*h)
                low=min(-.214+span,mid+1.872*h)
                y=blend(top,low,.5+.5*sin(u*tau))
                return face(s*x,y,depth+.391*cos(u*tau)+.142*max(0,sin(t*pi)))
            g.patch(14,9,arc,name)
        glass(rim,radius,height,1.411)
        glass(hue,.91*radius,height-.033,1.54)
        glass('onyx',.466*radius,1.67,1.72)
        g.oval(face(10.334*s+shift-.82,-.734,2.351),(.53,.542,.309),gleam,8,4)
        g.oval(face(10.334*s+shift+1.31,.87,2.24),(.22,.221,.136),'ivory',6,3)
