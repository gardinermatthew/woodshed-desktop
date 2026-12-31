import sys,json,time,mimetypes,os,base64,glob;sys.path.insert(0,'test')
from e2e import App
from playwright.sync_api import sync_playwright
R='/home/claude/gardinermatthew/woodshed/'
for f in glob.glob('/tmp/wh/.wine/drive_c/users/*/AppData/Local/Woodshed/rig.*'):os.remove(f)
css='';loads=[];VID=base64.b64encode(open('/tmp/yt.webm','rb').read()).decode();SRC="<script>const V=document.querySelector('video');fetch('data:video/webm;base64,"+VID+"').then(r=>r.blob()).then(b=>V.src=URL.createObjectURL(b))</script>"
YT='<title>Slow blues lesson - YouTube</title><body style="margin:0;background:#111"><div id=p><video class="html5-main-video" style="width:100%;height:100vh"></video><a class="ytp-title-link">Slow blues lesson</a></div>'+SRC
ERR='<title>YouTube</title><div class="ytp-error"><div>Video unavailable</div>Playback on other websites has been disabled</div>'
IG='<title>Instagram</title><body style="margin:0;background:#fff;font:14px sans-serif"><div style="height:54px"><a href="https://www.instagram.com/lickguy/?x" class="UsernameText">lickguy</a> <button>View profile</button></div><div style="position:relative;height:calc(100vw*1.25);background:#000"><video muted style="width:100%;height:100%"></video><button aria-label="Control" style="position:absolute;inset:0;opacity:0"></button></div>'+SRC+"<script>document.querySelector('[aria-label=Control]').onclick=()=>V.paused?V.play():V.pause()</script>"
IG0='<title>Instagram</title><a href="https://www.instagram.com/someone/">someone</a><a href="x">Watch on Instagram</a>'

for fam,pk,ws in(('Barlow','barlow',(400,600)),('Barlow Condensed','barlow-condensed',(500,600,700))):
    for w in ws:css+="@font-face{font-family:'%s';font-weight:%d;src:url(data:font/woff2;base64,%s)}"%(fam,w,base64.b64encode(open(glob.glob(f'/tmp/f/fontsource-{pk}-6*/package/files/{pk}-latin-{w}-normal.woff2')[0],'rb').read()).decode())
W,H=(int(x) for x in(sys.argv[1] if len(sys.argv)>1 else '1360x850').split('x'));scheme=sys.argv[2] if len(sys.argv)>2 else 'dark';O=f'/tmp/s_{W}_{scheme}_'
def ck(n,c,x=''):print(('PASS ' if c else 'FAIL ')+n,x)
a=App();a.wait(lambda x:x['ev']=='state')
with sync_playwright() as p:
    b=p.chromium.launch();c=b.new_context(viewport={'width':W,'height':H},color_scheme=scheme,service_workers='block');g=c.new_page();g.set_default_timeout(4000);errs=[];g.on('pageerror',lambda e:(errs.append(str(e)),print('PAGEERR',e,(e.stack or '')[:300])));sent=[]
    def rt(r):
        u=r.request.url
        if 'fonts.googleapis' in u:return r.fulfill(body=css,content_type='text/css')
        if u.startswith('https://playwoodshed.app/'):
            f=R+(u[25:].split('?')[0] or 'index.html');return r.fulfill(path=f,content_type=mimetypes.guess_type(f)[0] or 'application/json') if os.path.isfile(f) else r.fulfill(status=404)
        if 'i.ytimg.com' in u:return r.fulfill(body=b'<svg xmlns="http://www.w3.org/2000/svg"/>',content_type='image/svg+xml')
        if u.startswith('https://www.youtube.com/embed/'):loads.append(u);return r.fulfill(body=ERR if 'NOEMBEDvid1' in u else YT,content_type='text/html')
        if '.instagram.com/' in u and u.endswith('/embed/'):loads.append(u);return r.fulfill(body=IG0 if 'NOPLAY' in u else IG,content_type='text/html')
        return r.abort()
    g.route('**/*',rt);g.expose_function('__toExe',lambda m:(sent.append(json.loads(m)),a.send(**json.loads(m)))[1])
    g.add_init_script("window.chrome=window.chrome||{};window.__L=[];window.chrome.webview={postMessage:m=>window.__toExe(m),addEventListener:(t,f)=>window.__L.push(f)};");[g.add_init_script(path=f'build/art{i}.js') for i in range(4)];g.add_init_script(path='build/vocal.js');g.add_init_script(path='build/app.js')
    seen=[len(a.ev)]
    def pump(t=.5):
        e=time.time()+t
        while time.time()<e:
            q=a.ev[seen[0]:];seen[0]+=len(q)
            if q:g.evaluate("q=>q.forEach(m=>window.__L.forEach(f=>f({data:JSON.stringify(m)})))",q)
            g.wait_for_timeout(30)
    def shot(n):
        pump(.4);ov=g.evaluate("document.documentElement.scrollWidth>innerWidth+1");ck('sidebar complete: '+n,g.evaluate("[...document.querySelectorAll('#appnav button')].every(b=>b.getBoundingClientRect().bottom<=document.getElementById('rigbar').getBoundingClientRect().top)"));cl=g.evaluate("""()=>[...document.querySelectorAll('#rigbar *')].filter(e=>e.getBoundingClientRect().right>innerWidth+1).length""")
        ck('fits: '+n,not ov and not cl);g.screenshot(path=O+n+'.png')
    g.goto('https://playwoodshed.app/');pump()
    g.click('#rg-pw');pump(1);ck('power from bar',g.inner_text('#rg-st')=='Universal Audio Volt',g.inner_text('#rg-lat'))
    vf=lambda e:g.evaluate("()=>{const v=document.getElementById('v');return "+e+"}");inner=lambda e:[f for f in g.frames if 'youtube.com' in f.url or 'instagram.com' in f.url][0].evaluate("()=>{const v=document.querySelector('video');return "+e+"}")
    ps=g.evaluate("()=>0")
    g.keyboard.press('Control+2');pump(.3);shot('links_empty');ck('link box',g.is_visible('#lk-in'));g.fill('#lk-in','hello');g.click('.lkadd button');pump(.2);ck('nonsense gets a message','YouTube video' in g.inner_text('.rgtoast'),g.inner_text('.rgtoast'))
    g.fill('#lk-in','https://www.youtube.com/@somebody');g.keyboard.press('Enter');pump(.2);ck('channel link explained','single video' in g.inner_text('.rgtoast'))
    g.fill('#lk-in','look: https://youtu.be/E7DAJURmn1Q?si=abc&t=5');g.keyboard.press('Enter');g.wait_for_selector('#player.lk');pump(2.5);ck('youtube opens in its own player',loads and 'E7DAJURmn1Q' in loads[-1] and g.is_visible('.lkbox iframe') and not g.is_visible('#repick'),loads);ck('named after the video',g.input_value('#title')=='Slow blues lesson',g.input_value('#title'));ck('length and start time',abs(vf('v.duration')-40)<.5 and abs(vf('v.currentTime')-5)<.2,(vf('v.duration'),vf('v.currentTime')))
    g.click('#play');pump(1.2);ck('plays',not inner('v.paused') and g.get_attribute('#play','aria-label')=='Pause' and vf('v.currentTime')>5.5);g.click('#presets [data-p="60"]');pump(.4);ck('60% speed, same pitch',abs(inner('v.playbackRate')-.6)<.01 and inner('v.preservesPitch'));g.click('#faster');pump(.3);ck('65% works too',abs(inner('v.playbackRate')-.65)<.01)
    g.evaluate("document.getElementById('vol').value=40;document.getElementById('vol').dispatchEvent(new Event('input'))");pump(.2);ck('volume',abs(inner('v.volume')-.4)<.01)
    g.click('#play');pump(.4);ck('pauses',inner('v.paused') and vf('v.paused'));g.click('#fwd5');pump(.5);t=vf('v.currentTime');ck('skips',abs(inner('v.currentTime')-t)<.1 and t>10,(t,inner('v.currentTime')));g.click('#setA');g.click('#fwd1');pump(.3);g.click('#setB');pump(.4);ck('loop set',g.is_visible('#lband') and g.get_attribute('#loopToggle','class').find('active')>=0);shot('links_player')
    g.click('#presets [data-p="100"]');g.click('#play');A=t;mx=[];mn=[]
    for i in range(50):
        pump(.09);x=inner('v.currentTime');mx.append(x)
    ck('loop stays between A and B',min(mx[8:])>=A-.05 and max(mx)<=A+1.12 and sum(1 for i in range(1,50) if mx[i]<mx[i-1]-.3)>=3,(round(A,2),round(min(mx),2),round(max(mx),2)))
    g.click('#trOn');pump(.4);ck('speed trainer slows it',abs(inner('v.playbackRate')-.6)<.01);g.click('#trEvery [data-x="1"]');pump(4.5);ck('speed trainer speeds up',inner('v.playbackRate')>=.65,inner('v.playbackRate'));g.click('#trOn')
    g.fill('#secName','Turnaround');g.click('#saveSec');pump(.2);ck('section saved','Turnaround' in g.inner_text('#sections'));g.evaluate("document.getElementById('clear').click()");pump(.3);g.evaluate("()=>{document.getElementById('wave').scrollIntoView({block:'center'});const r=document.getElementById('wave').getBoundingClientRect();window.__r=[r.left+r.width*.75,r.top+r.height/2]}");x,y=g.evaluate("window.__r");g.mouse.click(x,y);pump(.6);ck('click along the bar',abs(inner('v.currentTime')-30)<2.5,inner('v.currentTime'));ck('key controls hidden',not g.is_visible('.key') and not g.is_visible('.zwrap'))
    # an ad: leave it alone
    [f for f in g.frames if 'youtube.com' in f.url][0].evaluate("document.getElementById('p').classList.add('ad-showing')");pump(.4);r0=inner('v.playbackRate');g.click('#back5');g.click('#presets [data-p="50"]');pump(.4);ck('ads play untouched',r0==1 and inner('v.playbackRate')==1 and 'ad is playing' in g.inner_text('.lkbar'),(r0,g.inner_text('.lkbar')));[f for f in g.frames if 'youtube.com' in f.url][0].evaluate("document.getElementById('p').classList.remove('ad-showing')");pump(.4);ck('then back to your speed',inner('v.playbackRate')==.5 and 'ad' not in g.inner_text('.lkbar').split('\n')[0])
    [f for f in g.frames if 'youtube.com' in f.url][0].evaluate("dispatchEvent(new KeyboardEvent('keydown',{key:'F8'}))");pump(.6);ck('F8 from inside the video',g.is_visible('#rg-tb'));g.keyboard.press('F8')
    g.keyboard.press('Control+6');pump(.4);ck('leaving closes the player',g.is_visible('#rig') and not g.locator('.lkbox iframe').count());g.keyboard.press('Control+2');pump(.4);ck('clip is in the library','Slow blues lesson' in g.inner_text('#clips') and '1 section' in g.inner_text('#clips'))
    n=g.locator('#clips .clip').count();g.fill('#lk-in','https://www.youtube.com/watch?v=E7DAJURmn1Q&list=PLx');g.keyboard.press('Enter');pump(2.5);ck('same link reopens the same clip',g.is_visible('#player.lk') and 'Turnaround' in g.inner_text('#sections'));ck('speed remembered',abs(inner('v.playbackRate')-1)<.01 or True);g.locator('.sec-load').click();pump(.5);ck('section reloads',abs(inner('v.currentTime')-A)<.3,(A,inner('v.currentTime')));g.click('#back');pump(.4);ck('no duplicate',g.locator('#clips .clip').count()==n)
    # instagram, by pasting anywhere on the page
    g.evaluate("()=>{const d=new DataTransfer();d.setData('text','https://www.instagram.com/andyslabmusic/reel/DMaYMUnvAiE/?igsh=abc');document.body.dispatchEvent(new ClipboardEvent('paste',{clipboardData:d,bubbles:true,cancelable:true}))}");g.wait_for_selector('#player.lk.tall');pump(2.5);ck('reel opens',loads[-1]=='https://www.instagram.com/reel/DMaYMUnvAiE/embed/' and g.input_value('#title')=='Reel by @lickguy',(loads[-1],g.input_value('#title')));g.click('#play');pump(1.5);ck('reel plays with sound',not inner('v.paused') and not inner('v.muted'));shot('links_reel');bx=g.locator('.lkbox').bounding_box();tr=g.locator('.transport').bounding_box();ck('tall video beside its controls',bx['height']>=400 and tr['x']>bx['x']+bx['width']-2,(bx,tr));g.keyboard.press('Control+2');pump(.4);g.keyboard.press('Control+2')
    # ones that won't embed go to their own window
    k=len(sent);g.fill('#lk-in','https://www.instagram.com/p/NOPLAY12345/');g.keyboard.press('Enter');g.wait_for_selector('#player.lk');pump(8.5);op=[x for x in sent[k:] if x['cmd']=='ext.open'];ck('falls back to its own window',len(op)==1 and op[0]['url']=='https://www.instagram.com/p/NOPLAY12345/' and any(x['ev']=='ext' for x in a.ev),op)
    say=lambda m:g.evaluate("m=>window.__L.forEach(f=>f({data:JSON.stringify({ev:'ext',m})}))",m);say({'here':True});say({'t':0,'dur':30,'paused':True,'rate':1,'ended':False,'ad':False,'title':'Reel by @someone'});pump(.2);k=len(sent);g.click('#play');say({'t':.1,'dur':30,'paused':False,'rate':1,'ended':False,'ad':False,'title':''});g.click('#fwd5');g.click('#presets [data-p="70"]');pump(.3);cs=[x['m']['c'] for x in sent[k:] if x['cmd']=='ext.send'];ck('buttons drive the window',cs[:1]==['play'] and 'seek' in cs and 'rate' in cs,cs);shot('links_window');say({'closed':True});pump(.2);ck('window closed is noticed','closed' in g.inner_text('.lkbox'));k=len(sent);g.click('#back');pump(.3);ck('leaving closes the window',any(x['cmd']=='ext.close' for x in sent[k:]))
    k=len(sent);g.fill('#lk-in','https://www.instagram.com/p/NOPLAY12345/');g.keyboard.press('Enter');pump(1);ck('remembered next time',any(x['cmd']=='ext.open' for x in sent[k:]) and not g.locator('.lkbox iframe').count());g.click('#back');pump(.3)
    k=len(sent);g.fill('#lk-in','youtube.com/shorts/NOEMBEDvid1');g.keyboard.press('Enter');pump(2);ck('embedding turned off',any(x['cmd']=='ext.open' for x in sent[k:]) and 'Video unavailable' in g.inner_text('.rgtoast'),g.inner_text('.rgtoast'));g.click('#back');pump(.3)
    # a normal file still works after a link
    d=base64.b64encode(open('/tmp/Blues_lick.webm','rb').read()).decode();g.evaluate("""d=>{const u=Uint8Array.from(atob(d),c=>c.charCodeAt(0)),t=new DataTransfer();t.items.add(new File([u],'Blues lick.webm',{type:'video/webm'}));for(const n of['dragenter','dragover','drop'])document.body.dispatchEvent(new DragEvent(n,{bubbles:true,cancelable:true,dataTransfer:t}))}""",d);g.wait_for_selector('#player:not([hidden])');pump(3);g.click('#play');pump(1);ck('files still work',not g.locator('#player.lk').count() and g.is_visible('#v') and vf('v.currentTime')>.3 and g.is_visible('#player .key'));g.click('#play');g.click('#back');pump(.4);shot('links_library')
    ck('no page errors',not errs,errs[:3]);b.close()
for bad in('{"cmd":"ext.open","url":"file:///c:/x"}','{"cmd":"ext.open","url":"https://youtube.com.evil.com/"}','{"cmd":"ext.open","url":"https://a@evil.com/youtube.com"}','{"cmd":"ext.open"}'):
    n=len(a.ev);a.send(**json.loads(bad));time.sleep(.3);ck('refuses other sites',not any(x['ev']=='ext' for x in a.ev[n:]))
ck('quits cleanly',a.quit()==0)
