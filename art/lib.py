# Small "photo" renderer: paint -> metal box -> wear -> light. All artwork is original.
import numpy as np, cv2, cairocffi as cairo, math
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
R=4            # working pixels per unit
OUT=2.25       # delivered pixels per unit
FD=__file__.rsplit('/',1)[0]+'/fonts/'
_f={}
def font(n):
    if n not in _f: t=TTFont(FD+n+'.ttf');_f[n]=(t,t.getGlyphSet(),t.getBestCmap(),t['head'].unitsPerEm)
    return _f[n]
class Pen(BasePen):
    def __init__(s,gs,out):super().__init__(gs);s.o=out
    def _moveTo(s,p):s.o.append(('M',[p]))
    def _lineTo(s,p):s.o.append(('L',[p]))
    def _curveToOne(s,a,b,c):s.o.append(('C',[a,b,c]))
    def _closePath(s):s.o.append(('Z',[]))
def textpath(ctx,fn,s,x,y,size,warp=None,track=0,align='c',sx=1):
    t,gs,cm,u=font(fn);k=size/u;ops=[];px=0
    for ch in s:
        g=cm.get(ord(ch));
        if g is None: continue
        o=[];gs[g].draw(Pen(gs,o));ops+=[(a,[(p[0]+px,p[1]) for p in ps]) for a,ps in o];px+=gs[g].width+track/k
    w=(px-track/k)*k*sx;ox=x-(w/2 if align=='c' else w if align=='r' else 0)
    def T(p):
        X,Y=ox+p[0]*k*sx,y-p[1]*k
        return warp(X,Y) if warp else (X,Y)
    last=(0,0)
    for a,ps in ops:
        q=[T(p) for p in ps]
        if a=='M':ctx.move_to(*q[0]);last=ps[0]
        elif a=='L':
            if warp: # subdivide straight edges so they bend
                for i in range(1,7):ctx.line_to(*T((last[0]+(ps[0][0]-last[0])*i/6,last[1]+(ps[0][1]-last[1])*i/6)))
            else:ctx.line_to(*q[0])
            last=ps[0]
        elif a=='C':ctx.curve_to(*q[0],*q[1],*q[2]);last=ps[2]
        else:ctx.close_path()
    return w
def rgb(h):h=h.lstrip('#');h=h if len(h)==6 else ''.join(c*2 for c in h);return tuple(int(h[i:i+2],16)/255 for i in(0,2,4))
class Art:
    def __init__(s,w,h):s.w,s.h=w,h;s.sf=cairo.ImageSurface(cairo.FORMAT_ARGB32,int(w*R),int(h*R));s.c=cairo.Context(s.sf);s.c.scale(R,R);s.c.set_line_join(cairo.LINE_JOIN_ROUND);s.c.set_line_cap(cairo.LINE_CAP_ROUND);s.rng=np.random.default_rng(7)
    def col(s,h,a=1):s.c.set_source_rgba(*rgb(h),a)
    def fill(s,h,a=1,keep=False):s.col(h,a);(s.c.fill_preserve if keep else s.c.fill)()
    def stroke(s,h,lw,a=1,keep=False):s.col(h,a);s.c.set_line_width(lw);(s.c.stroke_preserve if keep else s.c.stroke)()
    def rect(s,x,y,w,h):s.c.rectangle(x,y,w,h)
    def all(s,h):s.rect(0,0,s.w,s.h);s.fill(h)
    def grad(s,stops,y0,y1,x0=0,x1=0):
        g=cairo.LinearGradient(x0,y0,x1,y1)
        for t,h,*a in stops:g.add_color_stop_rgba(t,*rgb(h),a[0] if a else 1)
        return g
    def radial(s,x,y,r,stops):
        g=cairo.RadialGradient(x,y,0,x,y,r)
        for t,h,a in stops:g.add_color_stop_rgba(t,*rgb(h),a)
        s.c.set_source(g);s.c.arc(x,y,r,0,7);s.c.fill()
    def paint(s,g):s.c.set_source(g);s.c.fill()
    def circ(s,x,y,r):s.c.new_sub_path();s.c.arc(x,y,r,0,2*math.pi)
    def ell(s,x,y,a,b,rot=0):s.c.save();s.c.translate(x,y);s.c.rotate(rot);s.c.scale(a,b);s.c.new_sub_path();s.c.arc(0,0,1,0,2*math.pi);s.c.restore()
    def poly(s,p,close=True):
        s.c.move_to(*p[0]);[s.c.line_to(*q) for q in p[1:]]
        if close:s.c.close_path()
    def curve(s,p,close=False,t=.5): # smooth line through points
        n=len(p);g=lambda i:p[i%n] if close else p[max(0,min(n-1,i))];s.c.move_to(*p[0])
        for i in range(n if close else n-1):
            a,b,c,d=g(i-1),g(i),g(i+1),g(i+2);s.c.curve_to(b[0]+(c[0]-a[0])*t/3,b[1]+(c[1]-a[1])*t/3,c[0]-(d[0]-b[0])*t/3,c[1]-(d[1]-b[1])*t/3,*c)
        if close:s.c.close_path()
    def text(s,fn,t,x,y,size,fill=None,stroke=None,lw=1,**k):
        s.c.new_path();textpath(s.c,fn,t,x,y,size,**k)
        if stroke:s.stroke(stroke,lw,keep=bool(fill))
        if fill:s.fill(fill)
    def rays(s,x,y,n,r,h,a=1,off=0):
        for i in range(n):
            t=2*math.pi*(i+off)/n;d=math.pi/n/1.02;s.poly([(x,y),(x+r*math.cos(t-d/2),y+r*math.sin(t-d/2)),(x+r*math.cos(t+d/2),y+r*math.sin(t+d/2))]);s.fill(h,a)
    def star(s,x,y,r,k=.42,n=5,rot=-math.pi/2):s.poly([(x+(r if i%2==0 else r*k)*math.cos(rot+math.pi*i/n),y+(r if i%2==0 else r*k)*math.sin(rot+math.pi*i/n)) for i in range(2*n)])
    def dots(s,x0,y0,x1,y1,step,f,h,a=1): # halftone: f(x,y) in 0..1 is dot size
        j=0;y=y0
        while y<y1:
            x=x0+(step/2 if j%2 else 0)
            while x<x1:
                r=f(x,y)*step*.62
                if r>.12:s.circ(x,y,r);s.fill(h,a)
                x+=step
            y+=step*.87;j+=1
    def ticks(s,x,y,h,r=19.5,n=11,lw=.9):
        for i in range(n):
            t=math.radians(-225+270*i/(n-1));a=r;b=r+(2.6 if i%5==0 else 1.6);s.c.move_to(x+a*math.cos(t),y+a*math.sin(t));s.c.line_to(x+b*math.cos(t),y+b*math.sin(t));s.stroke(h,lw)
    def arr(s):
        a=np.frombuffer(s.sf.get_data(),np.uint8).reshape(s.sf.get_height(),s.sf.get_width(),4).astype(np.float32)/255
        return a[...,2::-1].copy(),a[...,3].copy()
lin=lambda c:np.power(np.clip(c,0,1),2.2)
srgb=lambda c:np.power(np.clip(c,0,1),1/2.2)
def noise(h,w,s,rng):
    q=rng.standard_normal((max(2,int(h/s)+3),max(2,int(w/s)+3))).astype(np.float32);n=cv2.resize(q,(w,h),interpolation=cv2.INTER_CUBIC);return n/(n.std()+1e-6)
def fbm(h,w,s,rng,o=5):
    t=0;a=1
    for i in range(o):
        if s<1:break
        t=t+a*noise(h,w,s,rng);a*=.55;s/=2.1
    return t/(np.std(t)+1e-6)
blur=lambda a,s:cv2.GaussianBlur(a,(0,0),s)
smooth=lambda a,lo,hi:(lambda t:t*t*(3-2*t))(np.clip((a-lo)/(hi-lo),0,1))
def shade(alb,metal,rough,H,extra_n=None,persp=.42,spec=1.0,ao=None,key=1.0):
    gy,gx=np.gradient(H.astype(np.float32));nx,ny=-gx,-gy
    n=np.sqrt(nx*nx+ny*ny+1);nx/=n;ny/=n;nz=1/n;h,w=H.shape;m=max(h,w)
    yy,xx=np.mgrid[0:h,0:w].astype(np.float32);px=(xx-w/2)/m*persp;py=(yy-h/2)/m*persp # a camera close enough that flat faces still catch a gradient
    rx=2*nz*nx+px;ry=2*nz*ny+py
    box=lambda cx,cy,sx,sy,p=4:np.exp(-(np.abs((rx-cx)/sx)**p+np.abs((ry-cy)/sy)**p))
    soft=np.exp(-(((rx+.30)/.42)**2+((ry+.38)/.34)**2))
    env=.10+.95*box(-.55,-.62,.42,.20)+.55*box(.72,-.25,.12,.6)+.30*soft+.18*np.clip(-ry,0,1)+.10*np.clip(ry,0,1)
    diff=np.clip(-.42*nx-.62*ny+.66*nz,0,None)*key*.98+.26+.10*np.clip(-ny,0,1)
    A=lin(alb);sp=(.55*box(-.55,-.62,.46,.24,2)+.24*soft)*(1-rough)+.05*soft*rough
    paint=A*diff[...,None]+(sp*spec)[...,None]*np.array([1,.97,.92],np.float32)
    met=A*(.14*diff+1.75*env*(1-.45*rough)+.07)[...,None]
    c=paint*(1-metal[...,None])+met*metal[...,None]
    if ao is not None:c=c*ao[...,None]
    return c
def rrect(h,w,r,m=0):
    yy,xx=np.mgrid[0:h,0:w].astype(np.float32);qx=np.abs(xx-(w-1)/2)-(w/2-m-r);qy=np.abs(yy-(h-1)/2)-(h/2-m-r)
    return -(np.hypot(np.maximum(qx,0),np.maximum(qy,0))+np.minimum(np.maximum(qx,qy),0)-r)
def lines(h,w,rng,n,lmin,lmax,th,curve=.15,box=None):
    m=np.zeros((h,w),np.uint8);x0,y0,x1,y1=box or(0,0,w,h)
    for _ in range(n):
        x,y=rng.uniform(x0,x1),rng.uniform(y0,y1);a=rng.normal(.9,.7)*(1 if rng.random()<.7 else -1);L=rng.uniform(lmin,lmax);p=[(x,y)]
        for k in range(6):a+=rng.normal(0,curve/3);x+=math.cos(a)*L/6;y+=math.sin(a)*L/6;p.append((x,y))
        l=np.zeros((h,w),np.uint8) if False else m;cv2.polylines(l,[np.round(np.array(p)*8).astype(np.int32)],False,int(rng.uniform(90,255)),th,cv2.LINE_AA,3)
    return m.astype(np.float32)/255
def pedal(art,base,seed,wear=1.0,gloss=.75,holes=(),front=13,metalcol='#b9bcbd',under=None):
    rng=np.random.default_rng(seed);h,w=int(art.h*R),int(art.w*R);ink,a=art.arr();ink=ink/np.maximum(a[...,None],1e-3);bc=np.array(rgb(base),np.float32)
    d=rrect(h,w,7*R);yy,xx=np.mgrid[0:h,0:w].astype(np.float32);prof=lambda t,b:np.sqrt(np.clip(1-(1-np.clip(t/b,0,1))**2,0,1))
    b=4.0*R;side=prof(d,b)*9*R;lip=np.clip((h-yy-1)/(front*.86*R),0,1)*13*R;H=blur(np.minimum(side,np.minimum(lip,9*R)),2.4)
    H=H+noise(h,w,3.4,rng)*.045+noise(h,w,60,rng)*.9
    for _ in range(int(2+3*wear)): # dents
        x,y,s=rng.uniform(0,w),rng.uniform(0,h),rng.uniform(5,14);H-=np.exp(-((xx-x)**2+(yy-y)**2)/(2*s*s))*rng.uniform(.8,2.4)
    ridge=front*.60;edge=(np.exp(-d/(1.7*R))*.95+np.exp(-np.abs(h-yy-ridge*R)/(1.5*R))*.95)*smooth(fbm(h,w,46,rng,3),-.35,1.5)+np.exp(-np.hypot(np.minimum(xx,w-xx),np.minimum(yy,h-yy))/(6*R))*.55
    foot=np.zeros((h,w),np.float32)
    for x,y,r,kind in holes:
        if kind=='foot':foot=np.maximum(foot,np.exp(-np.maximum(np.hypot(xx-x*R,yy-y*R)-r*R,0)/(9*R)))
    f1=fbm(h,w,38,rng,6);f2=fbm(h,w,90,rng,6);f3=fbm(h,w,14,rng,4)
    chipv=.62*f3+.42*f1+edge*2.35*(.75+.5*wear)+foot*.55*wear;chip=smooth(chipv,2.55-.35*wear,2.62-.35*wear)
    deep=lines(h,w,rng,int(5+9*wear),30,190,1);chip=np.clip(np.maximum(chip,deep*(f1>.1)*.9),0,1)
    worn=smooth(.7*f2+.5*f3+foot*1.5*wear+edge*.6,2.0-.45*wear,2.5-.4*wear)*.9 # ink rubbed off, base paint shows
    scuff=np.clip(lines(h,w,rng,int(26*wear+8),20,150,1)*.55+blur(lines(h,w,rng,int(30*wear),10,60,2),1.2)*.3,0,1)
    ink=ink*(1-worn[...,None])+bc*worn[...,None]
    ink=ink*(1+.05*f3[...,None]*.5);ink=ink*(1-scuff[...,None]*.42)+np.minimum(bc*1.25+.16,1)*scuff[...,None]*.42
    lip=np.clip(cv2.dilate(chip,np.ones((5,5)))-chip,0,1);ink=ink*(1-.55*lip[...,None])+np.minimum(bc*.6+.35,1)*.55*lip[...,None]
    mc=np.array(rgb(metalcol),np.float32)*(1+.10*f3[...,None]);alb=np.clip(ink*(1-chip[...,None])+mc*chip[...,None],0,1);H=H-blur(chip,.8)*.9
    ao=np.ones((h,w),np.float32)
    for x,y,r,kind in holes: # hardware sits on the face: contact shadow plus a longer one away from the light
        q=np.hypot(xx-x*R,yy-y*R);ao*=1-.55*np.exp(-np.maximum(q-r*R,0)/(1.4*R));q2=np.hypot(xx-(x+2.6)*R,yy-(y+4.4)*R);ao*=1-.50*smooth(-(q2-r*R*.98),-4.5*R,2.2*R)
    grime=smooth(f2+.8*foot+.5*np.exp(-d/(7*R)),.8,2.8)*.42*wear;ao*=1-grime
    rough=np.clip(1-gloss+.22*smooth(f1,-.5,2)*wear+.4*scuff,0,1)
    c=shade(alb,chip,rough,H,ao=ao,spec=.6);dust=smooth(fbm(h,w,5,rng,3),1.7,3.2)*.06*wear;c=c+dust[...,None]*np.array([.8,.75,.65],np.float32)
    al=np.clip(d/1.2,0,1);return finish(c,al)
def finish(c,al,out=OUT):
    h,w=al.shape;W,Hh=int(round(w/R*out)),int(round(h/R*out));c=np.tanh(c*1.02)*1.0;q=cv2.resize(np.dstack([c*al[...,None],al]).astype(np.float32),(W,Hh),interpolation=cv2.INTER_AREA);a=q[...,3:];rgbv=srgb(q[...,:3]/np.maximum(a,1e-3));im=np.dstack([rgbv,a]);return (np.clip(im,0,1)*255+.5).astype(np.uint8)
def save(im,p,q=80):
    from PIL import Image;Image.fromarray(im,'RGBA' if im.shape[2]==4 else 'RGB').save(p,quality=q,method=6,alpha_quality=90)
