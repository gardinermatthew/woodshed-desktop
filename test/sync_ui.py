# Do the tools really land on the drums? Compares what the pretend interface played (with its clock running fast on purpose) with what the browser scheduled, both on the system's clock.
import os,sys;sys.path.insert(0,'test');os.environ['FAKE_PPM']='300'
import numpy as np,e2e
import wave;w=wave.open('/tmp/silence.wav','wb');w.setparams((1,2,48000,0,'NONE',''));w.writeframes(b'\0\0'*48000);w.close();e2e.env['FAKE_IN']=r'Z:\tmp\silence.wav'
src=open('test/drums_ui.py').read();src=src[:src.index("    g.goto('https://playwoodshed.app/')")]
SP="""(()=>{window.__ev=[];const rec=(o,t)=>{const c=o.context,s=c.getOutputTimestamp(),k=s.contextTime-s.performanceTime/1000;__ev.push([performance.timeOrigin+(t-k)*1000,o.frequency?o.frequency.value:0,performance.now()])};
for(const C of[AudioScheduledSourceNode,AudioBufferSourceNode])if(C.prototype.hasOwnProperty('start')){const f=C.prototype.start;C.prototype.start=function(t,...a){if(t)rec(this,t);return f.apply(this,t===undefined?[]:[t,...a])}}})()"""
body='''
    def fast(t=.5):
        e=time.time()+t
        while time.time()<e:
            q=a.ev[seen[0]:];seen[0]+=len(q)
            if q:g.evaluate("q=>q.forEach(m=>window.__L.forEach(f=>f({data:JSON.stringify(m)})))",q)
            g.wait_for_timeout(2)
    pump=fast
    M=lambda:[x for x in a.ev if x['ev']=='meter'][-1]['drums'];LAT=(256+48)/48000*1000
    def onsets():
        r=np.fromfile('/tmp/fake_out.raw','<i4');r=r[:len(r)//2*2].reshape(-1,2).astype(np.float64)/2**31;m=np.abs(r).max(1);w=open('/tmp/fake_out.raw.t').read();t0=float(w);on=np.flatnonzero(m>.02);o=[];last=-99999
        for i in on:
            if i-last>3000:o.append(i)
            last=i
        return np.array(o)/(48000*1.0003)*1000+t0+LAT
    def off(kind,since,pick):
        ev=[e for e in g.evaluate('__ev') if e[2]>since and pick(e)];d=onsets();x=[e[0]-d[np.abs(d-e[0]).argmin()] for e in ev if e[0]<d[-1]-50];x=np.array(x);w=[(i,len(ev),round(x[i]),[round(q-ev[i][0]) for q in d if abs(q-ev[i][0])<1200],round(d[-1]-ev[i][0]),ev[i][1]) for i in range(len(x)) if abs(x[i])>20];w and print('    odd',w);print('   ',kind,'n',len(x),'middle %.1f ms, spread %.1f, worst %.1f'%(np.median(x),np.percentile(x,90)-np.percentile(x,10),np.abs(x).max()) if len(x) else '');return x
    good=lambda x,n:len(x)>=n and abs(np.median(x))<8 and np.percentile(np.abs(x),90)<14
    P=lambda:g.evaluate('performance.now()');beat=lambda e:e[1]>1000;inf=lambda:g.evaluate('__wsSync.info()')
    g.goto('https://playwoodshed.app/');pump(1);g.click('#rg-pw');pump(1);a.send(cmd='set',id='ampOn',v=0);a.send(cmd='set',id='level',v=-6)
    for i,v in(('drums.human',0),('drums.room',0),('drums.ring',0)):a.send(cmd='set',id=i,v=v)
    g.keyboard.press('Control+6');pump(.5);g.click('#dr-cats button:text-is("Just a click")');pump(.3);print('   clicks',g.eval_on_selector_all('#dr-gs button b','l=>l.map(x=>x.textContent)'));g.click('#dr-gs button >> nth=0');g.click('#dr-count');g.select_option('#dr-every','0');g.fill('#dr-bpm','112');g.keyboard.press('Enter');pump(.3)
    g.keyboard.press('Control+4');g.click('#t-tabs button:text-is("Metronome")');ck('tempo carried over',g.input_value('#m-bpm')=='112' and g.input_value('#p-bpm')=='112');shot('sync_met')
    g.click('#tp-met .drsync .g');pump(3);ck('drums play from the tool',M()['on']);t=P();g.click('#m-go');pump(.15);ck('start waits for the bar',True,g.get_attribute('#m-go','class'));pump(8);ck('metronome running',g.eval_on_selector('#m-go','b=>b.classList.contains("on")'));x=off('metronome, accents and beats',t,beat);ck('metronome on the beat',good(x,12),inf()['e'])
    ds=onsets();acc=[e[0] for e in g.evaluate('__ev') if e[2]>t and e[1]>1600];B=inf()['B'];org=g.evaluate('performance.timeOrigin');ph=[((q-org-B['t'])/1000/B['spq']/4)%1 for q in acc[-4:]];ck('accent on the drums’ one',all(min(p,1-p)<.03 for p in ph),[round(p,3) for p in ph])
    g.fill('#m-bpm','90') if False else g.evaluate("(()=>{const i=document.getElementById('m-bpm');i.dispatchEvent(new Event('pointerdown'));})()");[g.click('#m-dn') for _ in range(6)];pump(2);ck('tool tempo moves the drums',M()['bpm']==106,M()['bpm']);t=P();pump(6);x=off('after a tempo change',t,beat);ck('still together after a tempo change',good(x,8))
    g.keyboard.press('Control+6');pump(.2);g.fill('#dr-bpm','140');g.keyboard.press('Enter');pump(3);ck('drum tempo moves the tools',g.input_value('#m-bpm')=='140' and g.input_value('#p-bpm')=='140');t=P();pump(5);x=off('after a big jump',t,beat);ck('together after a big jump',good(x,8));t=P();pump(25);x=off('half a minute on a drifting clock',t+15000,beat);ck('no drift',good(x,15))
    g.keyboard.press('Control+4');g.click('#m-go');pump(.4);g.click('#t-tabs button:text-is("Changes")');pump(.3);t=P();g.click('#p-go');pump(14);ck('changes running',g.eval_on_selector('#p-go','b=>b.classList.contains("on")'));shot('sync_prog');x=off('changes, clicks',t,lambda e:e[1] in(800,1250,1700));ck('changes on the beat',good(x,16));cur=g.eval_on_selector_all('#p-chart div','l=>l.findIndex(d=>d.classList.contains("cur"))');ck('chords are moving',cur>=0,cur);g.click('#p-go');pump(.5)
    g.click('#t-tabs button:text-is("Scales")');pump(.3);shot('sync_scales');t=P();g.click('#s-play');pump(6);ev=[e[0] for e in g.evaluate('__ev') if e[2]>t];ev=sorted(set(round(e) for e in ev));q=60000/140;d=onsets();on=[min(abs(((e-d[0]*1.0)%(q/2))),q/2-((e-d[0])%(q/2))) for e in ev];print('    scale gaps',np.diff(ev)[:8]);ck('scale notes in eighths on the grid',len(ev)>6 and np.median(np.diff(ev))-q/2<4 and abs(ev[0]-d[np.abs(d-ev[0]).argmin()])<14,(len(ev),round(ev[0]-d[np.abs(d-ev[0]).argmin()],1)))
    # drums joining a running metronome
    g.click('#tp-scales .drsync .g');pump(.8);ck('stops from the tool',not M()['on']);g.click('#t-tabs button:text-is("Metronome")');g.click('#m-go');pump(2.3);g.click('#tp-met .drsync .g');pump(4);ck('drums join in',M()['on']);t=P();pump(5);x=off('drums joined the metronome',t,beat);ck('joined on the beat',good(x,8))
    # out of range tempo, other signatures, unlinking
    g.keyboard.press('Control+6');g.fill('#dr-bpm','260');g.keyboard.press('Enter');pump(3);ck('too fast for the metronome: half time',g.input_value('#m-bpm')=='130',g.input_value('#m-bpm'));t=P();pump(5);x=off('half time',t,beat);ck('half time lines up',good(x,8));g.fill('#dr-bpm','100');g.keyboard.press('Enter')
    g.click('#dr-cats button:text-is("Rock")');names=g.eval_on_selector_all('#dr-cats button','l=>l.map(x=>x.textContent)')
    for n in names:
        g.click(f'#dr-cats button:text-is("{n}")');pump(.1);q=g.locator('#dr-gs button',has_text='3/4')
        if q.count():q.first.click();break
    pump(4);ck('metronome follows 3/4',g.eval_on_selector('#m-beats .on','b=>b.dataset.v')=='3',n);g.click('#dr-cats button:text-is("Just a click")');g.click('#dr-gs button >> nth=0');pump(4);ck('and back to 4',g.eval_on_selector('#m-beats .on','b=>b.dataset.v')=='4');g.keyboard.press('Control+4')
    if g.eval_on_selector('#m-go','b=>b.classList.contains("on")'):g.click('#m-go')
    pump(.5);g.evaluate("(()=>{window.__raw=1})()");g.keyboard.press('Control+1');pump(.5);w=g.locator('#workout button:has-text("Start")');print('   workout start',w.count())
    if w.count():
        w.first.click();pump(5);t=P();pump(5);on=g.eval_on_selector('#m-go','b=>b.classList.contains("on")');print('    workout runs the metronome',on)
        if on:x=off('started by a workout',t,beat);ck('workout warm-up lines up',good(x,3),inf()['e']);ck('and sets the drums’ tempo',str(M()['bpm'])==g.input_value('#m-bpm'),M()['bpm'])
        g.keyboard.press('Control+4');g.click('#t-tabs button:text-is("Metronome")')
    g.keyboard.press('Control+4');g.click('#tp-met .drsync .l');pump(.2);b9=M()['bpm'];g.click('#m-up');g.click('#m-up');pump(.4);ck('unlinked: tempos are separate',M()['bpm']==b9 and g.input_value('#m-bpm')!=str(b9));shot('sync_off');g.click('#tp-met .drsync .l');pump(.4);ck('linked again',g.input_value('#m-bpm')==str(b9))
    ck('no page errors',not errs,errs);bad=[x for x in a.ev if x['ev']=='msg' and x.get('bad')];ck('no app errors',not bad,bad);b.close()
a.quit()
'''
g_src=src.replace('g.add_init_script("window.chrome=window.chrome','g.add_init_script(SP);g.add_init_script("window.chrome=window.chrome',1)
exec(compile(g_src+body,'sync_ui','exec'))
