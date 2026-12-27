import subprocess,json,threading,time,os,sys,glob,shutil
import numpy as np
os.chdir('/home/claude/woodshed-desktop')
env=dict(os.environ,HOME='/tmp/wh',WINEDEBUG='-all',FAKE_IN=r'Z:\home\claude\woodshed-desktop\test\guitar.wav',FAKE_OUT=r'Z:\tmp\fake_out.raw')
class App:
    def __init__(s,**e):
        s.ev=[];s.p=subprocess.Popen(['wine','dist/Woodshed.exe','--headless'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,env={**env,**e},text=True,bufsize=1);threading.Thread(target=s.rd,daemon=True).start()
    def rd(s):
        for l in s.p.stdout:
            try:s.ev.append(json.loads(l))
            except Exception as x:print('BAD',l[:200])
    def send(s,**k):s.p.stdin.write(json.dumps(k)+'\n')
    def wait(s,f,t=25,frm=0):
        e=time.time()+t
        while time.time()<e:
            for x in list(s.ev[frm:]):
                if f(x):return x
            time.sleep(.02)
        raise SystemExit('TIMEOUT; last '+str([x for x in s.ev if x['ev']!='meter'][-2:])[:900])
    def do(s,f=lambda x:x['ev']=='state',**k):n=len(s.ev);s.send(**k);return s.wait(f,frm=n)
    def meters(s,t):n=len(s.ev);time.sleep(t);return [x for x in s.ev[n:] if x['ev']=='meter']
    def quit(s):s.p.stdin.close();return s.p.wait(20)
def raw():a=np.fromfile('/tmp/fake_out.raw',dtype='<i4').reshape(-1,2)/2**31;return a
def ok(n,c,x=''):print(('PASS ' if c else 'FAIL ')+n,x)
if __name__=='__main__':
    for f in glob.glob('/tmp/wh/.wine/drive_c/users/*/AppData/Local/Woodshed/rig.*'):os.remove(f)
    a=App();s=a.wait(lambda x:x['ev']=='state');ok('starts off',not s['on'],s['drivers'])
    s=a.do(cmd='power',on=True);ok('picks the Volt over others at 128/48k',s['on'] and 'Volt' in s['driver'] and s['buffer']==128 and s['sr']==48000,(s['driver'],s['buffer'],s['sizes'],s['inputs'],s['err']))
    m=a.meters(4);ok('signal in and out',max(x['in'] for x in m)>-15 and max(x['out'] for x in m)>-20,('load%',max(x['load'] for x in m),'drops',m[-1]['drops'],'in',max(x['in'] for x in m),'out',max(x['out'] for x in m)))
    for b in (32,64,256):
        s=a.do(cmd='device',buffer=b);m=a.meters(3);ok(f'buffer {b}',s['buffer']==b and s['on'],('load%',round(float(np.median([x['load'] for x in m])),1),'drops',m[-1]['drops']))
    s=a.do(cmd='device',buffer=64)
    a.send(cmd='set',id='ampOn',v=0);time.sleep(.6);m=a.meters(2);ok('amp off is silent',max(x['out'] for x in m)<-80,max(x['out'] for x in m));a.send(cmd='set',id='ampOn',v=1);a.do(cmd='amp',kind='none');time.sleep(.5);m=a.meters(4);ok('no amp lets the guitar through',max(x['out'] for x in m)>-30);a.do(cmd='amp',kind='crunch')
    # captures through the picker list (seed the library in settings, as the picker would)
    s=a.do(cmd='amp',kind='file',path=r'Z:\etc\passwd') if False else None
    n=len(a.ev);a.send(cmd='amp',kind='file',path='Z:\\etc\\passwd');time.sleep(.5);ok('page cannot open files that were never picked',not any(x['ev']=='state' for x in a.ev[n:]))
    for c in('clean','edge','lead','clean0','none','crunch'):s=a.do(cmd='amp',kind=c);ok('head '+c,s['amp']['kind']==c)
    for c in('cab112','cab212','rotary','cab412'):s=a.do(cmd='cab',kind=c);ok('cab '+c,s['cab']['kind']==c)
    a.do(cmd='tuner',on=True);m=a.meters(1);ok('tuner mutes',m[-1]['out']<-60);a.do(cmd='tuner',on=False)
    a.do(cmd='rec',on=True);time.sleep(3);n=len(a.ev);s=a.do(lambda x:x['ev']=='msg',cmd='rec',on=False);ok('recording',s['text'].startswith('Saved to'),s['text'])
    a.send(cmd='set',id='drive',v=9);a.do(cmd='preset.save',name='Bright \u266f lead');a.send(cmd='set',id='drive',v=2);s=a.do(cmd='preset.load',name='Bright \u266f lead');ok('presets',s['params']['drive']==9 and s['preset'].startswith('Bright'),s['presets'])
    a.do(cmd='cab',kind='rotary');a.send(cmd='set',id='rotary.fast',v=1);m=a.meters(2);ok('rotary runs',m[-1]['drops']==0 and max(x['out'] for x in m)>-25,max(x['out'] for x in m));a.do(cmd='cab',kind='cab412')
    st=lambda:a.do(cmd='hello')
    ok('board has a starter set',st()['board']==['velcro','banshee','lone','double','row','daydream','lantern'],st()['board'])
    def setp(k,v):a.send(cmd='set',id=k,v=v)
    setp('lone.on',1);setp('daydream.on2',1);m=a.meters(2);ok('pedals run',m[-1]['drops']==0 and max(x['out'] for x in m)>-30,(max(x['load'] for x in m),max(x['out'] for x in m)))
    a.send(cmd='board',order=['whirl','lone','nope','lone','row','nightmare']);m=a.meters(1);ok('board reorder, bad ids dropped',st()['board']==['whirl','lone','row','nightmare'] and max(x['out'] for x in m)>-30,st()['board'])
    a.do(cmd='preset.save',name='Board test');a.send(cmd='board',order=['velcro']);setp('lone.on',0);ok('row break cannot be lost',st()['board']==['velcro','row']);s=a.do(cmd='preset.load',name='Board test');ok('preset keeps the board',s['board'][0]=='whirl' and s['params']['lone.on']==1)
    setp('lantern.type',2);setp('lantern.on',1);a.send(cmd='board',order=['lone','row','lantern']);m=a.meters(1.5);ok('reverb pedal runs',m[-1]['drops']==0 and max(x['out'] for x in m)>-30 and st()['board'][-1]=='lantern')
    a.send(cmd='board',order=['lone','amp','whirl']);ok('old boards still load',st()['board']==['lone','row','whirl'],st()['board'])
    s=a.do(cmd='device',buffer=32)
    for p in('squeeze','quack','basement','velcro','banshee','lone','double','whirl','daydream','nightmare','moonreel','lantern'):setp(p+'.on',1)
    a.send(cmd='board',order=['squeeze','quack','basement','velcro','banshee','lone','double','row','whirl','daydream','nightmare','moonreel','lantern']);m=a.meters(4);ok('all twelve at 32 samples',m[-1]['drops']==0,('load%',round(float(np.median([x['load'] for x in m])),1),'drops',m[-1]['drops']))
    s=a.do(cmd='device',buffer=64)
    a.send(cmd='set',id='ampOn',v=0);time.sleep(.6);m=a.meters(2);ok('amp off is silent',max(x['out'] for x in m)<-80,max(x['out'] for x in m));a.send(cmd='set',id='ampOn',v=1);a.do(cmd='amp',kind='none');time.sleep(.5);m=a.meters(4);ok('no amp lets the guitar through',max(x['out'] for x in m)>-30);a.do(cmd='amp',kind='crunch')
    def lp(d,w=.4):a.send(cmd='loop',do=d);return a.meters(w)[-1]['loop']
    x=lp('main',2);ok('loop records',x['st']==1 and x['pos']>1,x);x=lp('main',1);ok('loop plays',x['st']==2 and x['len']>1.5,x);x=lp('main',1);ok('loop layer',x['st']==3 and x['layers']==2);lp('main');x=lp('undo');ok('loop undo',x['layers']==1 and x['undo']==2);s=a.do(cmd='device',buffer=128);x=a.meters(.5)[-1]['loop'];ok('loop survives buffer change',x['st']==2 and x['len']>1.5,x);a.do(cmd='device',buffer=64);x=lp('stop',2);ok('loop stops',x['st']==4);x=lp('clear');ok('loop clears',x['st']==0 and x['len']==0)
    n=len(a.ev);a.send(cmd='panel');s=a.wait(lambda x:x['ev']=='state',frm=n);ok('driver reset request reopens',s['on'],s['buffer'])
    for bad in('{','[]','{"cmd":5}','{"cmd":"set","id":"drive","v":"x"}','{"cmd":"set","id":"level","v":1e99}'):a.p.stdin.write(bad+'\n')
    s=a.do(cmd='hello');ok('ignores malformed input',s['params']['level']<=6,s['params']['level']);ok('quits cleanly',a.quit()==0)
    # settings persist, capture loads from library
    f=glob.glob('/tmp/wh/.wine/drive_c/users/*/AppData/Local/Woodshed/rig.json')[0];j=json.load(open(f));nam=r'Z:\home\claude\deps\namcore\example_models\A2.nam';a1=nam.replace('A2','wavenet_a1_standard');ir=r'Z:\tmp\ir441.wav'
    from wave import open as wo
    w=wo('/tmp/ir441.wav','wb');w.setparams((2,2,44100,0,'NONE',''));h=np.zeros((4000,2));h[0]=.9;h[60]=-.4;w.writeframes((h*32000).astype('<i2').tobytes());w.close()
    ol={k:v for k,v in j['presets']['Board test'].items()};op={k:v for k,v in ol['params'].items() if not k.startswith('lantern')};j['presets']['Old wet']={**ol,'board':['lone','amp','whirl'],'params':{**op,'reverbOn':1,'reverbSize':6,'reverbMix':30}};j['presets']['Old dry']={**ol,'params':{**op,'reverbOn':0}};nb={k:v for k,v in ol.items() if k!='board'};j['presets']['Oldest']={**nb,'params':{'drive':4,'reverbOn':1,'reverbSize':3,'reverbMix':20}}
    j['amps']=[nam,a1,r'Z:\etc\passwd'];j['cabs']=[ir];json.dump(j,open(f,'w'));a=App();s=a.wait(lambda x:x['ev']=='state');ok('settings persist',s['preset']=='Board test' and s['board'][-1]=='lantern' and s['buffer']==64,s['driver'])
    s=a.do(cmd='preset.load',name='Old wet');ok('old reverb setting becomes the pedal',s['board']==['lone','row','whirl','lantern'] and s['params']['lantern.on']==1 and s['params']['lantern.decay']==6 and abs(s['params']['lantern.mix']-4.2)<.01,s['board']);s=a.do(cmd='preset.load',name='Old dry');ok('old dry preset stays dry',s['params']['lantern.on']==0);s=a.do(cmd='preset.load',name='Oldest');ok('oldest presets keep reverb only',s['params']['lantern.on']==1 and 'lantern' in s['board'] and not any(v for k,v in s['params'].items() if k.endswith('.on') and k!='lantern.on'))
    a.do(cmd='power',on=True)
    for p in(nam,a1):
        s=a.do(lambda x:x['ev']=='state' and not x['loading'],cmd='amp',kind='file',path=p);m=a.meters(4);ok('capture '+p.split('\\')[-1],s['amp']['path']==p,('load%',round(float(np.median([x['load'] for x in m])),1),'drops',m[-1]['drops'],'out',max(x['out'] for x in m)))
    s=a.do(cmd='device',buffer=32);m=a.meters(3);ok('capture at 32 samples',s['buffer']==32,('load%',round(float(np.median([x['load'] for x in m])),1),'drops',m[-1]['drops']))
    s=a.do(cmd='cab',kind='file',path=ir);ok('44.1k stereo IR loads',s['cab']['path']==ir)
    s=a.do(lambda x:x['ev']=='msg',cmd='amp',kind='file',path=r'Z:\etc\passwd');ok('junk capture gives a message',s['bad'],s['text'][:90])
    a.quit();x=raw();ok('output finite and under full scale',np.isfinite(x).all() and abs(x).max()<=.9,round(float(abs(x).max()),3))
    a=App(FAKE_UNPLUGGED='1');a.wait(lambda x:x['ev']=='state');s=a.do(cmd='power',on=True);ok('unplugged gives a clear error',not s['on'] and len(s['err'])>20,s['err']);a.quit()
    for f in glob.glob('/tmp/wh/.wine/drive_c/users/*/Music/Woodshed/*.wav')[-2:]:
        import wave;w=wave.open(f);print(os.path.basename(f),w.getnchannels(),'ch',w.getframerate(),round(w.getnframes()/w.getframerate(),2),'s')

    import wave as wv
    sr=48000;f0=110*2**(7/1200);y=np.zeros(sr*4);N=sr/f0;tt=np.arange(sr*4)/sr
    for h in range(1,12):y+=.2/h*np.sin(2*np.pi*f0*h*tt*(1+.00004*h*h))*np.exp(-tt*.4*h)
    w=wv.open('/tmp/note.wav','wb');w.setparams((1,2,sr,0,'NONE',''));w.writeframes((y*32000).astype('<i2').tobytes());w.close()
    a=App(FAKE_IN=r'Z:\tmp\note.wav');a.wait(lambda x:x['ev']=='state');a.do(cmd='power',on=True);a.do(cmd='tuner',on=True);m=a.meters(3);hz=[x['hz'] for x in m if x.get('hz')];c=1200*np.log2(np.median(hz)/110);ok('tuner reads a note 7 cents sharp',5<c<10,round(float(c),1));a.quit()
