# Knobs, switches, amp heads, cabs and the looper, drawn with the same light as the pedals.
import os,sys,math,numpy as np,cv2
from lib import *
import lib
from PIL import Image
O='/tmp/art/';os.makedirs(O,exist_ok=True)
class Scene:
    def __init__(s,w,h,seed,res=3):
        s.w,s.h,s.r=w,h,res;s.W,s.Ht=int(w*res),int(h*res);z=lambda v=0.:np.full((s.Ht,s.W),v,np.float32);s.alb=np.zeros((s.Ht,s.W,3),np.float32);s.metal=z();s.rough=z(.6);s.H=z();s.al=z();s.ao=z(1);s.rng=np.random.default_rng(seed);s.yy,s.xx=np.mgrid[0:s.Ht,0:s.W].astype(np.float32)
    def mask(s,draw):
        k=lib.R;lib.R=s.r
        try:a=Art(s.w,s.h);draw(a);return a.arr()[1]
        finally:lib.R=k
    def ink(s,draw):
        k=lib.R;lib.R=s.r
        try:a=Art(s.w,s.h);a.rng=s.rng;draw(a);c,al=a.arr();return c/np.maximum(al[...,None],1e-3),al
        finally:lib.R=k
    def add(s,m,col,metal=0,rough=.5,lift=1.,bevel=1.5,tex=None,shadow=2.,abs_=False):
        col=np.array(rgb(col),np.float32) if isinstance(col,str) else col
        if shadow:
            q=blur(np.roll(m,(int(shadow*s.r*1.0),int(shadow*s.r*.55)),(0,1)),shadow*s.r*.7+.1);s.ao*=1-.55*np.clip(q,0,1)*(1-m)
        d=cv2.distanceTransform((m>.5).astype(np.uint8),cv2.DIST_L2,5)/s.r;t=np.clip(d/max(bevel,.01),0,1);h=np.sqrt(np.clip(1-(1-t)**2,0,1))*lift*s.r+(tex if tex is not None else 0)
        s.H=s.H*(1-m)+((0 if abs_ else blur(s.H,2)*(m>0))+h)*m;s.alb=s.alb*(1-m[...,None])+col*m[...,None];s.metal=s.metal*(1-m)+metal*m;s.rough=s.rough*(1-m)+rough*m;s.al=np.maximum(s.al,m);s.ao=s.ao*(1-m)+m
    def print(s,draw):c,a=s.ink(draw);s.alb=s.alb*(1-a[...,None])+c*a[...,None];s.metal*=1-a*.8
    def wear(s,amt,metalcol=None):
        f=fbm(s.Ht,s.W,40,s.rng,6);g=smooth(fbm(s.Ht,s.W,150,s.rng,3),.2,2.8)*.26*amt;s.ao*=1-g;sc=lines(s.Ht,s.W,s.rng,int(40*amt),20,170,1)*.4;s.alb=s.alb*(1-sc[...,None]*.5)+(.75)*sc[...,None]*.5;s.rough=np.clip(s.rough+.2*smooth(f,-.5,2)*amt,0,1)
    def render(s,persp=.42,spec=.6,out=2.0,key=1.0):
        c=shade(s.alb,s.metal,s.rough,blur(s.H,.7),persp=persp,ao=s.ao,spec=spec,key=key);k=lib.R;lib.R=s.r
        try:return finish(c,s.al,out)
        finally:lib.R=k
def circ(x,y,r):return lambda a:(a.circ(x,y,r),a.fill('#fff'))
def rr(x,y,w,h,r):
    def f(a):
        c=a.c;c.new_sub_path();c.arc(x+w-r,y+r,r,-math.pi/2,0);c.arc(x+w-r,y+h-r,r,0,math.pi/2);c.arc(x+r,y+h-r,r,math.pi/2,math.pi);c.arc(x+r,y+r,r,math.pi,1.5*math.pi);c.close_path();a.fill('#fff')
    return f
def knob(name,body,cap,flutes=0,capmetal=0,size=40,skirt=None,rough=.35):
    s=Scene(size,size,hash(name)%999 if False else len(name)*7,8);c=size/2;q=np.hypot(s.xx/s.r-c,s.yy/s.r-c);t=np.arctan2(s.yy/s.r-c,s.xx/s.r-c);R0=c-2
    if skirt:s.add(np.clip((R0-q)*s.r,0,1),skirt,0,.35,2.5,2.4,shadow=0);R0-=3.4
    edge=R0-(.75*(.5+.5*np.cos(t*flutes))**.6 if flutes else 0);m=np.clip((edge-q)*s.r,0,1);s.add(m,body,0,rough,6,3.2,shadow=.8 if skirt else 0)
    rc=R0*.66;m=np.clip((rc-q)*s.r,0,1);s.add(m,cap,capmetal,.32,1.2,.9,shadow=.4)
    if capmetal:s.H+=np.sin(q*s.r*1.35)*.10*m
    s.wear(.7);im=s.render(persp=.7,spec=.9,out=3);save(im,O+name+'.webp',84)
def foot():
    s=Scene(40,40,3,8);c=20;x=s.xx/s.r-c;y=s.yy/s.r-c;q=np.hypot(x,y);m=np.clip((17.6-q)*s.r,0,1);s.add(m,'#a9adad',1,.4,1,1.2,shadow=0);s.H+=np.sin(np.arctan2(y,x)*3+q*0)*0
    hx=np.max([np.abs(x*math.cos(a)+y*math.sin(a)) for a in(0,math.pi/3,2*math.pi/3)],0);m=np.clip((14.4-hx)*s.r,0,1);s.add(m,'#c3c7c8',1,.25,2.6,1.3,shadow=.8);m=np.clip((11.6-q)*s.r,0,1);s.add(m,'#8f9495',1,.3,.6,.8,shadow=.4);m=np.clip((10.4-q)*s.r,0,1);s.add(m,'#d9dcdc',1,.12,5.5,8.5,shadow=.9);s.wear(.8);save(s.render(persp=.9,spec=1,out=3),O+'foot.webp',84)
def bezel():
    s=Scene(14,14,5,12);x=s.xx/s.r-7;y=s.yy/s.r-7;q=np.hypot(x,y);s.add(np.clip((6.4-q)*s.r,0,1),'#c9cccc',1,.2,1.6,1.6,shadow=0);s.add(np.clip((4.1-q)*s.r,0,1),'#4a0f0c',0,.15,2.2,4,shadow=.3);save(s.render(persp=.8,spec=1.2,out=4),O+'led.webp',88)
def jack():
    s=Scene(30,14,6,10);s.add(s.mask(rr(1,2,28,10,4)),'#26292a',0,.4,3,3,shadow=0);s.add(s.mask(rr(3,1,8,12,3)),'#b9bdbe',1,.25,2.6,3,shadow=.5);s.add(s.mask(rr(19,1,8,12,3)),'#b9bdbe',1,.25,2.6,3,shadow=.5);save(s.render(persp=.6,out=3),O+'patch.webp',84)
def tolex(s,m,col,seed=0,shadow=0,lift=6,bevel=6):
    t=noise(s.Ht,s.W,2.6,s.rng);t=np.abs(t)*-.55+noise(s.Ht,s.W,1.3,s.rng)*.12;s.add(m,col,0,.62,lift,bevel,tex=t*.9,shadow=shadow)
def wood(s,m,cols,plank=0,lift=5,bevel=4,vert=False,shadow=0):
    H,W=s.Ht,s.W;u=(s.xx if vert else s.yy);v=(s.yy if vert else s.xx);n=cv2.resize(noise(max(8,H//2),max(8,W//40),6,s.rng),(W,H),interpolation=cv2.INTER_CUBIC) if not vert else cv2.resize(noise(max(8,H//40),max(8,W//2),6,s.rng),(W,H),interpolation=cv2.INTER_CUBIC)
    pid=np.floor(u/(plank*s.r)) if plank else np.zeros_like(u);off=np.sin(pid*12.9898)*43758.5;off=off-np.floor(off);g=np.sin((u/s.r*.55+n*1.6+off*20+np.sin(v/s.r*.012+off*6)*3)*2.1)*.5+.5;fine=cv2.resize(noise(H,max(8,W//30),1.6,s.rng),(W,H)) if not vert else cv2.resize(noise(max(8,H//30),W,1.6,s.rng),(W,H))
    a,b=np.array(rgb(cols[0]),np.float32),np.array(rgb(cols[1]),np.float32);t=np.clip(g*.75+fine*.10+(off-.5)*.45,0,1)[...,None];c=a*(1-t)+b*t;gap=0
    if plank:q=(u/s.r)%plank;gap=np.exp(-np.minimum(q,plank-q)/.5);c=c*(1-.75*gap[...,None])
    s.add(m,c,0,.6,lift,bevel,tex=(fine*.18-g*.25-gap*3.5),shadow=shadow)
def cloth(s,m,c1,c2,p=2.6,kind='weave',shadow=0):
    x,y=s.xx/s.r,s.yy/s.r;a,b=np.array(rgb(c1),np.float32),np.array(rgb(c2),np.float32)
    if kind=='mesh':
        u=(x/p)%1-.5;v=((y/p*1.0+np.floor(x/p)*.5)%1)-.5;h=np.hypot(u,v);t=smooth(h,.27,.36);c=b*(1-t[...,None])+a*t[...,None];tex=t*2.2;s.add(m,c,.75*0+.0,.4,0,1,tex=tex,shadow=shadow)
    else:
        k=(np.floor(x/p)+np.floor(y/p))%2;w=np.where(k>0,np.abs(np.sin(math.pi*x/p)),np.abs(np.sin(math.pi*y/p)));stripe=((np.floor(x/p/3)+np.floor(y/p/3))%4==0);t=(.35+.65*w)[...,None];c=(np.where(stripe[...,None],b,a))*t;s.add(m,c,0,.85,0,1,tex=w*1.5,shadow=shadow)
def screw(s,x,y,r=3,col='#b8bcbd'):
    s.add(s.mask(circ(x,y,r)),col,1,.3,1.3,1.6,shadow=.8);a=s.rng.uniform(0,3);m=s.mask(lambda q:[(q.c.move_to(x-r*.7*math.cos(a+k),y-r*.7*math.sin(a+k)),q.c.line_to(x+r*.7*math.cos(a+k),y+r*.7*math.sin(a+k)),q.stroke('#fff',r*.28)) for k in(0,math.pi/2)]);s.H-=m*1.6;s.alb*=1-.6*m[...,None]
def corners(s,x0,y0,x1,y1,col,metal,z=26):
    for cx,cy,sx,sy in((x0,y0,1,1),(x1,y0,-1,1),(x0,y1,1,-1),(x1,y1,-1,-1)):
        def f(a):
            P=lambda u,v:(cx+sx*u,cy+sy*v);c=a.c;c.move_to(*P(-1.5,z));c.line_to(*P(-1.5,9));c.curve_to(*P(-1.5,2),*P(2,-1.5),*P(9,-1.5));c.line_to(*P(z,-1.5));c.curve_to(*P(z,8),*P(z*.55,z*.32),*P(z*.42,z*.42));c.curve_to(*P(z*.32,z*.55),*P(8,z),*P(-1.5,z));c.close_path();a.fill('#fff')
        s.add(s.mask(f),col,metal,.35,2.2,2.2,shadow=1.2);screw(s,cx+sx*z*.72,cy+sy*5.5,1.7);screw(s,cx+sx*5.5,cy+sy*z*.72,1.7)
AK=[148+i*78 for i in range(6)]
def amp(name,cover,panel,panelm,txt,grille,pipe,badge,cor,seed):
    s=Scene(700,300,seed);W,H=700,300
    s.add(s.mask(rr(70,288,60,11,3)),'#17181a',0,.8,2,2,shadow=0);s.add(s.mask(rr(570,288,60,11,3)),'#17181a',0,.8,2,2,shadow=0) # rubber feet
    body=s.mask(rr(4,18,692,272,11));(wood(s,body,cover,plank=34,lift=8,bevel=6) if isinstance(cover,tuple) else tolex(s,body,cover,lift=9,bevel=8))
    s.add(s.mask(rr(286,5,128,15,7)),'#2b1a12' if name!='crunch' else '#1b1c1d',0,.55,5,6,tex=noise(s.Ht,s.W,3,s.rng)*.4,shadow=2) # handle
    for x in(276,404):s.add(s.mask(rr(x,3,20,19,4)),pipe,1,.3,3,3,shadow=1);screw(s,x+10,12,2.6)
    s.add(s.mask(rr(24,40,652,140,5)),pipe,0 if name in('clean','edge') else 1,.35,2,1.6,shadow=1.5);op=s.mask(rr(27,43,646,134,4));cloth(s,op,*grille);x,y=s.xx/s.r,s.yy/s.r;ins=np.clip(np.minimum.reduce([x-27,673-x,(y-43),177-y])/11,0,1);s.ao*=1-op*(1-.45-.55*np.minimum(1,ins+.0))*1.0;s.ao*=1-op*.35*np.exp(-(y-43)/14)
    s.add(s.mask(rr(24,190,652,88,5)),pipe,0 if name in('clean','edge') else 1,.35,2,1.6,shadow=1.5);pm=s.mask(rr(27,193,646,82,4));br=cv2.resize(noise(s.Ht,24,1.2,s.rng),(s.W,s.Ht));pc=np.array(rgb(panel),np.float32)*(1+.05*br[...,None]);s.add(pm,pc,panelm,.42,.8,1,tex=br*(.10 if panelm else .02),shadow=0)
    for x0 in(37,663):
        for y0 in(202,266):screw(s,x0,y0,3)
    def art(a):
        for i,xk in enumerate(AK):
            a.ticks(xk,227,txt,24.5,11,1.1)
            for k in range(0,11,2):t=math.radians(-225+27*k);a.text('barlowc',str(k),xk+32*math.cos(t),227+32*math.sin(t)+2.6,8,txt)
        a.text('barlowc','INPUT',74,262,9.5,txt);a.text('barlowc','POWER',592,262,9.5,txt)
    s.print(art)
    s.add(s.mask(circ(74,229,14)),'#c6caca',1,.25,2.4,2.4,shadow=1.2);s.add(s.mask(circ(74,229,9.5)),'#8d9293',1,.3,1.2,1.4,shadow=.5);s.add(s.mask(circ(74,229,6.4)),'#0b0c0d',0,.3,0,1,shadow=0)
    s.add(s.mask(circ(592,229,11)),'#c6caca',1,.25,2.2,2.2,shadow=1);s.add(s.mask(circ(592,229,6)),'#303334',1,.4,.4,1,shadow=0) # toggle bushing; the bat is drawn live
    s.add(s.mask(circ(640,229,12.5)),'#c6caca',1,.22,2.4,2.4,shadow=1.2);q=np.hypot(x-640,y-229);t=np.arctan2(y-229,x-640);s.add(np.clip((9.4-q)*s.r,0,1),'#47100c',0,.1,3.4,8,tex=np.abs(np.cos(t*4))*2.2,shadow=0)
    bt=s.mask(lambda a:a.text('lobster','Woodshed',92,92,40,'#fff',align='l'));s.add(bt,badge,1,.22,2.6,1.5,shadow=1.6);u=s.mask(lambda a:(a.c.move_to(92,103),a.c.curve_to(140,97,190,99,236,104),a.c.curve_to(190,104,140,103,92,108),a.c.close_path(),a.fill('#fff')));s.add(u,badge,1,.22,2,1.4,shadow=1.4)
    corners(s,4,18,696,290,*cor);s.wear(1.1);save(s.render(persp=.34,spec=.5,key=.92),O+'amp_'+name+'.webp',76)
def speaker(s,x0,y0,r):
    x,y=s.xx/s.r-x0,s.yy/s.r-y0;q=np.hypot(x,y)/r;m=np.clip((1-q)*r*s.r/2,0,1);c=np.full_like(q,.10);c=np.where(q<.97,.30,c);c=np.where(q<.90,.12,c);sur=(q>.72)&(q<.90);c=np.where(sur,.16+.12*np.cos((q-.72)/.18*math.pi*4),c);cone=q<=.72;L=(-.42*x-.62*y)/(np.hypot(x,y)+1e-3);c=np.where(cone,.24-.10*L*np.clip(q/.72,0,1)+.02*np.sin(q*90),c);dome=q<.24;c=np.where(dome,.36+.16*L*(q/.24),c);return m,c.astype(np.float32),q
def cab(name,cover,grille,pipe,cor,spk,w=300,h=300,seed=1,badge=None):
    s=Scene(300,300,seed);top=300-h;x,y=s.xx/s.r,s.yy/s.r
    for fx in(30,230):s.add(s.mask(rr(fx,289,40,10,3)),'#17181a',0,.8,2,2,shadow=0)
    body=s.mask(rr(4,top+4,292,h-13,10));(wood(s,body,cover,plank=30,lift=8,bevel=6) if isinstance(cover,tuple) else tolex(s,body,cover,lift=9,bevel=8))
    b=20;X,Y,Ww,Hh=b,top+b,300-2*b,h-13-2*b+8;s.add(s.mask(rr(X,Y,Ww,Hh,5)),pipe,.0 if pipe.startswith('#e') else 1,.4,2,1.6,shadow=1.5);op=s.mask(rr(X+3,Y+3,Ww-6,Hh-6,4));cloth(s,op,*grille)
    see=np.zeros_like(x)+.10
    for sx,sy,sr in spk:m,c,q=speaker(s,sx,sy,sr);see=see*(1-m)+c*m;s.ao*=1-op*.35*np.clip(np.exp(-np.abs(q-1.0)*14),0,1)
    s.alb=s.alb*(1-op[...,None])+(s.alb*(.42+1.75*see[...,None])+see[...,None]*.16)*op[...,None]
    ins=np.clip(np.minimum.reduce([x-X-3,X+Ww-3-x,y-Y-3,Y+Hh-3-y])/10,0,1);s.ao*=1-op*(.5*(1-ins))
    if badge:s.add(s.mask(lambda a:a.text('lobster','Woodshed',X+12,Y+Hh-12,19,'#fff',align='l')),badge,1,.22,1.8,1,shadow=1)
    corners(s,4,top+4,296,291,*cor,z=22);s.wear(1.1);return s
def mic(s,x,y):
    s.add(s.mask(lambda a:(a.c.move_to(x+18,y+16),a.c.curve_to(x+60,y+40,x+70,y+90,x+60,300),a.stroke('#fff',4))),'#101112',0,.5,1.6,2,shadow=3)
    def body(a):a.c.save();a.c.translate(x,y);a.c.rotate(.7);a.poly([(-6,-10),(44,-6.5),(44,6.5),(-6,10)]);a.fill('#fff');a.c.restore()
    s.add(s.mask(body),'#2b2e2f',.6,.35,6,8,shadow=6);s.add(s.mask(circ(x-4,y-3,13.5)),'#8c9192',1,.4,7,11,tex=(np.sin(s.xx/s.r*4)*np.sin(s.yy/s.r*4))*1.0,shadow=5)
def cabs():
    E=lambda s,n:save(s.render(persp=.4,spec=.5,key=.95),O+'cab_'+n+'.webp',76)
    E(cab('1',"#d9cba6",('#7d5a3a','#a07a4c',2.6),'#ead9ab',('#c6caca',1),[(150,184,82)],h=236,seed=11,badge='#d9b45c'),'cab112')
    E(cab('2','#5a2d22',('#b9a377','#8c7750',2.6),'#d8b765',('#c9a24e',1),[(86,205,62),(214,205,62)],h=196,seed=12,badge='#e0c06a'),'cab212')
    E(cab('4','#1d1f20',('#4b4e4c','#6a6c66',2.4),'#c9ccc9',('#26292a',0),[(88,92,58),(212,92,58),(88,212,58),(212,212,58)],seed=13,badge='#dfe2e0'),'cab412')
    s=cab('f',('#8d8171','#5d5145'),('#b79b68','#94794a',3.2),'#6d5b46',('#3b3d3e',1),[(150,164,84)],h=262,seed=14);mic(s,176,150);E(s,'file')
    s=Scene(300,300,21);x,y=s.xx/s.r,s.yy/s.r;body=s.mask(rr(8,4,284,288,6));wood(s,body,('#6a3a1c','#3a1d0d'),lift=8,bevel=5) # rotary cabinet with its front off
    s.add(s.mask(rr(8,4,284,14,5)),'#4a2612',0,.35,3,3,shadow=2);s.add(s.mask(rr(4,284,292,12,3)),'#3a1d0d',0,.4,4,3,shadow=0)
    for y0,h0 in((28,104),(150,122)):
        m=s.mask(rr(26,y0,248,h0,3));s.add(m,'#1a0f09',0,.9,0,1,shadow=0);ins=np.clip(np.minimum.reduce([x-26,274-x,y-y0,y0+h0-y])/26,0,1);s.ao*=1-m*(.72*(1-ins));s.H-=m*0
        for k in(0,1):
            xx=(30,234)[k]
            for j in range(int(h0/12)):s.add(s.mask(rr(xx,y0+5+j*12,36,8,3)),'#7a4524',0,.4,2.6,3,shadow=2)
    s.add(s.mask(rr(124,112,52,20,3)),'#2c2f30',1,.4,3,3,shadow=2);s.add(s.mask(rr(140,96,20,20,3)),'#8d9293',1,.3,3,4,shadow=1.5) # horn driver and bearing
    s.add(s.mask(rr(72,256,156,10,2)),'#2c2f30',1,.4,2,2,shadow=1.5);s.add(s.mask(lambda a:a.text('lobster','Woodshed',150,146.5,14,'#fff')),'#e0c06a',1,.22,1.4,.8,shadow=.8);screw(s,20,10.5,2);screw(s,280,10.5,2);s.wear(1);E(s,'rotary')
def rotors():
    s=Scene(150,70,31,5);f=lambda a:(a.poly([(0,2),(12,0),(60,26),(90,26),(138,18),(150,20),(150,50),(138,52),(90,44),(60,44),(12,70),(0,68)]),a.fill('#fff')) # horn: one real bell, one dummy for balance
    s.add(s.mask(f),'#23262a',0,.3,16,20,shadow=0);s.add(s.mask(lambda a:(a.ell(7,35,7,33),a.fill('#fff'))),'#08090a',0,.6,0,2,shadow=0);s.add(s.mask(circ(75,35,11)),'#a9adae',1,.3,4,6,shadow=1);save(s.render(persp=.7,spec=.9,out=2.2),O+'horn.webp',84)
    s=Scene(150,84,32,5);s.add(s.mask(rr(1,1,148,82,5)),'#9a8a66',0,.7,14,26,tex=noise(s.Ht,s.W,2,s.rng)*.4,shadow=0);x,y=s.xx/s.r,s.yy/s.r;s.add(s.mask(lambda a:(a.poly([(34,10),(116,10),(104,74),(46,74)]),a.fill('#fff'))),'#120d08',0,.9,0,1,shadow=0)
    for yy in(8,76):s.add(s.mask(rr(1,yy-3,148,6,2)),'#5e5138',0,.6,2,2,shadow=1)
    save(s.render(persp=.7,out=2.2),O+'drum.webp',82)
def looper():
    from pedals import star_field
    W,H=1000,120;a=Art(W,H);a.rng=np.random.default_rng(5);a.rect(0,0,W,H);a.paint(a.grad([(0,'#101c2c'),(.6,'#1f3a4a'),(.85,'#2f5a58'),(1,'#1b2f2e')],0,H));star_field(a,270,'#f4ead0',70);K='#0b1413'
    a.radial(63,62,120,[(0,'#ff9b3a',.75),(.35,'#e2602a',.35),(1,'#e2602a',0)])
    for lay,(col,yb,hh) in enumerate((('#1a3436',92,34),('#10211f',104,44))):
        x=-10
        while x<W+20:
            hgt=hh*a.rng.uniform(.6,1.1);wd=hgt*.36
            if not(20<x<108):
                for j in range(4):t=j/4;a.poly([(x,yb-hgt*(1-t*.72)),(x+wd*(.35+.65*t),yb-hgt*(.62-t*.62)),(x-wd*(.35+.65*t),yb-hgt*(.62-t*.62))]);a.fill(col)
            x+=wd*a.rng.uniform(.9,1.7)
        a.rect(0,yb-1,W,40);a.fill(col)
    a.circ(63,55,40);a.fill('#0b1413',.55)
    for i in range(9):t=math.pi*(.08+.84*i/8);a.ell(63+27*math.cos(t),70+8*math.sin(t),4.8,3.8);a.fill('#7d8581' if i%2 else '#5d6562',keep=True);a.stroke(K,1)
    for s in(-1,1):a.c.move_to(63-s*17,75);a.c.line_to(63+s*15,66);a.stroke(K,7.4);a.c.move_to(63-s*17,75);a.c.line_to(63+s*15,66);a.stroke('#7a4a2a',5)
    for p,c in(([(63,24),(73,42),(80,55),(74,69),(63,72),(52,69),(46,55),(53,44),(56,50)],'#e8502a'),([(64,36),(71,50),(72,62),(63,69),(54,62),(56,52),(60,54)],'#f79a35'),([(63,49),(67,58),(63,67),(59,58)],'#ffe79a')):a.curve(p,True);a.fill(c)
    for i in range(12):a.circ(63+a.rng.uniform(-18,18),a.rng.uniform(16,42),a.rng.uniform(.4,1));a.fill('#ffc067')
    a.text('rye','Campfire',118,44,25,'#ffe2ad',K,4,align='l')
    save(pedal(a,'#38545a',77,.55,.7,[(63,55,0,'knob')],front=11),O+'looper.webp',80)
def carpet():
    rng=np.random.default_rng(3);n=256;b=np.zeros((n,n),np.float32)
    for _ in range(5200):
        x,y=rng.uniform(0,n,2);a=rng.uniform(0,math.pi);L=rng.uniform(3,8);v=float(rng.uniform(.25,1))
        for ox in(-n,0,n):
            for oy in(-n,0,n):
                if -9<x+ox<n+9 and -9<y+oy<n+9:cv2.line(b,(int(x+ox),int(y+oy)),(int(x+ox+L*math.cos(a)),int(y+oy+L*math.sin(a))),v,1,cv2.LINE_AA)
    c=np.dstack([.055+b*.085]*3)*np.array([1,1.04,1.0]);save((np.clip(c,0,1)*255).astype(np.uint8),O+'carpet.webp',60)
if __name__=='__main__':
    carpet()
    knob('k_black','#17181a','#232527',18);knob('k_cream','#e6d8b4','#efe4c8',14);knob('k_alu','#2a2c2e','#c9cccc',24,1);knob('k_red','#5a1512','#6d1d18',12);knob('k_amp','#141516','#c9ccce',20,1,52,'#1b1c1e')
    foot();bezel();jack();rotors();looper()
    amp('clean','#dccfa9','#4a2f20',0,'#f2e3bd',('#8a6844','#6d4d30',2.8),'#e9d8a6','#d9b45c',('#c6caca',1),41)
    amp('edge','#27405a','#e3d3a8',0,'#2a1a0c',('#a98d5c','#86693f',2.8),'#ead9ab','#e0c06a',('#c6caca',1),44)
    amp('crunch','#1c1e1f','#b98f43',1,'#1d140a',('#5b5e5a','#3b3e3c',2.6),'#d8b765','#e6c66d',('#26292a',0),42)
    amp('lead','#1f5a40','#17191a',0,'#e9efe6',('#2b2f2e','#070808',5,'mesh'),'#b9bdbc','#e3e7e5',('#2a2d2e',0),43)
    amp('file',('#94866f','#5c5042'),'#9c5f3c',1,'#1c0d06',('#b79b68','#94794a',3.4),'#7a5b3c','#e8d2a0',('#3b3d3e',1),44)
    cabs()
