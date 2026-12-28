# Runs on a Mac: drives the real app over stdin. Uses BlackHole (a pretend interface whose output comes back as its input) when it's installed.
import json,os,subprocess,sys,threading,time
A='dist/Woodshed.app/Contents/MacOS/Woodshed';D='/tmp/wsdata';bad=[]
def ok(n,c,x=''):
    print(('PASS ' if c else 'FAIL ')+n,x,flush=True)
    if not c:bad.append(n)
class App:
    def __init__(s):
        s.ev=[];s.p=subprocess.Popen([A,'--headless'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1,env=dict(os.environ,WOODSHED_DATA=D));threading.Thread(target=s.rd,daemon=True).start()
    def rd(s):
        for l in s.p.stdout:s.ev.append(json.loads(l))
    def send(s,**k):s.p.stdin.write(json.dumps(k)+'\n')
    def wait(s,f,t=25,frm=0):
        e=time.time()+t
        while time.time()<e:
            for x in list(s.ev[frm:]):
                if f(x):return x
            time.sleep(.02)
        print('TIMEOUT',s.p.poll(),str([x for x in s.ev if x['ev']!='meter'][-2:])[:1500]);sys.exit(1)
    def do(s,f=lambda x:x['ev']=='state',**k):n=len(s.ev);s.send(**k);return s.wait(f,frm=n)
    def meters(s,t):n=len(s.ev);time.sleep(t);return [x for x in s.ev[n:] if x['ev']=='meter']
a=App();s=a.wait(lambda x:x['ev']=='state');print('devices',s['drivers']);ok('starts off',not s['on'])
if not s['drivers']:print('no sound devices on this machine');sys.exit(bool(bad))
def drums():a.send(cmd='drums.prog',bars=[{'t':96,'h':[[0,0,1],[24,1,1],[48,0,1],[72,1,1]]}],order=[0],loop=0,bpm=120,play=True,now=True)
s=a.do(cmd='power',on=True);ok('turns on',s['on'],(s['driver'],s['sr'] if s['on'] else 0,s['buffer'],s['sizes'],s['inputs'],s['err']))
drums();m=a.meters(3);ok('drums sound',max((x['out'] for x in m),default=-100)>-40,(m[-1] if m else 'no meters'));a.send(cmd='drums.stop')
bh=[d for d in s['drivers'] if d.startswith('BlackHole')]
if bh:
    s=a.do(cmd='device',driver=bh[0]);ok('one box, both ways',s['on'] and s['driver']==bh[0],(s['driver'],s['sr'],s['inMs'],s['outMs'],s['inputs'],s['err']))
    a.do(cmd='amp',kind='none');a.send(cmd='set',id='level',v=-20)
    drums();m=a.meters(3);ok('sound comes back in through the input',max(x['in'] for x in m)>-60,('in',max(x['in'] for x in m),'out',max(x['out'] for x in m)));a.send(cmd='drums.stop');a.do(cmd='amp',kind='crunch');time.sleep(1)
    for b in(32,64,256):s=a.do(lambda x:x['ev']=='state' and x['buffer']==b,cmd='device',buffer=b);m=a.meters(2);ok(f'buffer {b}',s['on'] and s['buffer']==b,('load% middle',sorted(x['load'] for x in m)[len(m)//2],'top',max(x['load'] for x in m),'drops',m[-1]['drops']))
    for p in('squeeze','quack','basement','velcro','banshee','lone','double','whirl','daydream','nightmare','moonreel','lantern'):a.send(cmd='set',id=p+'.on',v=1)
    a.send(cmd='board',order=['squeeze','quack','basement','velcro','banshee','lone','double','row','whirl','daydream','nightmare','moonreel','lantern']);m=a.meters(3);print('all twelve pedals: load%',sorted(x['load'] for x in m)[len(m)//2])
    a.do(cmd='rec',on=True);time.sleep(2);r=a.do(lambda x:x['ev']=='msg',cmd='rec',on=False);ok('recording',r['text'].startswith('Saved to'),r['text'])
pair=[d for d in s['drivers'] if ' in, ' in d]
if pair:s=a.do(cmd='device',driver=pair[0]);ok('two boxes at once',s['on'],(s['driver'],s['err'],s.get('inMs'),s.get('outMs')));m=a.meters(2);ok('two boxes: audio runs',len(m)>10,(m[-1] if m else ''))
for c in('clean','edge','lead','clean0','crunch'):s=a.do(cmd='amp',kind=c);ok('amp '+c,s['amp']['kind']==c)
for c in('cab112','cab212','rotary','cab412'):s=a.do(cmd='cab',kind=c);ok('cab '+c,s['cab']['kind']==c)
for k in('vintage','heavy','club','brushes','junk','lofi','cajon','box','dance','studio'):x=a.do(lambda x:x['ev']=='drums' and x['kit']==k and not x['busy'],cmd='drums.kit',id=k)
ok('all drum kits load',True);a.do(cmd='preset.save',name='Bright ♯');a.p.stdin.close();ok('quits cleanly',a.p.wait(20)==0);j=json.load(open(D+'/rig.json'));ok('settings saved','Bright ♯' in j['presets'])
sys.exit(bool(bad))
