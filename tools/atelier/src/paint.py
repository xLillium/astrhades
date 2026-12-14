"""Headless texture painting in Blender. Bake four orthographic colour studies
onto the layered sculpture, with a paged trim library for recurring materials.

All four channels share an island layout. Texture coordinates here are in
top-left image space until the final conversion to Blender UVs.
"""
import bpy
import numpy as np
from forms import *

# sRGB, roughness, metallic, emissive
SWATCH={
    'basalt':(0x463E47,.709,.113,0),
    'slate':(0x24202D,.652,.083,0),
    'fur':(0x302C39,.746,.055,0),
    'ash':(0x554F5E,.693,.037,0),
    'hair':(0x181928,.647,.071,0),
    'onyx':(0x1B1522,.346,.223,0),
    'bone':(0xD6B887,.496,.04,0),
    'ivory':(0xFFEBCC,.427,.051,0),
    'pearl':(0xE9EDDB,.269,.216,0),
    'teeth':(0xF9DAB7,.329,.037,0),
    'mouth':(0x341324,.587,.018,0),
    'brass':(0xBE8849,.394,.722,0),
    'gold':(0xE9AC49,.312,.747,0),
    'bronze':(0x784226,.447,.644,0),
    'patina':(0x83684D,.458,.598,0),
    'gilt':(0xFFDC94,.268,.71,0),
    'steel':(0x41445D,.383,.531,0),
    'leather':(0x452736,.711,.024,0),
    'crimson':(0xA92A26,.759,.011,0),
    'wine':(0x59122D,.741,.023,0),
    'red':(0xD62C36,.63,.084,0),
    'ruby':(0x8B1023,.272,.218,0),
    'ember':(0xEE3507,.531,.04,.86),
    'flame':(0xFF9A2F,.38,.01,1),
    'bright':(0xFFE377,.345,.051,1),
    'sea':(0x479EAC,.321,.254,0),
    'blue':(0x193963,.551,.181,0),
    'frost':(0x9CC2D5,.532,.026,0),
    'wave':(0x143043,.574,.086,0),
    'jade':(0x137779,.356,.321,0),
    'mint':(0x40FFE1,.346,.127,.994),
    'moon':(0x9AFEFF,.346,.127,1),
    'indigo':(0x342546,.712,.033,0),
    'void':(0x120E20,.815,.027,0),
    'velvet':(0x592869,.78,.024,0),
    'amethyst':(0xAB3EDD,.248,.256,.269),
    'magic':(0xCA53FF,.38,.031,1),
    'rose':(0xFF1449,.291,.051,1),
    'skin':(0xA45B40,.61,.038,0)
}
MAPS=('BC','N','ORM','E')


def mix(a,b,x):return a+(b-a)*x
def sat(x):return np.clip(x,0.,1.)
def smooth(a,b,x):
    s=sat((x-a)/(b-a))
    return s*s*(3-2*s)


def rgb(color):
    return np.array([(color>>a&255)/255 for a in (16,8,0)],dtype=np.float32)


def unit(x):
    return x/np.maximum(np.linalg.norm(x,axis=-1,keepdims=True),.0000001)


def sample(image,x,y):
    h,w=image.shape[:2]
    u,v=np.clip(x,0,w-1.0001),np.clip(y,0,h-1.0001)
    i,j=u.astype(np.int32),v.astype(np.int32)
    a,b=(u-i).astype('f')[...,None],(v-j).astype('f')[...,None]
    return mix(mix(image[j,i],image[j,i+1],a),mix(image[j+1,i],image[j+1,i+1],a),b)


def noise2(h,w,u,v,rng):
    data=rng.standard_normal((max(v,2)+2,max(u,2)+2,1),dtype=np.float32)
    a=np.linspace(0,u,w,dtype='f')[None,:]
    b=np.linspace(0,v,h,dtype='f')[:,None]
    return sample(data,a,b)[:,:,0]


def guides(g):
    refs=[]
    for name in ('front','back','left','right'):
        file=ART/g.id/(name+'.png')
        image=bpy.data.images.load(str(file),check_existing=True)
        w,h=image.size
        pixels=np.empty((h,w,4),dtype='f')
        image.pixels.foreach_get(pixels.ravel())
        data=pixels[::-1,:,:3].copy()
        # Extend the actual surface under the grey silhouette edge. Failing
        # to do this leaves antialiased white slivers on torn hems and hair.
        neutral=np.median(data[4:18,4:18],axis=(0,1))
        known=np.max(np.abs(data-neutral),axis=-1)>.134
        for axis in (0,1):
            known &= np.roll(known,1,axis)&np.roll(known,-1,axis)
        for _ in range(6):
            frontier=[]
            for axis,offset in ((0,-1),(0,1),(1,-1),(1,1)):
                row,col=np.nonzero(np.roll(known,-offset,axis)&~known)
                data[row,col]=data[(row+(offset if axis==0 else 0))%h,(col+(offset if axis==1 else 0))%w]
                frontier.append((row,col))
            for row,col in frontier:known[row,col]=True
        data[~known]=.886
        refs.append((name,data,g.view[name]))
    return refs


def project(p,n,brush,refs,base):
    """Use the declared projections only. Reject the uniform backdrop, and
    taper the blend across tangent regions to avoid profile double images."""
    x,y,z=p.transpose(2,0,1)
    nx,ny,nz=n.transpose(2,0,1)
    total=np.zeros_like(x)
    acc=np.zeros_like(p)
    for name,data,view in refs:
        cx,gain,row=view[:3]
        wide=view[3] if len(view)>3 else gain
        horizontal=name in ('front','back')
        if brush.views=='fb' and not horizontal:continue
        if brush.views=='lr' and horizontal:continue
        if isinstance(brush.views,(tuple,list)) and name not in brush.views:continue
        if brush.views in ('front','back','left','right') and name!=brush.views:continue
        u,v=(x if horizontal else z),y
        sign=1 if name in ('front','right') else -1
        incidence=(nz if horizontal else -nx)*sign
        if brush.views in ('front','back','left','right'):
            incidence=np.ones_like(y)
        elif brush.views=='fb':incidence=np.maximum(incidence,.026)
        elif brush.views=='lr':incidence=np.maximum(incidence,.026)
        elif brush.views=='portrait':
            if horizontal:incidence=incidence*1.41+.098
        u,v=(cx+sign*u*wide,row+v*gain)
        extra=1
        if brush.sample:
            changed=brush.sample(name,p,u,v)
            u,v=changed[:2]
            if len(changed)>2:extra=changed[2]
        col=sample(data,u*data.shape[1]/refs.width-.5,v*data.shape[0]/refs.width-.5)
        # Chroma protects the warm planes of pale horn against studio grey.
        high=col.max(axis=2)
        low=col.min(axis=2)
        matte=np.maximum(smooth(.824,.692,low),smooth(.038,.119,high-low))
        if brush.swatch in ('ivory','bone','pearl','frost'):matte=np.maximum(matte,smooth(.057,.014,abs(high-.989)))
        a=sat(incidence)**3.65*matte*extra
        acc+=col*a[...,None]
        total+=a
    value=acc/np.maximum(total[...,None],.000001)
    return mix(base,value*brush.boost,smooth(.0000001,.000092,total)[...,None]*brush.strength)


class ReferenceList(list):
    pass


def interpolate(strip,w,h):
    grid=strip.points
    n,m,_=grid.shape
    grid=np.concatenate([grid,grid[:,:1]],axis=1)
    if strip.loop:grid=np.concatenate([grid,grid[:1]],axis=0)
    # Match the V spacing to the arc length of the contours.
    lines=grid[1:]-grid[:-1]
    d=np.linalg.norm(lines,axis=2).mean(axis=1)
    d=np.maximum(d,.17*np.mean(d))
    t=np.concatenate(([0.],d.cumsum()))
    t=t/t[-1]
    v=np.interp(np.linspace(0,1,h),t,np.arange(len(t))).astype('f')[:,None]
    u=np.linspace(0,m,w,dtype='f')[None,:]
    normals=np.cross(np.roll(grid[:,:-1],-1,axis=1)-np.roll(grid[:,:-1],1,axis=1),
                     np.gradient(grid[:,:-1],axis=0))
    normals=unit(normals)
    radial=grid[:,:-1]-grid[:,:-1].mean(axis=1,keepdims=True)
    orientation=np.sum(normals*radial)
    if orientation<0:normals*=-1
    normals=np.concatenate([normals,normals[:,:1]],axis=1)
    return sample(grid,u,v),unit(sample(normals,u,v)),t


def shade(w,h,paint,refs,rng,strip=None):
    if isinstance(paint,str):paint=Paint(paint,'none')
    mat=paint.swatch
    color,rough,metal,emit=SWATCH[mat]
    u,v=np.meshgrid(np.linspace(0,1,w,dtype='f'),np.linspace(0,1,h,dtype='f'))
    col=np.broadcast_to(rgb(color),(h,w,3)).copy()
    t=None
    n,p=None,None
    if strip is not None:
        p,n,t=interpolate(strip,w,h)
        if paint.views!='none':col=project(p,n,paint,refs,col)
        if paint.filter:col=paint.filter(p,n,u,v,col)
    # Local roughness and height variation. Keep edge detail distinct under
    # raking light, even when the game draws the character without a rim.
    low=noise2(h,w,max(1,w//46),max(1,h//52),rng)
    mid=noise2(h,w,max(1,w//12),max(1,h//13),rng)
    small=noise2(h,w,max(1,w//4),max(1,h//4),rng)
    grain=rng.standard_normal((h,w),dtype='f')
    dye=.045*low+.039*mid+.023*small+.012*grain
    alt=mat in ('hair','fur','ash','wave','bone')
    rock=mat in ('basalt','slate')
    cloth=mat in ('crimson','red','wine','indigo','velvet','blue','leather')
    forged=mat in ('patina','gold','gilt','brass','bronze','steel','onyx')
    height=dye*2.35
    if cloth:
        thread=np.cos(u*(w*.219)*tau+mid)*np.sin(v*(h*.221)*tau+low)
        height+=.097*thread
        dye+=.029*thread
    if alt:
        # Fur and keratin follow the long axis of the loft.
        ridges=np.cos(u*max(3,w//7)*tau+1.549*low+.419*mid)
        height+=.209*ridges
        dye+=.047*ridges
    if rock:
        fissure=sat(1-abs(2*low+.21*mid+.086*small)*9)
        height+=low*.336+mid*.166+.047*small-.416*fissure
        dye-=.091*fissure
    if forged:
        # Dark patina in fine, irregular chisel lines.
        scratch=sat(1-abs(mid+.11*small)*13)*smooth(.33,1.3,low)
        height+=np.sin(v*h*1.9+mid)*.023-.19*scratch
        dye-=.148*scratch
    if mat in ('skin','frost'):
        height*=.47
        dye*=.378
    red,green,blue=col.transpose(2,0,1)
    if mat in ('basalt','fur','ash','slate','bone','ivory','onyx','steel','blue','jade','indigo','sea',
               'frost','leather','velvet','skin','wave','crimson','red','wine'):
        # Limit the metallization to ochre trim with both green and red present.
        gilt=smooth(.151,.326,red-blue)*smooth(.284,.554,green)*smooth(.36,.712,red)
        if mat in ('skin','bone','frost','crimson'):gilt*=.16
        metal=mix(metal,.708,gilt)
        rough=mix(rough,.324,gilt)
    if mat in ('basalt','fur','slate','ash','onyx'):
        glow=smooth(.391,.778,red)*smooth(.205,.524,red-green)*smooth(.195,.462,red-blue)
        if mat=='onyx':glow*=.42
        emit=np.maximum(emit,glow)
        height-=glow*.275
    if mat in ('amethyst','ivory','indigo','velvet'):
        emit=np.maximum(emit,smooth(.294,.561,blue-green)*smooth(.559,.969,blue)*.741)
    light=(red*.31+green*.56+blue*.13)
    height+=paint.detail*(light-.3)*2.29
    rough=rough+dye*.701+.023*small
    if strip is None:
        if forged or alt:
            dye+=.073*np.cos(u*tau*2+.09*mid)
        if mat in ('fur','hair','ash','bone','sea','wave','crimson','wine','red'):
            dye+=-.18+.32*smooth(.0,.84,v)
    col=sat(col*(1+dye[...,None]*paint.detail))
    # Gradients in screen-down V. Green is positive along Blender UV +V.
    dy,dx=np.gradient(height)
    slope=unit(np.stack([-dx,dy,np.ones_like(dy)*1.541],axis=-1))
    orm=np.stack([np.ones_like(u),np.clip(rough,.129,.905),np.broadcast_to(sat(metal),u.shape)],axis=-1)
    emission=col*np.power(np.maximum(.113,np.broadcast_to(emit,u.shape))[...,None],.4545)
    return np.stack([col,.5+.5*slope,orm,sat(emission)],axis=0),t


def size(strip):
    pts=strip.points
    w=np.linalg.norm(pts-np.roll(pts,1,axis=1),axis=2).sum(axis=1)
    if strip.loop:pts=np.concatenate([pts,pts[:1]])
    h=np.linalg.norm(pts[1:]-pts[:-1],axis=2).sum(axis=0)
    return max(1,np.percentile(w,77))*strip.paint.density,max(1,np.percentile(h,75))*strip.paint.density


def pack(entries,area_w,area_h,pad):
    """Shelf packing, descending height. Never rotate tangent-space maps."""
    def layout(scale):
        x=y=0
        row=0
        rects=[]
        for a,b,entry in entries:
            w=max(8,int(a*scale))+pad*2
            h=max(8,int(b*scale))+pad*2
            if w>area_w or h>area_h:return None
            if x+w>area_w:y+=row;row=x=0
            if y+h>area_h:return None
            rects.append((x+pad,y+pad,w-pad*2,h-pad*2,entry))
            row=max(row,h)
            x+=w
        return rects
    lo,hi=0,30
    for _ in range(19):
        t=(lo+hi)*.5
        if layout(t) is None:hi=t
        else:lo=t
    assert lo>0
    return layout(lo)

def bake(g,cache):
    s=g.atlas
    pad=16 if s>=1536 else 5
    sheets=np.zeros((4,s,s,3),dtype='uint8')
    sheets[1]=[128,128,255]
    sheets[2]=[255,160,20]
    refs=ReferenceList(guides(g))
    refs.width=g.width
    strips=[strip for group in g.groups.values() for strip in group]
    shared=sorted({strip.paint for strip in strips if isinstance(strip.paint,str)})
    rng=np.random.default_rng(1409)
    swatches={}
    def tile(x,y,w,h,paint,entry=None):
        data,t=shade(w,h,paint,refs,rng,entry)
        if not np.isfinite(data).all():
            raise ValueError(f'Non-finite paint for {g.id} at {w}x{h}')
        tile=(sat(data)*255+.5).astype('uint8')
        sheets[:,y-pad:y+h+pad,x-pad:x+w+pad]=np.pad(tile,((0,0),(pad,pad),(pad,pad),(0,0)),mode='edge')
        return (x+.5,y+.5,w-1,h-1,t)
    columns=min(16,max(1,len(shared)))
    width=s//columns
    height=s//13
    for i,swatch in enumerate(shared):
        x,y=(i%columns)*width,(i//columns)*height
        swatches[swatch]=tile(x+pad,y+pad,width-pad*2,height-pad*2,swatch)
    for strip in strips:
        if isinstance(strip.paint,str):
            strip.tile=swatches[strip.paint]
    y0=((len(shared)+columns-1)//columns)*height
    entries=[(*size(strip),strip) for strip in strips if isinstance(strip.paint,Paint)]
    entries.sort(key=lambda t:-t[1])
    rects=pack(entries,s,s-y0,pad)
    occupied=y0*s
    for x,y,w,h,strip in rects:
        strip.tile=tile(x,y+y0,w,h,strip.paint,strip)
        occupied+=(w+pad*2)*(h+pad*2)
    print(f'{len(entries)} skin islands, {len(shared)} reusable trims | '
          f'{s} px | {100*occupied/s**2:.1f}% allocated including gutters',flush=True)
    maps=[]
    for j,key in enumerate(MAPS):
        name='T_'+g.id.title()+'_'+key
        image=bpy.data.images.new(name,s,s,alpha=False)
        image.colorspace_settings.name='Non-Color' if key in ('N','ORM') else 'sRGB'
        data=np.ones((s,s,4),dtype='f')
        data[:,:,:3]=sheets[j,::-1].astype('f')*(1/255)
        image.pixels.foreach_set(data.ravel())
        image.filepath_raw=str(cache/(name+'.png'))
        image.file_format='PNG'
        image.save()
        # A packed copy makes both the .blend and the GLB fully portable.
        image.pack()
        maps.append(image)
    return maps


def surface(g,images):
    mat=bpy.data.materials.new('MAT_Enamel_'+g.id.title())
    tree=mat.node_tree
    bs=next(n for n in tree.nodes if n.type=='BSDF_PRINCIPLED')
    bs.location=(278,165)
    next(n for n in tree.nodes if n.type=='OUTPUT_MATERIAL').location=(644,154)
    def node(typ,x,y):
        a=tree.nodes.new(typ)
        a.location=(x,y)
        return a
    link=tree.links.new
    def texture(i,y):
        a=node('ShaderNodeTexImage',-556,y)
        a.image=images[i]
        a.label=images[i].name
        return a.outputs['Color']
    link(texture(0,429),bs.inputs['Base Color'])
    normal=node('ShaderNodeNormalMap',-167,125)
    normal.inputs['Strength'].default_value=.79
    link(texture(1,111),normal.inputs['Color'])
    link(normal.outputs['Normal'],bs.inputs['Normal'])
    split=node('ShaderNodeSeparateColor',-132,-157)
    link(texture(2,-198),split.inputs[0])
    link(split.outputs[1],bs.inputs['Roughness'])
    link(split.outputs[2],bs.inputs['Metallic'])
    link(texture(3,-514),bs.inputs['Emission Color'])
    bs.inputs['Emission Strength'].default_value=2.8
    return mat
