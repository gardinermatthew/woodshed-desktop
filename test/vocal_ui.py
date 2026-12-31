# The Vocal screen with a singer (a 220 Hz tone) in input 2 and silence in the guitar's input 1
import os,sys,wave;sys.path.insert(0,'test');import numpy as np
def wav(n,x):w=wave.open(n,'wb');w.setparams((1,2,48000,0,'NONE',''));w.writeframes((np.clip(x,-1,1)*32767).astype('<i2').tobytes());w.close()
t=np.arange(48000)/48000;wav('/tmp/v1.wav',t*0);wav('/tmp/v2.wav',.1*np.sin(2*np.pi*220*t));import e2e;e2e.env.update(FAKE_IN=r'Z:\tmp\v1.wav',FAKE_IN2=r'Z:\tmp\v2.wav')
src=open('test/drums_ui.py').read();src=src[:src.index("    g.goto('https://playwoodshed.app/')")]
body='''
    M=lambda:[x for x in a.ev if x['ev']=='meter'][-1];ST=lambda:[x for x in a.ev if x['ev']=='state'][-1];F=lambda:g.frame_locator('#vocal iframe')
    def tail(sec=.5):
        r=np.fromfile('/tmp/fake_out.raw','<i4');r=r[:len(r)//2*2].reshape(-1,2)[:,0]/2**31;r=r[-int(48000*sec):];return 20*np.log10(np.sqrt((r**2).mean())+1e-9)
    g.goto('https://playwoodshed.app/');pump(1);g.keyboard.press('Control+6');ck('ctrl+5 is still the rig',g.is_visible('#rig'));g.keyboard.press('Control+7');pump(1.5);ck('ctrl+7 opens Vocal',g.is_visible('#vocal') and not g.is_visible('#rig'));ck('panel drawn in its frame',F().locator('.k').count()==13,F().locator('.k').count());ck('mic is off to begin with',not ST()['voice']['on'])
    g.click('#rg-pw');pump(1);a.send(cmd='set',id='cabOn',v=0);a.send(cmd='amp',kind='none');pump(1);quiet=tail();ck('silent until switched on',quiet<-80,quiet);ck('picks the jack the guitar is not in',ST()['voice']['input']==1 and g.input_value('#vc-in')=='1',ST()['voice']['input'])
    g.click('#vc-go');pump(1.5);x=tail();ck('mic comes through at its own level (-23)',abs(x+23)<1,x);ck('level meter follows',abs(M()['voice']['vu']+5)<1.5,M()['voice']);ck('lamp on the tab',g.is_visible('#appnav .live'));shot('vocal')
    k=F().locator('.k[aria-label="Gain"] svg');q=k.bounding_box();cx,cy=q['x']+q['width']/2,q['y']+q['height']/2;g.mouse.move(cx,cy);g.mouse.down();g.mouse.move(cx,cy-40,steps=6);g.mouse.up();pump(1);a.send(cmd='voice.hello');pump(.4);G=ST()['voice']['p']['gain'];y=tail();ck('turning Gain turns it up',G>5 and abs(y-x-G)<.6,(G,y-x))
    F().locator('#presets').select_option('2');pump(1);p=ST()['voice']['p'];ck('starting point loads and shows',p['ratio']==6 and F().locator('.k[aria-label="Ratio"] i').text_content()=='6.0 : 1',p['ratio']);ck('compressor is working',M()['voice']['gr']>1,M()['voice']['gr'])
    g.fill('#vc-lv','-12') if False else g.evaluate("(()=>{const e=document.querySelector('#vc-lv');e.value=-20;e.dispatchEvent(new Event('input'))})()");z0=tail();pump(1);z=tail();ck('volume',z<z0-17,(z0,z));g.evaluate("(()=>{const e=document.querySelector('#vc-lv');e.value=0;e.dispatchEvent(new Event('input'))})()")
    F().locator('.k[aria-label="Ratio"]').focus();g.keyboard.press('F8');pump(.5);ck('shortcuts work from inside the panel',ST()['tuner']);pump(.6);ck('tuning the guitar leaves the voice on',tail()>-35,tail());g.keyboard.press('F8');pump(.3);(g.keyboard.press('Control+4'),g.click('#bt-tabs button:text-is("Drums")'));pump(.3);ck('ctrl+6 from the panel',g.is_visible('#drums') and not g.is_visible('#vocal'));ck('voice stays on while you look elsewhere',ST()['voice']['on'])
    a.send(cmd='rec',on=True);pump(1.5);a.send(cmd='rec',on=False);pump(1);m=[x for x in a.ev if x['ev']=='msg'][-1]['text'];ck('records',m.startswith('Saved to'),m)
    g.keyboard.press('Control+7');g.select_option('#vc-in','0');pump(1.5);ck('same jack as the guitar: says so',ST()['voice']['input']==0 and 'rig is quiet' in g.inner_text('#vc-nt'));ck('and that jack is silent here',tail()<-60,tail());g.select_option('#vc-in','1');pump(1.5);ck('back to input 2',tail()>-35,tail())
    a.send(cmd='rec',on=False);g.click('#vc-go');pump(1);ck('off again',tail()<-60,tail());ck('no drop-outs',M()['drops']<5,M()['drops'])
    g.set_viewport_size({'width':960,'height':600});pump(.4);ck('fits a small window',g.evaluate("document.documentElement.scrollWidth<=innerWidth+1"));shot('vocal_small');ck('nine shortcuts, in order',g.eval_on_selector_all('#appnav button','l=>l.map(b=>(b.querySelector("kbd")||{}).textContent)')==[f'Ctrl {i%10}' for i in range(1,10)],g.eval_on_selector_all('#appnav button','l=>l.map(b=>b.textContent.trim())'))
    ck('no page errors',not errs,errs);b.close()
a.quit();a=App();s=a.wait(lambda x:x['ev']=='state');ck('settings come back, mic off',s['voice']['p']['ratio']==6 and not s['voice']['on'],s['voice']['p']['ratio']);a.quit()
'''
exec(compile(src+body,'vocal_ui','exec'))
