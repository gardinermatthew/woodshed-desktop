import math,sys,os,numpy as np
from lib import *
H=230;ROW=(35,79)
LAY={'n':(120,{4:[(32,33),(88,33),(32,82),(88,82)],3:[(32,33),(88,33),(60,82)]},[60]),'mid':(160,{5:[(30,33),(80,33),(130,33),(55,82),(105,82)]},[36,124]),'rv':(176,{6:[(34,33),(88,33),(142,33),(34,82),(88,82),(142,82)]},[88]),'reel':(236,{7:[(33,33),(90,33),(146,33),(203,33),(61,82),(118,82),(175,82)]},[196]),'wide':(236,{7:[(33,33),(90,33),(146,33),(203,33),(61,82),(118,82),(175,82)]},[40,196])}
FY=192
def star_field(a,n,h,y1,r=(.3,.9),al=.9):
    for _ in range(n):a.circ(a.rng.uniform(4,a.w-4),a.rng.uniform(4,y1),a.rng.uniform(*r));a.fill(h,al*a.rng.uniform(.4,1))
def squeeze(a):
    a.all('#5b8799');a.rays(60,140,28,240,'#6b9bad',.55)
    a.rect(0,106,120,9);a.fill('#22333b');a.c.save();a.rect(0,106,120,9);a.c.clip()
    for i in range(-2,18):a.poly([(i*9,115),(i*9+4.5,115),(i*9+13.5,106),(i*9+9,106)]);a.fill('#f2c230')
    a.c.restore();a.rect(44,115,32,6);a.fill('#22333b');a.rect(22,121,76,5);a.fill('#22333b')
    for i in range(14): # splash
        t=math.pi*(i/13);s=1 if math.cos(t)>0 else -1
        if abs(math.cos(t))>.45:a.c.move_to(60+44*math.cos(t),132-3*math.sin(t));a.c.line_to(60+(54+5*(i%2))*math.cos(t),132-14*math.sin(t)+4);a.stroke('#f6efdc',1.6)
    a.ell(60,132.5,43,7.5);a.fill('#e4552f',keep=True);a.stroke('#22333b',1.8);a.ell(48,129.5,22,2);a.fill('#ff9d6b',.8)
    for s in(-1,1): # popping eyes
        a.circ(60+s*13,130,6.4);a.fill('#fbf6e6',keep=True);a.stroke('#22333b',1.5);a.circ(60+s*14.5,130.5,2);a.fill('#22333b')
    a.c.move_to(54,137);a.c.curve_to(57,135,63,135,66,137);a.stroke('#22333b',1.5)
    a.rect(14,140,92,5);a.fill('#22333b')
    a.text('alfa-slab-one','SQUEEZE',60,165,19,'#fbf6e6','#22333b',3.2,sx=1.16)
    a.rect(0,170,120,60);a.fill('#22333b',.0)
def quack(a):
    a.all('#e9a81f');a.rays(60,142,22,260,'#f6c945',.9)
    a.c.save();a.rect(0,176,120,54);a.c.clip();a.rect(0,176,120,54);a.fill('#1f8a8c')
    for j in range(4):
        a.c.move_to(-6,181+j*9)
        for i in range(9):a.c.curve_to(-6+i*16+4,176+j*9,-6+i*16+12,176+j*9,-6+i*16+16,181+j*9)
        a.stroke('#7fd0c4',1.6,.9)
    a.c.restore();K='#23190c'
    a.curve([(17,182),(14,160),(30,150),(40,147),(35,132),(50,120),(66,126),(69,143),(66,154),(86,157),(103,150),(104,168),(92,184),(50,190)],True);a.fill('#fff8e2',keep=True);a.stroke(K,2.4)
    a.curve([(58,164),(72,160),(88,163),(80,175),(64,175)],True);a.fill('#f1e2b8',keep=True);a.stroke(K,1.6)
    a.poly([(39,134),(14,124),(12,130),(30,140),(10,146),(15,152),(41,146)]);a.fill('#ee6a1f',keep=True);a.stroke(K,2.2);a.poly([(38,136),(22,134),(30,140),(24,145),(39,143)]);a.fill('#8c2417')
    a.circ(52,133,4.6);a.fill('#fff',keep=True);a.stroke(K,1.5);a.circ(50.8,133.4,2);a.fill(K)
    for i,(x,y) in enumerate([(49,119),(54,117),(59,119)]):a.c.move_to(56,122);a.c.line_to(x,y-4);a.stroke(K,1.8)
    a.c.save();a.c.translate(91,137);a.c.rotate(-.13);a.text('bangers','QUACK!',0,5,19,'#fff8e2',K,3.4);a.c.restore()
def basement(a):
    a.all('#20262b');
    for y in range(0,150,9):
        for x in range(-10,130,20):a.rect(x+(10 if y//9%2 else 0)+.6,y+.6,18.8,7.8);a.fill('#2b343a' if (x*7+y*3)%5 else '#333e45')
    a.poly([(38,108),(82,108),(120,176),(120,230),(0,230),(0,176)]);a.fill('#0c0f11')
    n=7
    for i in range(n):
        t=i/(n-1);y=112+t**1.35*66;hw=20+t**1.2*44;y2=112+((i+.62)/(n-1))**1.35*66;c=['#ffd36b','#e9ad4a','#b87f38','#80592f','#523c27','#33291f','#221e1a'][i]
        a.poly([(60-hw,y),(60+hw,y),(60+hw+3,y2),(60-hw-3,y2)]);a.fill(c);a.c.move_to(60-hw,y);a.c.line_to(60+hw,y);a.stroke('#fff0c0' if i<3 else c,.8,.8)
    a.radial(60,110,46,[(0,'#ffe08a',.75),(1,'#ffe08a',0)])
    for x,y,s in((22,185,1),(97,181,.8)):
        for k in(-1,1):a.ell(x+k*4.6*s,y,2.9*s,1.8*s,k*.35);a.fill('#ffe04a');a.ell(x+k*4.6*s,y,.7*s,1.7*s);a.fill('#0c0f11')
    w=lambda X,Y:(60+(X-60)*(.62+.55*(Y-136)/26),Y)
    a.text('anton','BASEMENT',60,166,25,'#f4ead0','#0c0f11',3.4,warp=w,sx=1.13)
def velcro(a):
    a.all('#e8dfc8');r=a.rng;a.rect(0,0,120,230);a.fill('#d8472b',.0);cx,cy=60,141
    for k in range(3800): # fur
        t=r.uniform(0,2*math.pi);q=math.sqrt(r.uniform(0,1));x=cx+q*47*math.cos(t);y=cy+q*31*math.sin(t);an=math.atan2(y-cy,(x-cx)*.8)+r.normal(0,.35);L=r.uniform(4,9)*(1+.5*q);c=['#6d2f8e','#8b45ad','#a765c9','#54206f','#c489e0'][int(r.integers(0,5))]
        a.c.move_to(x,y);a.c.curve_to(x+L*.4*math.cos(an),y+L*.4*math.sin(an),x+L*.8*math.cos(an+.3),y+L*.8*math.sin(an+.3),x+L*math.cos(an+.5),y+L*math.sin(an+.5));a.stroke(c,r.uniform(.6,1.1))
    K='#241029'
    for x,s in((43,11),(76,8.5)):
        a.circ(x,128,s);a.fill('#fffbe8',keep=True);a.stroke(K,2);a.circ(x+1.5,129,s*.42);a.fill(K);a.circ(x-.5,126.6,s*.15);a.fill('#fff')
    a.curve([(30,146),(60,150),(92,143),(84,160),(60,167),(38,161)],True);a.fill('#3a0d1c',keep=True);a.stroke(K,2)
    a.text('rubik-dirt','VELCRO',60,162.5,15,'#ffd23c',K,1.8,sx=.98)
    for i in range(7):
        x=36+i*8;y=147.5+(1.6 if 1<i<5 else 0);a.poly([(x,y),(x+5,y+.3),(x+2.5,y+4)]);a.fill('#fffbe8')
def banshee(a):
    a.all('#a83a22')
    for i in range(15):a.ell(60,140,9+i*10.5,8+i*10.5);a.stroke('#d9693a' if i%2 else '#7c2415',3.4,.6)
    r=a.rng;K='#2a0d0a'
    for s in(-1,1): # hair whipping outward
        for i in range(30):
            y0=112+i*.7;x=60+s*r.uniform(4,15);e=60+s*r.uniform(38,66);y1=r.uniform(96,176);a.c.move_to(x,y0);a.c.curve_to(60+s*28,y0-10,60+s*30,y1+r.uniform(-24,24),e,y1);a.stroke(['#f7e6cf','#e8c9a6','#fff7e8','#caa07e'][i%4],r.uniform(1,2.4))
    a.curve([(60,106),(76,113),(80,130),(74,150),(66,166),(60,170),(54,166),(46,150),(40,130),(44,113)],True);a.fill('#fff4e0',keep=True);a.stroke(K,2)
    for s in(-1,1):a.curve([(60+s*5,126),(60+s*11,120),(60+s*16,125),(60+s*11,132)],True);a.fill(K);a.circ(60+s*11,126.5,1.5);a.fill('#ff5a2e');a.c.move_to(60+s*4,120);a.c.line_to(60+s*16,115);a.stroke(K,1.8);a.c.move_to(60+s*10,133);a.c.line_to(60+s*9,142);a.stroke('#caa07e',1.3)
    a.ell(60,151,7.4,12.5);a.fill(K);a.ell(60,157,4.4,5);a.fill('#a83a22')
    for t in('BANSHEE',):
        w=lambda X,Y:(X,Y+((X-60)/52)**2*-9);a.text('metal-mania',t,60,214,20,'#fff4e0',K,3.4,warp=lambda X,Y:(X,Y),sx=1.1) if False else a.text('metal-mania',t,60,180,23,'#ffd9a0',K,3.6,warp=w,sx=1.08)
def lone(a):
    a.all('#2f8f5b');a.rect(0,0,120,230);a.paint(a.grad([(0,'#1f6f50'),(.45,'#3aa569'),(.62,'#f3c65a'),(.72,'#ee8a3c'),(.8,'#c94f2c')],0,205))
    a.circ(60,140,27);a.fill('#fbe08a');
    for i in range(5):a.rect(30,146+i*4.4,60,1+i*.5);a.fill('#f0a14a')
    K='#16382a';a.poly([(0,150),(12,150),(15,139),(31,139),(35,152),(52,156),(80,155),(84,143),(88,143),(90,136),(106,136),(109,148),(120,150),(120,230),(0,230)]);a.fill('#8c3a26');a.poly([(0,160),(30,157),(62,163),(120,156),(120,230),(0,230)]);a.fill(K)
    for x,y,s in((17,171,1),(105,169,.8)):
        a.c.set_line_cap(cairo.LINE_CAP_ROUND);a.c.move_to(x,y+4);a.c.line_to(x,y-24*s);a.stroke(K,5.4*s);a.c.move_to(x,y-7*s);a.c.line_to(x-8*s,y-7*s);a.c.line_to(x-8*s,y-15*s);a.stroke(K,3.6*s);a.c.move_to(x,y-11*s);a.c.line_to(x+8*s,y-11*s);a.c.line_to(x+8*s,y-19*s);a.stroke(K,3.6*s)
    a.star(60,128,20);a.fill('#fff6dc',keep=True);a.stroke(K,2.4);p=[(60+(20 if i%2==0 else 8.4)*math.cos(-math.pi/2+math.pi*i/5),128+(20 if i%2==0 else 8.4)*math.sin(-math.pi/2+math.pi*i/5)) for i in range(10)]
    for i in range(0,10,2):a.poly([(60,128),p[i],p[(i+1)%10]]);a.fill('#d9b765',.85)
    a.text('rye','LONE STAR',60,172,16.5,'#fff0c4',K,3,sx=1.04)
def double(a):
    a.all('#1d2422');a.rect(0,0,80,230);a.fill('#7b2320');a.rect(80,0,80,230);a.fill('#1e4d46')
    for i in range(9):
        for s,c in((-1,'#93332c'),(1,'#2b655b')):a.poly([(80,40+i*26),(80+s*90,-10+i*26),(80+s*90,2+i*26),(80,52+i*26)]);a.fill(c,.55)
    G='#e0b75a';K='#150f0b'
    for x,c,c2,l in((40,'#d9791f','#f6b04a',.5),(120,'#8f3a12','#c86526',.75)):
        a.rect(x-3,97,6,30);a.fill(c2);  # the pour
        a.poly([(x-22,114),(x+22,114),(x+17.5,154),(x-17.5,154)]);a.fill('#f3efe2',.22);yl=154-38*l
        f=(yl-114)/40;hw=22-4.5*f;a.poly([(x-hw+1.6,yl),(x+hw-1.6,yl),(x+16,151),(x-16,151)]);a.fill(c);a.ell(x,yl,hw-1.6,2.6);a.fill(c2)
        a.c.save();a.c.translate(x+5,yl+9);a.c.rotate(.4);a.rect(-6,-6,12,12);a.fill('#fff1cf',.55,keep=True);a.stroke('#fff7e4',1,.8);a.c.restore()
        a.poly([(x-22,114),(x+22,114),(x+17.5,154),(x-17.5,154)]);a.stroke('#fbf4e0',1.7);a.c.move_to(x-15,120);a.c.line_to(x-12.5,146);a.stroke('#ffffff',2,.6)
        for i in range(5):t=math.pi*(1.15+.175*i);a.c.move_to(x+9*math.cos(t)*.9,yl-3+3*math.sin(t));a.c.line_to(x+15*math.cos(t),yl-3+11*math.sin(t));a.stroke(c2,1.3)
    a.rect(78.8,0,2.4,146);a.fill(G);a.text('limelight','DOUBLE POUR',80,173,19,G,K,3.2,sx=1.06);a.c.move_to(14,178);a.c.line_to(146,178);a.stroke(G,1)
def whirl(a):
    a.all('#20586f');cx,cy=60,146;N=9;cols=['#f2e3c0','#e8703a','#20586f','#f0b23a','#b9335b','#20586f']
    for i in range(N*2):
        c=cols[i%6];p=[];q=[]
        for k in range(64):
            r=2+k*3.1;t=2*math.pi*i/(N*2)+3.3*math.log(1+r/9);p.append((cx+r*math.cos(t),cy+r*math.sin(t)));t+=math.pi/N;q.append((cx+r*math.cos(t),cy+r*math.sin(t)))
        a.poly(p+q[::-1]);a.fill(c)
    a.rect(0,0,120,104);a.paint(a.grad([(0,'#163f52',.88),(.78,'#163f52',.74),(1,'#163f52',0)],0,112))
    K='#12232b';a.curve([(24,146),(42,132),(60,127),(78,132),(96,146),(78,159),(60,164),(42,159)],True);a.fill('#fbf3dc',keep=True);a.stroke(K,2.6);a.circ(cx,cy,14);a.fill('#b9335b',keep=True);a.stroke(K,2)
    p=[(cx+k*.19*math.cos(k*.34),cy+k*.19*math.sin(k*.34)) for k in range(66)];a.poly(p,False);a.stroke('#fbf3dc',2);a.circ(cx+4,cy-5,2.4);a.fill('#fff')
    for i in range(7):t=math.pi*(1.2+.1*i);a.c.move_to(cx+38*math.cos(t),cy+4+21*math.sin(t));a.c.line_to(cx+46*math.cos(t),cy+4+29*math.sin(t));a.stroke(K,2)
    w=lambda X,Y:(X,Y+4*math.sin((X-20)/13));a.text('shrikhand','Whirl',60,179,21,'#fbf3dc',K,3.6,warp=w)
def daydream(a):
    W=a.w;a.all('#f3dcc6');a.rect(0,0,W,230);a.paint(a.grad([(0,'#7fb3c8'),(.35,'#c5d3d0'),(.55,'#f8d9b4'),(.72,'#f3ae97'),(1,'#d98aa0')],0,216))
    a.circ(118,150,38);a.fill('#fff1cf',.9);a.circ(118,150,46);a.stroke('#fff1cf',1.6,.7);a.circ(118,150,54);a.stroke('#fff1cf',1.1,.5)
    def cloud(x,y,s,c,sh,al=1):
        a.c.new_path()
        for dx,dy,r in((-20,3,9),(-9,-4,12),(6,-7,13),(19,1,10),(0,5,13)):a.circ(x+dx*s,y+dy*s,r*s)
        a.fill(c,al);a.rect(x-29*s,y+3*s,58*s,9*s);a.fill(c,al);a.ell(x+2*s,y+10*s,26*s,2.4*s);a.fill(sh,.5)
    for x,y,s in((28,18,.55),(196,62,.7),(118,57,.45),(14,92,.6),(222,104,.6)):cloud(x,y,s,'#ffffff','#a9c4cf',.42)
    K='#4a3350'; # sleeping whale adrift in the sky
    a.curve([(72,160),(80,141),(104,133),(130,135),(150,147),(163,140),(166,131),(158,122),(170,124),(176,131),(184,124),(195,126),(186,134),(176,141),(168,156),(150,170),(118,177),(88,174)],True);a.fill('#476f93',keep=True);a.stroke(K,2.2)
    a.curve([(74,163),(92,166),(120,167),(146,163),(134,173),(112,177),(88,174)],True);a.fill('#e9efe6')
    for i in range(6):a.c.move_to(84+i*9,167+i*.2);a.c.curve_to(88+i*9,170,92+i*9,173,95+i*8,174);a.stroke('#9db8c0',1)
    a.c.move_to(88,156);a.c.curve_to(91,159.5,96,159.5,99,156);a.stroke('#fff',2);a.curve([(116,168),(128,176),(132,186),(120,181)],True);a.fill('#38597a',keep=True);a.stroke(K,1.6)
    a.star(104,126,3,.35,4);a.fill('#fff');a.text('pacifico','z',150,128,12,'#fff');a.text('pacifico','z',160,121,8,'#fff')
    cloud(74,190,.85,'#fff6ea','#e2a3a5');cloud(162,191,.8,'#fff6ea','#e2a3a5');cloud(118,197,1.15,'#ffffff','#e2a3a5')
    a.text('pacifico','Daydream',118,204,22,'#fff7e6',K,4.4)
def lantern(a):
    W=a.w;cx=88;a.all('#5a3513');A=['#8a5a22','#754717','#5e3711','#48290c','#331c08','#201106']
    a.rect(0,0,W,230);a.fill('#c98a35')
    for i in range(6): # a hall of arches going back into the dark
        s=1-.145*i;hw=80*s;top=130-124*s;bot=130+92*s;a.rect(0 if i==0 else cx-hw-6*s,0 if i==0 else top-14*s,W if i==0 else 2*hw+12*s,230 if i==0 else bot-top+14*s);a.fill(A[i] if i else '#a86f2a');a.c.move_to(cx-hw,bot);a.c.line_to(cx-hw,top+hw*.8);a.c.curve_to(cx-hw,top+hw*.1,cx-hw*.5,top,cx,top);a.c.curve_to(cx+hw*.5,top,cx+hw,top+hw*.1,cx+hw,top+hw*.8);a.c.line_to(cx+hw,bot);a.c.close_path();a.fill(A[i],keep=True);a.stroke('#e2ac57',1.1,.65-.08*i)
    a.radial(cx,146,88,[(0,'#ffdf8c',.95),(.3,'#ffb846',.55),(1,'#ff9a2a',0)]);K='#1c0f06'
    a.c.new_path();a.c.arc(cx,127,8.5,math.pi,0);a.stroke(K,2.4);a.poly([(cx-11,132),(cx+11,132),(cx+7,126),(cx-7,126)]);a.fill(K);a.poly([(cx-11,133),(cx+11,133),(cx+14,160),(cx-14,160)]);a.fill('#fff0b8',keep=True);a.stroke(K,2.6)
    a.curve([(cx,137),(cx+6,149),(cx+3,157),(cx-3,157),(cx-6,149)],True);a.fill('#ff8a1f');a.curve([(cx,145),(cx+2.6,152),(cx,157),(cx-2.6,152)],True);a.fill('#fff6d0')
    for x in(cx-5,cx+5):a.c.move_to(x,133);a.c.line_to(x*1.0+(1.4 if x>cx else -1.4),160);a.stroke(K,1.2)
    a.rect(cx-16,160,32,5);a.fill(K);a.text('cinzel-decorative','LAN',41,163,19,'#ffe9b0',K,3.2);a.text('cinzel-decorative','TERN',134,163,19,'#ffe9b0',K,3.2)
def nightmare(a):
    W=a.w;a.all('#6d1518');a.rect(0,0,W,230);a.paint(a.grad([(0,'#1a0b12'),(.45,'#3c0d18'),(.75,'#8f1d1c'),(1,'#5a1015')],0,216));r=a.rng;K='#0d0508'
    a.circ(118,142,56);a.fill('#d8412a',.55);a.circ(118,142,44);a.fill('#f08a3c',.55)
    for s in(-1,1): # bare trees reaching in
        for j in range(5):
            x=118+s*(118-j*7);y=214;an=-math.pi/2-s*(.10+.12*j)
            def br(x,y,an,L,lw,d):
                if d==0 or lw<.4:return
                x2,y2=x+L*math.cos(an),y+L*math.sin(an);a.c.move_to(x,y);a.c.curve_to(x+L*.4*math.cos(an+.25),y+L*.4*math.sin(an+.25),x+L*.7*math.cos(an-.2),y+L*.7*math.sin(an-.2),x2,y2);a.stroke(K,lw)
                for q in range(2):br(x2,y2,an+r.uniform(-.75,.75),L*r.uniform(.55,.8),lw*.62,d-1)
            br(x,y,an,34-j*3,5.4-j*.7,5)
    def eye(x,y,s,rot=0):
        a.c.save();a.c.translate(x,y);a.c.rotate(rot);a.c.scale(s,s);a.curve([(-10,0),(0,-6),(10,0),(0,5)],True);a.fill('#f7e9a8',keep=True);a.stroke(K,1.4);a.ell(0,-.4,1.5,5);a.fill(K);a.c.restore()
    for x,y,s,o in((20,118,.5,.2),(216,114,.55,-.2),(62,57,.38,0),(176,57,.4,.1),(118,57,.34,0),(12,60,.36,.2),(226,58,.36,-.2)):eye(x,y,s,o)
    a.curve([(68,214),(70,170),(80,148),(96,130),(118,125),(140,130),(156,148),(166,170),(168,214)],True);a.fill('#170a10',keep=True);a.stroke(K,2)
    eye(100,146,1.25,.32);eye(136,146,1.25,-.32)
    a.curve([(80,166),(98,173),(118,175),(138,173),(156,166),(150,188),(136,200),(118,204),(100,200),(86,188)],True);a.fill('#c2241f',keep=True);a.stroke(K,2)
    for i in range(10):
        t=i/9;x=84+t*68;y=167.4+7.5*math.sin(math.pi*t);h=11+4*math.sin(math.pi*t);a.poly([(x-3.6,y),(x+3.6,y),(x,y+h)]);a.fill('#fff3cf')
        x=88+t*60;y=189+13*math.sin(math.pi*t);a.poly([(x-3,y),(x+3,y),(x,y-9)]);a.fill('#efdba8')
    a.text('creepster','NIGHT',39,168,23,'#ffd75a',K,4);a.text('creepster','TERROR',195,168,23,'#ffd75a',K,4)
def moonreel(a):
    W=a.w;a.all('#2b2350');a.rect(0,0,W,230);a.paint(a.grad([(0,'#1d1a44'),(.5,'#3d2a66'),(.8,'#8a3f6b'),(1,'#c8605a')],0,216));star_field(a,90,'#ffeec9',150);K='#17122e';cx,cy=70,149
    for i,c in enumerate(('#f6d27a','#ee9a55','#d9604f','#8f3f73')): # the tape streams off behind it, striped like an old record sleeve
        o=i*9;a.c.move_to(cx+8,cy-34+o);a.c.curve_to(150,cy-44+o,180,cy-8+o,246,cy-34+o);a.stroke(c,9.4)
    a.c.move_to(cx+8,cy-39);a.c.curve_to(150,cy-49,180,cy-13,246,cy-39);a.stroke(K,1.6);a.c.move_to(cx+8,cy-2);a.c.curve_to(150,cy-12,180,cy+24,246,cy-2);a.stroke(K,1.6)
    a.circ(cx,cy,45);a.fill(K);a.circ(cx,cy,42.5);a.paint(a.grad([(0,'#fff6dc'),(1,'#dcc79a')],cy-42,cy+42))
    for x,y,r in((-24,-22,5),(20,-27,3.4),(30,6,4.4),(-31,8,3),(-12,31,4.2),(16,29,2.6)):a.circ(cx+x,cy+y,r);a.fill('#c9b182',.75)
    for k in range(3): # three windows, like a tape reel's
        t=k*2*math.pi/3-math.pi/2;a.circ(cx+20*math.cos(t),cy+20*math.sin(t),9.6);a.fill('#3d2a66',keep=True);a.stroke(K,2)
    a.circ(cx,cy,6.4);a.fill('#d9604f',keep=True);a.stroke(K,2);a.circ(cx,cy,2);a.fill(K)
    a.star(208,118,5,.35,4);a.fill('#fff6dc');a.star(150,108,3.4,.35,4);a.fill('#fff6dc')
    a.text('limelight','Moon Reel',94,211,22,'#fff0c9',K,4.2)
DEF={ # fn, layout, knob count, base paint, wear, gloss, tick colour, label shade
 'squeeze':(squeeze,'n',4,'#8fb0bc',.9,.7,'#f6f0dd'),'quack':(quack,'n',4,'#f0c060',.75,.8,'#4a2c08'),'basement':(basement,'n',4,'#4a555c',1.35,.45,'#c9c1a8'),'velcro':(velcro,'n',4,'#f2ead4',1.15,.55,'#54206f'),'banshee':(banshee,'n',4,'#c96a4a',1.2,.7,'#ffe9cf'),
 'lone':(lone,'n',3,'#7fc39a',1.3,.72,'#e9f6dc'),'double':(double,'mid',5,'#8a7440',.8,.85,'#e0b75a'),'whirl':(whirl,'n',3,'#6f9fae',1.0,.8,'#f2e3c0'),'daydream':(daydream,'wide',7,'#f5ead8',.65,.8,'#4a3350'),'lantern':(lantern,'rv',6,'#c08a48',1.05,.72,'#ffe2a0'),'moonreel':(moonreel,'reel',7,'#574a86',.95,.7,'#f6d27a'),'nightmare':(nightmare,'wide',7,'#7a3a34',1.45,.5,'#ffcf7a')}
def make(k):
    fn,lay,n,base,wear,gloss,tick=DEF[k];w,kn,ft=LAY[lay];a=Art(w,H);a.rng=np.random.default_rng(sum(map(ord,k)));fn(a)
    for x,y in kn[n]:a.ticks(x,y,tick,18.6)
    holes=[(x,y,15.2,'knob') for x,y in kn[n]]+[(x,FY,13.5,'foot') for x in ft];return pedal(a,base,sum(map(ord,k))*7,wear,gloss,holes)
if __name__=='__main__':
    from PIL import Image;os.makedirs('/tmp/art',exist_ok=True);ks=sys.argv[1:] or list(DEF)
    for k in ks:save(make(k),f'/tmp/art/{k}.webp')
    row=lambda q:(lambda I:(lambda S:([S.paste(im,(sum(i.width+14 for i in I[:j]),0),im) for j,im in enumerate(I)],S)[1])(Image.new('RGB',(sum(i.width+14 for i in I),I[0].height),(28,28,27))))([Image.open(f'/tmp/art/{x}.webp') for x in q])
    A=row([k for k in DEF if LAY[DEF[k][1]][0]<150]);B=row([k for k in DEF if LAY[DEF[k][1]][0]>=150]);S=Image.new('RGB',(max(A.width,B.width),A.height+B.height+14),(28,28,27));S.paste(A,(0,0));S.paste(B,(0,A.height+14));S.save('/tmp/sheet.png')
