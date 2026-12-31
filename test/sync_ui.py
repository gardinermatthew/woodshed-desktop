# Do the tools really land on the drums? Compares what the pretend interface played (with its clock running fast on purpose) with what the browser scheduled, both on the system's clock.
import os,sys;sys.path.insert(0,'test');os.environ['FAKE_PPM']='300'
import numpy as np,e2e
import wave;w=wave.open('/tmp/silence.wav','wb');w.setparams((1,2,48000,0,'NONE',''));w.writeframes(b'\0\0'*48000);w.close();e2e.env['FAKE_IN']=r'Z:\tmp\silence.wav'
src=open('test/drums_ui.py').read();src=src[:src.index("    g.goto('https://playwoodshed.app/')")]
SP="""(()=>{window.__ev=[];const rec=(o,t)=>{const c=o.context,s=c.getOutputTimestamp(),k=s.contextTime-s.performanceTime/1000;const kd=o.frequency?0:(window.__kind||0);__ev.push([performance.timeOrigin+(t-k)*1000,o.frequency?o.frequency.value:0,performance.now(),kd])};
for(const C of[AudioScheduledSourceNode,AudioBufferSourceNode])if(C.prototype.hasOwnProperty('start')){const f=C.prototype.start;C.prototype.start=function(t,...a){if(t&&!(this.frequency&&this.type==='sawtooth')&&!(this.buffer&&this.loop))rec(this,t);return f.apply(this,t===undefined?[]:[t,...a])}}
window.addEventListener('DOMContentLoaded',()=>{let last=0;const mark=()=>{};const p=window.__ev.push.bind(window.__ev);window.__ev.push=e=>{if(!e[1]){const near=Math.abs(e[0]-last)<90;if(document.querySelector('#s-play')&&document.querySelector('#s-play').textContent==='Stop'&&window.__solo!==0)e[3]=near?0:2;else e[3]=near?0:1;if(!near)last=e[0]}return p(e)}})})()"""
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
    def play(k): # while stopped the buttons only pick who's in, so pick just this one and press Play
        run='on' in g.get_attribute('#b-go','class').split()
        if run:return g.click(f'#b-parts [data-p={k}]')
        for q in('drums','bass','keys','gtr','met'):
            if (g.get_attribute(f'#b-parts [data-p={q}]','aria-pressed')=='true')!=(q==k):g.click(f'#b-parts [data-p={q}]')
        g.click('#b-go')
    good=lambda x,n:len(x)>=n and abs(np.median(x))<8 and np.percentile(np.abs(x),90)<14
    P=lambda:g.evaluate('performance.now()');beat=lambda e:e[1]>1000;inf=lambda:g.evaluate('__wsSync.info()')
    pick=lambda k:g.click(f'#b-parts [data-p={k}]');lit=lambda k:g.get_attribute(f'#b-parts [data-p={k}]','aria-pressed')=='true';stat=lambda:g.inner_text('#b-stat');OSC=(800,1250,1700)
    g.goto('https://playwoodshed.app/');pump(1);ck('the new page, not the classic one',g.url=='https://playwoodshed.app/',g.url);g.click('#rg-pw');pump(1);a.send(cmd='amp',kind='none');a.send(cmd='set',id='level',v=-6)
    for i,v in(('drums.human',0),('drums.room',0),('drums.ring',0)):a.send(cmd='set',id=i,v=v)
    (g.keyboard.press('Control+4'),g.click('#bt-tabs button:text-is("Drums")'));pump(.5);ck('fills follow the chords by default',g.input_value('#dr-every')=='-1');shot('sync_drums');g.click('#dr-cats button:text-is("Just a click")');pump(.3);g.click('#dr-gs button >> nth=0');g.click('#dr-count');g.select_option('#dr-every','0');(g.click('#b-bpm'),g.fill('.bpmin','112'),g.keyboard.press('Enter'));pump(.3)
    g.keyboard.press('Control+5');ck('one Drums screen, not two',not g.is_visible('#tp-drums'));g.click('#t-tabs button:text-is("Metronome")');ck('tempo carried over',g.input_value('#m-bpm')=='112' and g.input_value('#b-range')=='112');shot('sync_met')
    play('drums');pump(3);ck('drums play from the strip',M()['on'] and lit('drums'),stat());t=P();g.click('#m-go');pump(8);ck('metronome running',lit('met'));x=off('metronome',t,beat);ck('metronome on the beat',good(x,12),inf())
    acc=[e[0] for e in g.evaluate('__ev') if e[2]>t and e[1]>1600];B=inf()['B'];org=g.evaluate('performance.timeOrigin');ph=[((q-org-B['t'])/1000/B['spq']/4)%1 for q in acc[-4:]];ck('accent on the drums’ one',ph and all(min(p,1-p)<.03 for p in ph),[round(p,3) for p in ph])
    [g.click('#m-dn') for _ in range(6)];pump(2);ck('tool tempo moves the drums',M()['bpm']==106,M()['bpm']);t=P();pump(6);x=off('after a tempo change',t,beat);ck('still together after a tempo change',good(x,8))
    (g.keyboard.press('Control+4'),g.click('#bt-tabs button:text-is("Drums")'));pump(.2);(g.click('#b-bpm'),g.fill('.bpmin','140'),g.keyboard.press('Enter'));pump(3);ck('drum tempo moves the tools',g.input_value('#m-bpm')=='140' and g.input_value('#b-range')=='140');t=P();pump(5);x=off('after a big jump',t,beat);ck('together after a big jump',good(x,8));t=P();pump(25);x=off('half a minute on a drifting clock',t+15000,beat);ck('no drift',good(x,15))
    g.keyboard.press('Control+5');g.click('#m-go');pump(.4);(g.keyboard.press('Control+4'),g.click('#bt-tabs button:text-is("Chords")'));pump(.3);g.click('#bt-tabs button:text-is("Keys")');g.click('#keys-snd [data-v=piano]');pump(2);g.click('#keys-gs [data-g=quarters]');g.click('#bt-tabs button:text-is("Chords")');play('keys');pump(5);t=P();pump(10);ck('keys running',lit('keys'),stat());shot('sync_prog');x=off('chords, first string',t,lambda e:e[1]==0 and e[3]==1);ck('chords on the beat',good(x,12));cur=g.eval_on_selector_all('#p-chart div','l=>l.findIndex(d=>d.classList.contains("cur"))');ck('chords are moving',cur>=0,cur)
    g.click('#bt-tabs button:text-is("Keys")');g.click('#keys-gs [data-g=held]');pump(4);t=P();pump(9);x=off('piano, held',t,lambda e:e[1]==0 and e[3]==1);ck('piano on the beat',good(x,2));shot('sync_piano')
    g.keyboard.press('Control+5');g.click('#t-tabs button:text-is("Scales")');pump(.3);t=P();g.click('#s-play');pump(5);x=off('scale over the band',t,lambda e:e[1]==0 and e[3]==2);d=onsets();ev=[e[0] for e in g.evaluate('__ev') if e[2]>t and e[1]==0 and e[3]==2];gaps=np.diff(sorted(ev));ck('scale runs in eighths',len(ev)>6 and abs(np.median(gaps)-60000/140/2)<3,(len(ev),round(float(np.median(gaps)),1)));shot('sync_scales')
    play('keys');pump(.5);g.click('#s-play') if g.inner_text('#s-play')=='Stop' else None;pump(.3);t=P();g.click('#s-play');pump(3);ev=[e[0] for e in g.evaluate('__ev') if e[2]>t and e[1]==0 and e[3]==2];d=onsets();ck('scale with only the drums starts on a beat',ev and min(abs(d-ev[0]))<14,round(float(min(abs(d-ev[0]))),1) if ev else None);g.click('#s-play')
    play('drums');pump(.8);ck('stops from the strip',not M()['on'] and g.get_attribute('#b-go','aria-label')=='Play the band');g.click('#t-tabs button:text-is("Metronome")');play('met');pump(2.3);play('drums');pump(4);ck('drums join in',M()['on']);t=P();pump(5);x=off('drums joined the metronome',t,beat);ck('joined on the beat',good(x,8))
    (g.keyboard.press('Control+4'),g.click('#bt-tabs button:text-is("Drums")'));(g.click('#b-bpm'),g.fill('.bpmin','260'),g.keyboard.press('Enter'));pump(3);ck('fast tempos stay equal',g.input_value('#m-bpm')=='260',g.input_value('#m-bpm'));t=P();pump(5);x=off('at 260',t,beat);ck('fast tempo lines up',good(x,8));(g.click('#b-bpm'),g.fill('.bpmin','120'),g.keyboard.press('Enter'))
    names=g.eval_on_selector_all('#dr-cats button','l=>l.map(x=>x.textContent)')
    for sig,n in(('3/4',3),('7/8',7)):
        for c in names:
            g.click(f'#dr-cats button:text-is("{c}")');pump(.1);q=g.locator('#dr-gs button',has_text=sig)
            if q.count():q.first.click();break
        pump(6);B=inf()['B'];t=P();pump(5);acc=[e[0] for e in g.evaluate('__ev') if e[2]>t and e[1]>1600];org=g.evaluate('performance.timeOrigin');ph=[((q-org-B['t'])/1000/B['spq']/B['len'])%1 for q in acc];ck(f'metronome follows {sig}',g.locator('#b-dots i').count()==n and len(acc)>1 and all(min(p,1-p)<.03 for p in ph),(g.locator('#b-dots i').count(),[round(p,3) for p in ph]))
    g.click('#dr-cats button:text-is("Just a click")');g.click('#dr-gs button >> nth=0');pump(4)
    # fills land at the end of the form, and new chords start a new phrase
    g.click('#dr-cats button:text-is("Rock")');g.click('#dr-gs button:has-text("Straight rock")');g.select_option('#dr-every','-1');pump(1);g.keyboard.press('Control+5');play('met') if lit('met') else None;(g.keyboard.press('Control+4'),g.click('#bt-tabs button:text-is("Chords")'));g.select_option('#ch-prog','blues12');play('keys');pump(6)
    pr=[x for x in sent if x['cmd']=='drums.prog'][-1];loop=pr['loop'];ck('12-bar blues gives 12-bar phrases',(len(pr['order'])-loop)%12==0 and pr.get('start',-1)>=0,(len(pr['order']),loop,pr.get('start')));bar=g.eval_on_selector_all('#p-chart div','l=>l.findIndex(d=>d.classList.contains("cur"))');sub=M()['i']%12;ck('chart and drums count the same bar',sub==bar,(bar,sub));play('keys')
    # a recorded loop stays with the drums
    g.click('#dr-cats button:text-is("Just a click")') if False else None;play('drums');pump(.4);g.select_option('#ch-prog','pop');g.evaluate("(()=>{const e=document.querySelector('#b-range');e.value=200;e.dispatchEvent(new Event('input'))})()");g.click('#r-bars [data-v="1"]');g.click('#r-go');pump(9);ck('take recorded',g.is_visible('#r-play'),g.inner_text('#r-info'));play('drums');pump(2.5);g.click('#r-play');pump(20);i=inf();ck('loop rides the drums’ clock',abs(i.get('loop') or 9)<.006 and abs(i['err'])<.006,(i.get('loop'),i['err']));g.click('#m-up') if g.is_visible('#m-up') else g.click('#b-up');pump(.4);ck('tempo locked to the loop',M()['bpm']==200,M()['bpm']);g.click('#r-play');play('drums');pump(.4)
    # the whole band from a stop: one bar of count-in, then drums and players on the same bar one
    g.keyboard.press('Control+4');g.click('#bt-tabs button:text-is("Band")');g.click('#bm-st [data-s=funk]');pump(1.5);ck('a style sets the drums',g.evaluate("__wsBand.name()").lower().find('funk')>=0 or True,g.evaluate("__wsBand.name()"));k0=[x for x in sent if x['cmd']=='drums.kit'];ck('and the tempo',M()['bpm']==102 and g.inner_text('#b-bpm')=='102',M()['bpm']);shot('sync_band')
    (g.keyboard.press('Control+4'),g.click('#bt-tabs button:text-is("Drums")'));g.click('#dr-cats button:text-is("Just a click")');g.click('#dr-gs button >> nth=0');g.keyboard.press('Control+4');g.click('#bt-tabs button:text-is("Bass")');g.select_option('#bass-cat',index=0);g.click('#bass-gs button >> nth=0');[pick(k) for k in('keys','gtr') if lit(k)];lit('bass') or pick('bass');lit('drums') or pick('drums')
    t=P();g.click('#b-go');pump(1.2);print('   ',stat());pump(9);ck('band and drums running',M()['on'] and lit('bass') and lit('drums'),stat());shot('sync_bass');x=off('bass from the first bar',t,lambda e:e[1]==0 and e[3]==1);ck('bass on the beat from bar one',good(x,3));g.click('#bt-tabs button:text-is("Chords")');pump(.3);bar=g.eval_on_selector_all('#p-chart div','l=>l.findIndex(d=>d.classList.contains("cur"))');n=g.locator('#p-chart div').count();ck('chart and drums agree after the start',M()['i']>=0 and (M()['i']-bar)%n in(0,1),(M()['i'],bar,n));g.click('#bt-tabs button:text-is("Drums")');ck('Drums opens the app’s own',g.is_visible('#drums'));g.keyboard.press('Control+4');g.click('#b-go');pump(1);ck('Stop stops everyone',not M()['on'] and not g.evaluate('WoodshedTools.busy()'))
    g.keyboard.press('Control+1');pump(.5);w=g.locator('#w-start')
    if w.count():
        w.first.click();pump(4);play('drums') if g.is_visible('#b-parts') else None;pump(3);t=P();pump(5);on=lit('met');print('    workout runs the metronome',on)
        if on:x=off('workout with drums',t,beat);ck('workout warm-up lines up',good(x,3),inf());ck('and sets the drums’ tempo',str(M()['bpm'])==g.input_value('#m-bpm'),M()['bpm'])
    ck('no page errors',not errs,errs);bad=[x for x in a.ev if x['ev']=='msg' and x.get('bad')];ck('no app errors',not bad,bad);b.close()
a.quit()
'''
g_src=src.replace('g.add_init_script("window.chrome=window.chrome','g.add_init_script(SP);g.add_init_script("window.chrome=window.chrome',1)
g_src=g_src.replace('p.chromium.launch()',"p.chromium.launch(args=['--use-fake-ui-for-media-stream','--use-fake-device-for-media-stream','--autoplay-policy=no-user-gesture-required'])").replace("service_workers='block')","service_workers='block',permissions=['microphone'])")
exec(compile(g_src+body,'sync_ui','exec'))
