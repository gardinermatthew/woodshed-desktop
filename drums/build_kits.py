# Turns public drum recordings into Woodshed's kits: picks hits at several strengths, mixes the mics, trims, levels, and packs each kit into one Ogg file plus an index.
# usage: build_kits.py <folder with the cloned libraries> <output folder>
import sys,os,re,subprocess,json,numpy as np
from concurrent.futures import ThreadPoolExecutor
D,OUT=sys.argv[1],sys.argv[2];SR=48000;os.makedirs(OUT,exist_ok=True)
VO=['kick','snare','rim','hat','loose','open','pedal','ride','bell','crash','tomh','tomm','toml','tamb','shaker','cowbell','clap','congah','congal','bongoh','bongol','triangle','click','clack']
U,R,V,W,M,G='sfzinstruments_karoryfer.unruly-drums','sfzinstruments_karoryfer.big-rusty-drums','sfzinstruments_virtuosity_drums','sfzinstruments_karoryfer.swirly-drums','freepats_muldjordkit','sfzinstruments_karoryfer.gogodze-phu-vol-i'
SHAPE=dict(kick=(4,3,.75,-9),snare=(5,4,.7,-9.5),rim=(3,3,.45,-15),hat=(4,4,.32,-23),loose=(3,3,.9,-20),open=(3,3,1.6,-19),pedal=(2,3,.3,-25),ride=(4,3,2.2,-23),bell=(2,3,2.0,-19),crash=(3,2,3.2,-14),tomh=(3,2,1.0,-11),tomm=(3,2,1.2,-11),toml=(3,2,1.5,-10.5),
 tamb=(1,6,.4,-22),shaker=(1,6,.3,-25),cowbell=(3,2,.45,-19),clap=(2,4,.4,-14),congah=(3,3,.6,-15),congal=(3,3,.7,-14),bongoh=(3,3,.4,-17),bongol=(3,3,.5,-16),triangle=(2,2,1.2,-25),click=(1,1,.1,-15),clack=(1,1,.1,-17))
# each mic: (regex, gain dB, pan -1..1). The first mic sets which hits exist; the rest are matched by hit strength and take number
def u(a,extra=()):return a
S={}
S['studio']=(U,dict(kick=[(r'k20/in/.*/kick_clean_',0,0),(r'k20/oh/.*/kick_clean_',-2,0)],snare=[(r's14/top/.*/s14_center_',0,0),(r's14/ohl/.*/s14_center_',1,-.7),(r's14/ohr/.*/s14_center_',1,.7)],rim=[(r's14/top/.*/s14_sstick_',0,0),(r's14/ohl/.*/s14_sstick_',2,-.7),(r's14/ohr/.*/s14_sstick_',2,.7)],
 hat=[(r'h14/cl/.*/hh_closed_tip_',0,.25),(r'h14/ohl/.*/hh_closed_tip_',0,-.8),(r'h14/ohr/.*/hh_closed_tip_',0,.8)],loose=[(r'h14/cl/.*/hh_loose_shank_',0,.25),(r'h14/ohl/.*/hh_loose_shank_',0,-.8),(r'h14/ohr/.*/hh_loose_shank_',0,.8)],open=[(r'h14/cl/.*/hh_open_tip_',0,.25),(r'h14/ohl/.*/hh_open_tip_',0,-.8),(r'h14/ohr/.*/hh_open_tip_',0,.8)],pedal=[(r'h14/cl/.*/hh_footchik_',0,.25)],
 ride=[(r'r20/cl/.*/ride_bow_',0,-.3),(r'r20/oh/.*/ride_bow_',0,-.2)],bell=[(r'r20/cl/.*/ride_bell_',0,-.3),(r'r20/oh/.*/ride_bell_',0,-.2)],crash=[(r'c16/cl/.*/cr_edge_',0,.35),(r'c16/oh/.*/cr_edge_',2,.1)],
 tomh=[(r's13/ohl/.*/s13_tom_clean_',0,-.1),(r's13/ohr/.*/s13_tom_clean_',0,.7)],tomm=[(r's14/top/.*/s14_tom_clean_',0,0),(r's14/ohl/.*/s14_tom_clean_',1,-.7),(r's14/ohr/.*/s14_tom_clean_',1,.7)],toml=[(r's22/top/.*/s22_tom_clean_vl',0,-.2),(r's22/ohl/.*/s22_tom_clean_vl',1,-.8),(r's22/ohr/.*/s22_tom_clean_vl',1,.6)]))
S['vintage']=(R,dict(kick=[(r'kick_24_nodamp/kick/kick/',0,0),(r'kick_24_nodamp/kick/oh/',2,0)],snare=[(r'snare_14/center/top/',0,0),(r'snare_14/center/btm/',-6,0),(r'snare_14/center/oh/',3,0)],rim=[(r'snare_14/tsidestick/top/',0,0),(r'snare_14/tsidestick/oh/',3,0)],hat=[(r'hihat_14/tc/cl/',0,.35),(r'hihat_14/tc/oh/',2,.1)],loose=[(r'hihat_14/lc_s/cl/',0,.35),(r'hihat_14/lc_s/oh/',2,.1)],open=[(r'hihat_14/open/cl/',0,.35),(r'hihat_14/open/oh/',2,.1)],pedal=[(r'hihat_14/chik/cl/',0,.35)],
 ride=[(r'ride_22/rd/cl/',0,-.35),(r'ride_22/rd/oh/',2,-.1)],bell=[(r'ride_22/bl/cl/',0,-.35),(r'ride_22/bl/oh/',2,-.1)],crash=[(r'crash_17/cr/cl/',-2,.4),(r'crash_17/cr/oh/',2,.1)],tomh=[(r'tom_14/center/cl/',0,.3),(r'tom_14/center/oh/',3,.1)],tomm=[(r'tom_15/center/cl/',0,0),(r'tom_15/center/oh/',3,0)],toml=[(r'tom_18/center/cl/',0,-.35),(r'tom_18/center/oh/',3,-.1)]))
S['brushes']=(R,dict(kick=[(r'kick_24/kick/kick/',0,0),(r'kick_24/kick/oh/',2,0)],snare=[(r'snare_14/brush/top/',0,0),(r'snare_14/brush/oh/',4,0)],rim=[(r'snare_14/sidestick/top/',0,0),(r'snare_14/sidestick/oh/',3,0)],hat=[(r'hihat_14/tc_brush/cl/',0,.35),(r'hihat_14/tc_brush/oh/',2,.1)],loose=[(r'hihat_14/lc_brush/cl/',0,.35),(r'hihat_14/lc_brush/oh/',2,.1)],open=[(r'hihat_14/open_brush/cl/',0,.35),(r'hihat_14/open_brush/oh/',2,.1)],pedal=[(r'hihat_14/chik/cl/',0,.35)],
 ride=[(r'ride_sizzle_19/brush/cl/',0,-.35),(r'ride_sizzle_19/brush/oh/',2,-.1)],bell=[(r'ride_sizzle_19/bl/cl/',0,-.35),(r'ride_sizzle_19/bl/oh/',2,-.1)],crash=[(r'crash_17/brush/cl/',-2,.4),(r'crash_17/brush/oh/',2,.1)],tomh=[(r'tom_14/brush/cl/',0,.3),(r'tom_14/brush/oh/',3,.1)],tomm=[(r'tom_15/brush/cl/',0,0),(r'tom_15/brush/oh/',3,0)],toml=[(r'tom_18/brush/cl/',0,-.35),(r'tom_18/brush/oh/',3,-.1)]))
def virt(mix):
    def q(d,a,p=0):return [(r'Samples/%s/%s/%s_%s_%s_'%(m,d,m,d,a),g,p if i==0 else p*.5) for i,(m,g) in enumerate(mix)]
    return dict(kick=q('kick','snoff'),snare=q('snare','center'),rim=q('snare','crossstick'),hat=q('hh','closed',.35),loose=q('hh','half',.35),open=q('hh','open',.35),pedal=q('hh','pedal',.35),ride=q('ride','ride',-.35),bell=q('ride','bell',-.35),crash=q('crash','crash',.35),tomh=q('htom','center',.25),tomm=q('ltom','muted',0),toml=q('ltom','center',-.3))
S['club']=(V,virt([('mid',0),('oh',0),('kickmic',-8)]));S['club'][1]['kick']=[(r'Samples/kickmic/kick/kickmic_kick_snoff_',0,0),(r'Samples/mid/kick/mid_kick_snoff_',-2,0),(r'Samples/oh/kick/oh_kick_snoff_',-4,0)]
S['lofi']=(V,virt([('lofi',0)]))
W1=lambda d,p=0:[(r'^Samples/%s/'%d,0,p),(r'^Samples/wet/%s/'%d,0,-p)]
S['junk']=(W,dict(kick=[(r'^Samples/kick_buzz/',0,0),(r'^Samples/marching_kick/.*_beater',-1,0)],snare=[(r'^Samples/snare_main/.*_top',0,0),(r'^Samples/snare_main/.*_btm',-4,0),(r'^Samples/wet/snare_main/.*_top',0,0)],rim=[(r'^Samples/cowbell/',0,.1)],hat=W1('hat_closed',.3),loose=W1('hat_sizzling',.3),open=W1('hat_open',.3),pedal=W1('hat_foot',.3),ride=W1('ride',-.35),bell=W1('splash_broken',-.3),crash=W1('crash_broken',.4),tomh=W1('tom_vhi',.3),tomm=W1('tom_xmed'),toml=W1('tom_floor',-.35)))
S['cajon']=(W,dict(kick=[(r'^Samples/cajon_kick/.*_front',0,0),(r'^Samples/cajon_kick/.*_rear',0,0)],rim=W1('darbouka',.2),pedal=W1('hat_foot',.3),ride=W1('ride',-.35),bell=W1('cowbell',-.3),crash=W1('splash',.35),tomh=W1('hbongo',.3),tomm=W1('lbongo'),toml=W1('djembe',-.3)))
S['heavy']=(M,dict(kick=[(r'samples/KdrumR/',0,0)],snare=[(r'samples/Snare1/',0,0)],hat=[(r'samples/HihatClosed/',0,0)],open=[(r'samples/HihatOpen/',0,0)],ride=[(r'samples/RideR/',0,0)],bell=[(r'samples/RideRBell/',0,0)],crash=[(r'samples/CrashR/',0,0)],tomh=[(r'samples/Tom1/',0,0)],tomm=[(r'samples/Tom3/',0,0)],toml=[(r'samples/Tom4/',0,0)]))
P=lambda d,n,p=0:[(r'Samples/perc/close/%s/%s'%(d,n),0,p),(r'Samples/perc/mid/%s/%s'%(d,n),0,p*.5)]
S['perc']=(V,dict(tamb=P('tambourine','Tamb1_Shake',.4),shaker=P('shaker','LShaker',-.4),cowbell=P('cowbell','Cowbell1_Normal',.2),congah=P('conga','Conga_22_HitN',-.45),congal=P('tumba','Tumba_24_HitN',-.3),bongoh=P('bongoh','BongoH',.45),bongol=P('bongol','BongoL',.3),triangle=P('triangle','Triangle1_Hit_',.5)))
S['clap']=('sgossner_VCSL',dict(clap=[(r'Struck Idiophones/Claps/',0,0)]))
S['slap']=(G,dict(snare=[(r'cajon/cnd/cajon_sl[1-3]_',0,0)],hat=[(r'cajon/cnd/cajon_rl[1-3]_',0,.1)]))
def git(lib,*a,**k):return subprocess.run(['git','-C',f'{D}/{lib}',*a],capture_output=True,**k)
def key(p):
    p=os.path.basename(p);q=re.search(r'vl(\d+)',p);r=re.search(r'rr(\d+)',p);v=re.search(r'_v(\d+)_|_(\d+)_\d+_rr',p);n=re.match(r'(\d+)-',p);a=int((q and q[1]) or (v and (v[1] or v[2])) or (n and n[1]) or 1);return a,int(r[1]) if r else 1
def load(f):
    r=subprocess.run(['ffmpeg','-v','error','-i',f,'-af','aresample=48000:resampler=soxr','-ac','2','-f','f32le','-'],capture_output=True).stdout;return np.frombuffer(r,np.float32).reshape(-1,2).astype(np.float64)
def bp(x,lo,hi):
    F=np.fft.rfft(x,axis=0);f=np.fft.rfftfreq(len(x),1/SR);g=1/np.sqrt(1+(lo/np.maximum(f,1e-3))**6)/np.sqrt(1+(f/hi)**8);return np.fft.irfft(F*g[:,None],len(x),axis=0)
def loud(x):
    m=(x**2).mean(1);n=480;c=np.concatenate([[0],np.cumsum(m)]);return 10*np.log10((c[n:]-c[:-n]).max()/n+1e-20)
def onset(x):
    a=np.abs(x).max(1);t=a.max()*.06;return max(0,int(np.argmax(a>t))-24)
def pan(x,g,p):
    k=10**(g/20);m=x*k;l,r=min(1,1-p),min(1,1+p);return m*np.array([l,r])
def make(lib,voice,mics):
    L,RR,sec,tgt=SHAPE[voice];names=[f for f in git(lib,'ls-tree','-r','--name-only','HEAD',text=True).stdout.split('\n') if re.search(r'\.(wav|flac)$',f,re.I)]
    sets=[{} for _ in mics]
    for i,(rx,_,_) in enumerate(mics):
        for f in sorted(names):
            if re.search(rx,f) and not re.search(r'_rel_',f):
                k=key(f)
                while k in sets[i]:k=(k[0],k[1]+100)
                sets[i][k]=f
        assert sets[i],(lib,voice,rx)
    ks=sorted(sets[0]);near=lambda s,k:s[min(s,key=lambda q:(abs(q[0]/max(a for a,_ in s)-k[0]/max(a for a,_ in sets[0])),abs(q[1]-k[1])))]
    if len(ks)>L*RR*2:ks=[ks[int(i)] for i in np.linspace(0,len(ks)-1,L*RR*2)]
    ks=sorted(set(ks));want=sorted({near(s,k) for s in sets for k in ks});root=f'{D}/{lib}'
    miss=[f for f in want if not os.path.exists(f'{root}/{f}')]
    for i in range(0,len(miss),150):r=git(lib,'checkout','HEAD','--',*miss[i:i+150]);assert r.returncode==0,r.stderr[-300:]
    hits=[]
    for k in ks:
        xs=[pan(load(f'{root}/{near(s,k)}'),g,p) for s,(_,g,p) in zip(sets,mics)];o=[onset(x) for x in xs];xs=[x[max(0,a-0 if i==0 else (a if abs(a-o[0])>1500 else o[0])):] for i,(x,a) in enumerate(zip(xs,o))];n=min(max(len(x) for x in xs),int(sec*SR*1.3));y=np.zeros((n,2))
        for x in xs:m=min(n,len(x));y[:m]+=x[:m]
        y=bp(np.vstack([np.zeros((2400,2)),y,np.zeros((2400,2))]),32 if voice in('kick','toml') else 55 if voice[:3]=='tom' else 90,19500)[2400:];y=y[onset(y):][:int(sec*SR)];hits.append(y)
    hits.sort(key=loud);hits=[h for h in hits if loud(h)>loud(hits[-1])-42];g=np.array_split(np.arange(len(hits)),L);out=[]
    for q in g:
        pick=[hits[q[int(i)]] for i in np.linspace(0,len(q)-1,min(RR,len(q)))] if len(q) else out[-1]
        lv=np.mean([loud(h) for h in pick]);out.append([h*10**((tgt-lv)/20) for h in pick])
    return out
def fades(h,swell=False): # the audible attack has to land on the beat, so anything that creeps in is cut to a short lead-in
    a=np.abs(h).max(1);e=np.convolve(a,np.ones(48)/48)[:len(a)];t=int(np.argmax(e>.35*e[:int(.12*SR)].max()));lead=int((.012 if swell else .0035)*SR);cut=max(0,t-lead);h=h[cut:].copy();n0=min(lead,96 if not swell else 380) if cut>20 else 24;h[:n0]*=(np.linspace(0,1,n0)**1.5)[:,None];n=int(len(h)*.3);h[-n:]*=(np.cos(np.linspace(0,np.pi,n))*.5+.5)[:,None];return h
def pack(name,kit):
    gap=1024;pos=gap;buf=[np.zeros((gap,2))];idx=[]
    for v,layers in kit.items():
        for li,l in enumerate(layers):
            for h in l:h=fades(h,v in('shaker','tamb') or (name=='cajon' and v in('hat','loose','open')));idx.append([VO.index(v),li,len(layers),pos,len(h)]);buf+=[h,np.zeros((gap,2))];pos+=len(h)+gap
    x=np.vstack(buf);pk=abs(x).max();s=min(1,.93/pk);x*=s;raw=(x*32767).round().clip(-32768,32767).astype('<i2').tobytes()
    subprocess.run(['ffmpeg','-v','error','-y','-f','s16le','-ar','48000','-ac','2','-i','-','-c:a','libvorbis','-q:a','5.5',f'{OUT}/{name}.ogg'],input=raw,check=True)
    with open(f'{OUT}/{name}.idx','wb') as f:np.array([len(idx),int(round(1e6/s))]+[a for r in idx for a in r],'<i4').tofile(f)
    print(f'{name:9s}{len(idx):4d} hits {len(x)/SR:6.1f}s  {os.path.getsize(f"{OUT}/{name}.ogg")/1e6:.2f} MB  peak {20*np.log10(pk):+.1f}',flush=True)
# ---- drum machines, made from scratch ----
rng=np.random.default_rng(5)
def t(s):return np.arange(int(s*SR))/SR
def sw(f0,f1,tau,s):q=t(s);return np.sin(2*np.pi*np.cumsum(f1+(f0-f1)*np.exp(-q/tau))/SR)
def nz(s,lo,hi):return bp(rng.standard_normal((int(s*SR),1)),lo,hi)[:,0]
def st(x,w=0):x=np.asarray(x);return np.stack([x,np.roll(x,int(w*40))],1) if w else np.stack([x,x],1)
def metal(s,fs,lo,hi):q=t(s);return bp(sum(np.sign(np.sin(2*np.pi*f*q+i)) for i,f in enumerate(fs))[:,None],lo,hi)[:,0]
M6=[205.3,304.4,369.6,522.7,540,800]
def machine(kind):
    k={};e=lambda s,d:np.exp(-t(s)/d);old=kind=='box'
    for a,dr in((0,.9),(1,1.3),(2,1.8)):
        b=lambda v,x,w=0:k.setdefault(v,[]).append([st(np.tanh(np.asarray(x)*dr)/np.tanh(dr) if v in('kick','snare','tomh','tomm','toml') else x,w)])
        b('kick',sw(120,49,.03,1.0)*e(1.0,.28)+.25*nz(1.0,1500,6000)*e(1.0,.003)*(1+a*.4) if old else sw(230,50,.028,.6)*e(.6,.15)+.35*nz(.6,900,9000)*e(.6,.004)*(1+a*.4))
        b('snare',(np.sin(2*np.pi*182*t(.4))*e(.4,.05)+.7*np.sin(2*np.pi*331*t(.4))*e(.4,.035))+(.55+a*.15)*nz(.4,900,9000)*e(.4,.07 if old else .11)*2.2)
        b('rim',bp((np.sin(2*np.pi*1667*t(.2))+np.sin(2*np.pi*455*t(.2)))[:,None],300,9000)[:,0]*e(.2,.012));b('hat',metal(.3,M6,7000,16000)*e(.3,.025 if old else .035)+(0 if old else .5)*nz(.3,6500,16000)*e(.3,.03));b('loose',metal(.8,M6,6500,16000)*e(.8,.11));b('open',metal(1.2,M6,6500,16000)*e(1.2,.24)+(0 if old else .4)*nz(1.2,6000,16000)*e(1.2,.2));b('pedal',metal(.2,M6,7000,14000)*e(.2,.016))
        b('ride',metal(1.6,[f*1.34 for f in M6],3800,14000)*(e(1.6,.05)+.35*e(1.6,.5)),.3);b('bell',bp((np.sign(np.sin(2*np.pi*540*t(.8)))+np.sign(np.sin(2*np.pi*800*t(.8))))[:,None],500,5000)[:,0]*(e(.8,.02)+.4*e(.8,.14)));b('crash',(metal(2.4,M6+[1130,1721],3000,16000)*.6+nz(2.4,4000,16000))*e(2.4,.6),.5)
        for v,f in(('tomh',165),('tomm',120),('toml',84)):b(v,sw(f*1.6,f,.04,.9)*e(.9,.2)+.06*nz(.9,400,4000)*e(.9,.03))
    for v in k:
        tg=SHAPE[v][3]
        k[v]=[[h*10**((tg-loud(h))/20) for h in l] for l in k[v]]
    return k
def crush(h):
    y=bp(np.vstack([h,np.zeros((400,2))]),110,5200)[:len(h)];y=np.repeat(y[::3],3,0)[:len(h)];y=np.pad(y,((0,len(h)-len(y)),(0,0)));p=abs(y).max()+1e-9;return np.round(np.tanh(y/p*1.6)*110)/110*p*.8
if __name__=='__main__':
    todo=sys.argv[3:] or ['studio','vintage','heavy','club','brushes','junk','lofi','cajon','box','dance','perc']
    for n in todo:
        if n in('box','dance'):pack(n,machine(n));continue
        lib,vs=S[n]
        with ThreadPoolExecutor(1) as ex:kit={v:make(lib,v,m) for v,m in vs.items()}
        if n=='cajon':
            for v,m in S['slap'][1].items():kit[v]=make(S['slap'][0],v,m)
            sh=make(V,'shaker',P('shaker','LShaker',.3));kit['hat']=[[h*10**(3/20) for h in l] for l in sh];tb=make(V,'tamb',P('tambourine','Tamb1_Shake',.3));kit['loose']=tb;kit['open']=tb
        if n=='heavy':kit['rim']=make(V,'rim',S['club'][1]['rim']);kit['pedal']=make(V,'pedal',S['club'][1]['pedal']);kit['loose']=[[h[:int(.8*SR)] for h in l] for l in kit['open']]
        if n=='lofi':kit={v:[[crush(h) for h in l] for l in ls] for v,ls in kit.items()}
        if n=='perc':
            kit['clap']=make('sgossner_VCSL','clap',S['clap'][1]['clap']);q=t(.06)
            for v,f in(('click',1800),('clack',1200)):c=st(np.sin(2*np.pi*f*q)*np.exp(-q/.009)+.3*np.sin(2*np.pi*f*2.7*q)*np.exp(-q/.003));kit[v]=[[c*10**((SHAPE[v][3]-loud(c))/20)]]
        pack(n,{v:kit[v] for v in VO if v in kit})
