"""Lay curved details against the actual triangulated surface of a garment."""
from forms import *
from mathutils.bvhtree import BVHTree


class Relief:
    def __init__(self,*strips):
        vertices=[]
        faces=[]
        for strip in strips:
            v=strip.points
            r,c=v.shape[:2]
            zero=len(vertices)
            vertices.extend(v.reshape(-1,3).tolist())
            for j in range(r if strip.loop else r-1):
                for i in range(c):
                    a=zero+j*c
                    b=zero+((j+1)%r)*c
                    u=(i+1)%c
                    faces.append((a+i,a+u,b+u,b+i))
        self.tree=BVHTree.FromPolygons(vertices,faces)

    def pin(self,p,depth=0.,axis=Z):
        q,_,_,_=self.tree.ray_cast(V(p)+axis*1000,-axis,2000.)
        if q is None:raise ValueError('Relief outside surface at '+str(p))
        return q+axis*depth

    def trace(self,points,n,depth=0.,axis=Z):
        pts=list(map(V,points))
        return [self.pin(path(pts,k/n),depth,axis) for k in range(n+1)]


    def strap(self,g,center,path,width,paint,*,wt=None,depth=2.,n=18,arm=False):
        # Trace from the leg centre to the fitted hose. The two middle
        # loops track its profile and the edges turn back into the cloth.
        inv=g.rotation.inverted()
        def cross(j,k,t,u):
            a=t*tau
            coat=(.1,.883,1.,1.,.881,.1,-.714,-.714)[k]*depth
            h=(1.,.963,.719,-.719,-.961,-1.,-.66,.71)[k]*width
            up=X if arm else D
            normal=g.rotation@((D if arm else X)*sin(a)+Z*cos(a))
            origin=g.at(V(center)+up*(h+path(a)))
            edge=self.pin(origin,coat,normal)
            return inv@(edge-g.origin)
        g.patch(n,8,cross,paint,wt=wt,loop=True)
