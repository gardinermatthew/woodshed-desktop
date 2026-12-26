# The drum kit seen from above, drawn with the same light as the pedals and amps.
from gear import *
W,H=1000,344
SPOT=dict(kick=(505,150,78),snare=(392,248,60),hat=(262,226,54),crash=(300,92,74),tomh=(436,104,46),tomm=(556,100,50),toml=(648,238,70),ride=(738,104,86),congah=(100,112,46),congal=(112,238,54),tamb=(868,86,38),cowbell=(890,182,34),shaker=(836,262,30),clap=(926,272,32))
def disc(s,x,y,r):q=np.hypot(s.xx/s.r-x,s.yy/s.r-y);return np.clip((r-q)*s.r,0,1),q
def drum(s,x,y,r,shell,head='#e9e5d8',lugs=8,skin=False):
    m,q=disc(s,x,y,r+5);s.H*=1-m;s.add(m,shell,0,.25,16,7,shadow=9)
    for i in range(lugs):a=2*math.pi*(i+.5)/lugs;s.add(s.mask(circ(x+(r+3.5)*math.cos(a),y+(r+3.5)*math.sin(a),4)),'#c9cdcd',1,.25,4,2.2,shadow=1)
    m,q=disc(s,x,y,r);s.add(m,'#cfd3d3',1,.2,4,3,shadow=1.5);m,q=disc(s,x,y,r-5);c=np.array(rgb(head),np.float32);g=smooth(fbm(s.Ht,s.W,60,s.rng,5),-.6,1.6)[...,None];wear=np.exp(-(q/(r*.42))**2)[...,None];col=c*(1-.10*g)*(1-.16*wear)+np.array([.10,.09,.08])*.10*wear*g
    s.add(m,col,0,.6,.6,1.5,tex=noise(s.Ht,s.W,1.4 if not skin else 5,s.rng)*(.10 if not skin else .3),shadow=.0);s.ao*=1-m*.42*np.exp(-np.maximum(r-5-q,0)/4)
    if not skin:m2,_=disc(s,x,y,r*.0+.1)
def cym(s,x,y,r,col,bell=.22,tilt=.0):
    m,q=disc(s,x,y,r);s.H*=1-m;an=np.arctan2(s.yy/s.r-y,s.xx/s.r-x);tex=np.sin(q*s.r*.62)*.16+np.sin(q*s.r*.23+2)*.12;ham=noise(s.Ht,s.W,9,s.rng)*.35;c=np.array(rgb(col),np.float32)*(1+.20*np.cos(2*(an+.9))**9+.20*np.cos(2*(an-.6))**11)[...,None]*(1-.10*smooth(fbm(s.Ht,s.W,40,s.rng,5),-.3,1.8))[...,None]
    s.add(m,c,1,.34,7,r*.95,tex=tex+ham,shadow=11);m,_=disc(s,x,y,r*bell);s.add(m,np.array(rgb(col),np.float32)*1.05,1,.25,7,r*bell,shadow=.6);m,_=disc(s,x,y,5);s.add(m,'#3a2a22',0,.9,2,2,shadow=.8);m,_=disc(s,x,y,3.2);s.add(m,'#d4d8d8',1,.2,3,2,shadow=.5)
def stand(s,x,y,a,L=60):
    def f(q):q.c.move_to(x,y);q.c.line_to(x+L*math.cos(a),y+L*math.sin(a));q.stroke('#fff',6)
    s.add(s.mask(f),'#9ea3a4',1,.25,3,3,shadow=4)
def main():
    s=Scene(W,H,77,2.2);rug=s.mask(rr(178,10,650,324,16));x,y=s.xx/s.r,s.yy/s.r
    # rug
    b=np.minimum.reduce([x-178,828-x,y-10,334-y]);u=np.abs(((x-503)/46)%2-1)+np.abs(((y-172)/46)%2-1);c1,c2,c3=[np.array(rgb(k),np.float32) for k in('#5a1f1a','#1f2b3d','#b79a62')];c=np.where((u<.82)[...,None],c2,c1);c=np.where((np.abs(u-.82)<.07)[...,None],c3*.8,c);c=np.where((b<26)[...,None],c2*.8,c);c=np.where((np.abs(b-26)<2.2)[...,None]|((np.abs(b-10)<1.6)[...,None]),c3*.8,c);fz=noise(s.Ht,s.W,1.2,s.rng);c=c*(1+.16*fz[...,None])*(1-.22*smooth(fbm(s.Ht,s.W,90,s.rng,4),-.4,1.6))[...,None];s.add(rug,c,0,.95,2,2,tex=fz*.7,shadow=2)
    for (px,py,a) in((262,226,2.5),(300,92,-2.3),(738,104,-.7),(738,104,1.1),(300,92,2.0),(392,248,1.9),(648,238,.5),(648,238,2.2)):stand(s,px,py,a,104)
    # bass drum: a barrel lying down
    m=s.mask(rr(418,64,174,172,6));t=(x-418)/174;bar=np.sqrt(np.clip(1-((x-505)/90)**2,0,1));g=noise(s.Ht,s.W,1.1,s.rng);sp=np.clip(g-1.6,0,1)[...,None];c=np.array(rgb('#7d1a1c'),np.float32)*(1+.25*fbm(s.Ht,s.W,14,s.rng,3)[...,None])+sp*np.array([.9,.6,.45])*.6;s.add(m,c,.15,.22,0,2,shadow=10);s.H+=bar*46*s.r*m
    for yy in(62,220):hm=s.mask(rr(411,yy,188,18,5));s.add(hm,'#d8c79c',0,.35,3,3,shadow=3);s.H+=bar*46*s.r*hm*.35
    for lx in(438,470,540,572):s.add(s.mask(rr(lx-3,86,6,128,3)),'#cdd1d1',1,.22,4,3,shadow=1.5)
    s.add(s.mask(rr(486,226,38,54,5)),'#2a2c2e',.8,.35,3,3,shadow=4);s.add(s.mask(rr(490,232,30,42,4)),'#b6babb',1,.3,1.5,2,shadow=.5)
    red='#7d1a1c';drum(s,436,104,46,red,lugs=6);drum(s,556,100,50,red,lugs=6);drum(s,648,238,70,red);drum(s,392,248,60,'#c9cdcd','#ece9df',10)
    cym(s,262,226,54,'#b98a3a');cym(s,300,92,74,'#c39443');cym(s,738,104,86,'#ad7f38',.2)
    for (cx,cy,r) in((100,112,46),(112,238,54)):drum(s,cx,cy,r,'#8a4a1e','#d9b98a',6,True)
    # hand percussion
    m,q=disc(s,868,86,38);s.add(m*(q>25),'#a8652c',0,.4,6,5,shadow=6)
    for i in range(8):a=i*math.pi/4+.2;m,_=disc(s,868+31.5*math.cos(a),86+31.5*math.sin(a),7.5);s.add(m,'#d6c384',1,.25,2,4,shadow=1)
    s.add(s.mask(lambda a:(a.poly([(866,160),(908,150),(920,214),(880,220)]),a.fill('#fff'))),'#3b3f42',.9,.4,9,9,shadow=8);s.add(s.mask(lambda a:(a.poly([(878,213),(920,207),(921,215),(880,221)]),a.fill('#fff'))),'#15171a',.5,.6,1,2,shadow=0)
    q=np.hypot((x-836)*.83+(y-262)*.45,((y-262)*.8-(x-836)*.45)*1.45);s.add(np.clip((25-q)*s.r,0,1),'#2f7f8c',0,.3,15,20,shadow=8)
    for k,(dx,rot) in enumerate(((-9,-.25),(9,.3))): # two hands clapping, as wooden castanet discs
        q=np.hypot((x-926-dx)*1.15,(y-272));s.add(np.clip((23-q)*s.r,0,1),'#5b3018' if k else '#6e3c1f',0,.35,8,14,shadow=5)
    s.wear(.7);im=s.render(persp=.22,spec=.7,out=1.5,key=.98);save(im,O+'drumkit.webp',80)
if __name__=='__main__':main()
