import sys,json,time,mimetypes,os,base64,glob;sys.path.insert(0,'test')
from e2e import App
from playwright.sync_api import sync_playwright
R='/home/claude/gardinermatthew/woodshed/'
for f in glob.glob('/tmp/wh/.wine/drive_c/users/*/AppData/Local/Woodshed/rig.*'):os.remove(f)
css=''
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
    for i,(n,s) in enumerate([('workout','#workout'),('clips','#library'),('ear','#ear'),('band','#bandv'),('tools','#tools'),('rig','#rig'),('drums','#drums'),('vocal','#vocal'),('notes','#notepad'),('settings','#settings')]):
        g.keyboard.press(f'Control+{(i+1)%10}');pump(.2);vis=[x for x in('#workout','#library','#ear','#bandv','#tools','#rig','#drums','#vocal','#notepad','#settings') if g.is_visible(x)];ck(f'Ctrl+{i+1}',vis==[s],vis);shot(n)
    g.keyboard.press('Control+5')
    g.keyboard.press('Control+4')
    for t in g.locator('#bt-tabs button').all():
        n=t.inner_text()
        if n!='Drums':t.click();shot('band_'+n.lower())
    g.click('#bt-tabs button:text-is("Drums")');ck('Band > Drums opens the Drums screen',g.is_visible('#drums') and not g.is_visible('#bandv'));g.keyboard.press('Control+5')
    for t in g.locator('#t-tabs button').all():
        n=t.inner_text();t.click();shot('tool_'+n.replace(' ','').lower())
    # amp from the bar while elsewhere
    g.select_option('#rg-as','lead|');pump();ck('amp from bar',[x for x in a.ev if x['ev']=='state'][-1]['amp']['kind']=='lead')
    vis=g.is_visible('#rg-lv')
    if vis:g.locator('#rg-lv').fill('-12')
    pump(1);g.keyboard.press('F8');pump(.8);ck('tuner F8',g.is_visible('#rg-tb'));g.screenshot(path=O+'tuner.png');g.keyboard.press('F8');pump()
    ck('level slider',not vis or [x for x in a.ev if x['ev']=='state'][-1]['params']['level']==-12)
    g.keyboard.press('F9');pump(1);ck('record F9',g.inner_text('#rg-rl')=='Stop');g.keyboard.press('F9');pump(1);ck('saved toast',g.inner_text('.rgtoast').startswith('Saved to'))
    g.keyboard.press('F11');ck('F11 sent',any(x['cmd']=='fullscreen' for x in sent));ck('title bar colour sent',[x for x in sent if x['cmd']=='theme'][-1:])
    # presets
    g.keyboard.press('Control+6');g.click('#rg-pn');g.fill('#rg-pi','Slow blues');g.click('#rg-pk');pump();ck('preset',g.input_value('#rg-ps')=='Slow blues')
    k=g.locator('#rig .kn[aria-label="Drive"]');k.scroll_into_view_if_needed();bx=k.bounding_box();g.mouse.move(bx['x']+bx['width']/2,bx['y']+20);g.mouse.down();g.mouse.move(bx['x']+bx['width']/2,bx['y']-30,steps=5);g.mouse.up();pump();ck('knob drag',float(k.get_attribute('aria-valuenow'))>6,k.get_attribute('aria-valuenow'))
    # pedalboard
    B=lambda:g.evaluate("[...document.querySelectorAll('#rg-chain .pds')].map(r=>[...r.querySelectorAll('.pd')].map(x=>x.dataset.id)).reduce((a,b)=>[...a,'row',...b])")
    def E():a.send(cmd='hello');pump(.4);return [x for x in a.ev if x['ev']=='state'][-1]
    g.keyboard.press('Control+6');g.evaluate('scrollTo(0,0)');g.click('[data-id=lone] .fs');pump(.3);ck('footswitch',E()['params']['lone.on']==1 and g.locator('[data-id=lone] .led.on').count()==1)
    g.screenshot(path=O+'board.png')
    def drag(src,dst,right=False):
        low=H-76;g.evaluate('scrollTo(0,0)');pump(.1);q=g.locator(src).bounding_box()
        if q['y']+40>low:g.evaluate('y=>scrollBy(0,y)',q['y']-150);q=g.locator(src).bounding_box()
        g.mouse.move(q['x']+q['width']/2,q['y']+8);g.mouse.down();g.mouse.move(q['x']+q['width']/2+8,q['y']+12,steps=3)
        for i in range(120):
            z=g.locator(dst).bounding_box();y=z['y']+min(z['height']/2,80)
            if 70<y<low-70:break
            g.mouse.move(500+i%2,low-20 if y>=low-70 else 20);g.wait_for_timeout(15)
        g.mouse.move(z['x']+(z['width']-6 if right else 6),low/2,steps=4);g.wait_for_timeout(120);z=g.locator(dst).bounding_box();top=max(z['y'],64);y=(top+min(z['y']+z['height'],low-64))/2 # let the page settle, then aim
        g.mouse.move(z['x']+(z['width']-6 if right else 6),y,steps=8);g.mouse.up();pump(.4)
    pd=lambda i:f'#rg-chain [data-id={i}]'
    drag(pd('velcro'),pd('daydream'));ck('drag to the lower row',B()==E()['board']==['banshee','lone','double','row','velcro','daydream','lantern'],B())
    drag(pd('velcro'),pd('lone'));ck('drag back up between two pedals',B()==E()['board']==['banshee','velcro','lone','double','row','daydream','lantern'],B())
    drag(pd('banshee'),pd('double'),True);ck('drag along a row',B()==E()['board']==['velcro','lone','double','banshee','row','daydream','lantern'],B())
    drag(pd('lantern'),pd('velcro'));drag(pd('daydream'),pd('velcro'));ck('empty lower row says so',B()[-1]=='row' and 'Drop a pedal' in g.locator('.pds').nth(1).inner_text());drag(pd('daydream'),'.pds >> nth=1');ck('drop on an empty row',B()[-1]=='daydream' and B()==E()['board'],B());drag(pd('lantern'),pd('daydream'),True);ck('reverb pedal last',B()[-2:]==['daydream','lantern'],B())
    g.locator('[data-id=banshee] .fs').hover();g.click('[data-id=banshee] [data-a=r]');pump(.3);ck('arrow crosses rows',B()[-4:]==['row','banshee','daydream','lantern'],B());g.click('[data-id=banshee] [data-a=l]');pump(.3)
    k=g.locator('#rig .kn[aria-label="Lone Star Drive"]');k.scroll_into_view_if_needed();o=B();v=k.get_attribute('aria-valuenow');bx=k.bounding_box();g.mouse.move(bx['x']+bx['width']/2,bx['y']+20);g.mouse.down();g.mouse.move(bx['x']+bx['width']/2,bx['y']-25,steps=6);g.mouse.up();pump(.4);ck('knob turns without dragging the pedal',k.get_attribute('aria-valuenow')!=v and B()==o and abs(E()['params']['lone.drive']-float(k.get_attribute('aria-valuenow')))<.02,k.get_attribute('aria-valuenow'))
    g.select_option('[data-id=lantern] [data-m=type]','2');pump(.3);vo=lambda:g.locator('[data-id=lantern] [data-m=voice] option').all_inner_texts();ck('reverb types and voices',E()['params']['lantern.type']==2 and vo()==['Room','Small','Large'],vo());g.select_option('[data-id=lantern] [data-m=type]','0');pump(.2);ck('spring voices',vo()==['Bright','Smooth','Deep']);ck('pictures loaded',g.evaluate("""async()=>{const s=getComputedStyle(document.documentElement);let n=0;for(const k of['squeeze','quack','basement','velcro','banshee','lone','double','whirl','daydream','lantern','nightmare','looper','amp_clean','amp_crunch','amp_lead','amp_file','cab_cab112','cab_cab212','cab_cab412','cab_rotary','cab_file','foot','led','k_black','k_cream','k_alu','k_red','k_amp','horn','drum','patch','carpet']){const m=s.getPropertyValue('--a-'+k).match(/url\\(\"?(.*?)\"?\\)/);if(!m)continue;const i=new Image;i.src=m[1];await i.decode();n+=i.width>10}return n}""")==32);ck('input knobs in the bar',g.locator('#rigbar .kn[aria-label="Trim"]').is_visible() and g.locator('#rigbar .kn[aria-label="Gate"]').is_visible());ck('no reverb panel',g.locator('#rig .grid h3:text-is("Reverb")').count()==0)
    g.select_option('[data-id=daydream] [data-m=loop]','1');pump(.3);ck('mode menu',E()['params']['daydream.loop']==1)
    g.click('#rg-add');shot('shelf');drag('#rg-shelf [data-id=whirl]',pd('daydream'));ck('drag off the shelf',B()[-3:]==['whirl','daydream','lantern'],B());g.click('#rg-shelf button:has-text("Night Terror")');pump(.8);ck('add from shelf',B()[-1]=='nightmare');g.locator('[data-id=nightmare] .fs').nth(1).click();pump(.3);ck('second footswitch',E()['params']['nightmare.on2']==1);g.wait_for_timeout(500);shot('board_end')
    g.keyboard.press('Control+5');n0=E()['params'][B()[0]+'.on'];g.keyboard.press('Alt+Digit1');pump(.4);ck('Alt+1 from another screen',E()['params'][B()[0]+'.on']!=n0,g.inner_text('.rgtoast'))
    g.keyboard.press('Control+6');g.click('#rg-boff');pump(.4);ck('all off',not any(v for k2,v in E()['params'].items() if k2.endswith(('.on','.on2'))))
    g.locator('[data-id=nightmare] .fs').first.hover();g.click('[data-id=nightmare] [data-a=x]');pump(.4);ck('take off board','nightmare' not in E()['board'])
    for i in range(9):
        if g.locator('#rg-shelf button').count():g.locator('#rg-shelf button').first.click();pump(.2)
    ck('highlight cleared',g.locator('#rg-chain .over,#rg-chain .into,#rg-chain .drag').count()==0);tn=[x for x in B() if x!='row'][9];n0=E()['params'][tn+'.on'];g.keyboard.press('Alt+Digit0');pump(.3);ck('Alt+0 is pedal ten',E()['params'][tn+'.on']!=n0,tn);g.click('#rg-boff');pump(.3)
    ck('all twelve fit',len(B())==13 and g.evaluate("[...document.querySelectorAll('.pds')].every(r=>r.scrollWidth<=r.clientWidth+1)"));shot('full')
    # rotary cab
    g.keyboard.press('Control+6');ck('rotary controls hidden for other cabs',g.is_hidden('#rg-rot'));g.click('#rg-cabs button:text-is("Rotary speaker")');pump(.4);g.locator('#rg-rot').scroll_into_view_if_needed();ck('rotary controls',g.is_visible('#rg-rot') and g.inner_text('.seg3 .on')=='Slow');g.click('[data-r=fast]');pump(.2);ck('fast',E()['params']['rotary.fast']==1);shot('rotary')
    g.keyboard.press('Control+2');g.keyboard.press('F4');pump(.3);ck('F4 from Clips',E()['params']['rotary.fast']==0,g.inner_text('.rgtoast'));g.keyboard.press('Control+6');g.click('#rg-cabs button:text-is("4x12 closed back")');pump(.3)
    def part(sel,n):g.locator(sel).scroll_into_view_if_needed();pump(1.2);g.evaluate("s=>{const b=document.getElementById('rigbar');b.style.visibility='hidden';document.querySelector('.rgtoast').style.visibility='hidden'}",sel);g.locator(sel).screenshot(path=O+n+'.png');g.evaluate("()=>{document.getElementById('rigbar').style.visibility='';document.querySelector('.rgtoast').style.visibility=''}")
    for k,cb in(('Clean','1x12 open back'),('Edge','2x12'),('Crunch','2x12'),('Lead','4x12 closed back')):
        g.click(f'#rg-amps button:text-is("{k}")');g.click(f'#rg-cabs button:text-is("{cb}")');pump(.3);part('.rgstage','stage_'+k)
    ck('amp picture follows the amp','amp_lead' in g.evaluate("document.getElementById('rg-amp').style.getPropertyValue('--pic')"));
    lit=lambda q:g.evaluate("q=>{const c=document.getElementById(q).classList;return [c.contains('live'),c.contains('off')]}",q)
    pw=E()['on']
    for i in range(5):g.click('.tog');pump(.25);want=bool(i%2);L=lit('rg-amp');ck(f'amp light follows click {i+1} at once',L==[want and pw,not want] and g.get_attribute('.tog','aria-pressed')==str(want).lower(),L);ck(f'and so does the sound setting',E()['params']['ampOn']==want)
    g.click('.tog');pump(.2)
    for i in range(4):g.click('[data-sw=cabOn]');pump(.25);ck(f'cab picture follows click {i+1} at once',lit('rg-cab')[1]==(i%2==0) and E()['params']['cabOn']==i%2)
   
    f=g.locator('.lp [data-l=main]');f.scroll_into_view_if_needed();f.click();pump(1);f.click();pump(.5);part('.lpw','loopbox');g.click('.lp [data-l=clear]');pump(.4)
    # looper (Campfire)
    M=lambda:[x for x in a.ev if x['ev']=='meter'][-1]['loop'];g.keyboard.press('Control+6');pump(.2)
    f=g.locator('.lp [data-l=main]');f.scroll_into_view_if_needed();f.click();pump(1.5);ck('loop footswitch records once',M()['st']==1,g.inner_text('#rg-ls1'));f.click();pump(.6);ck('loop plays',M()['st']==2,g.inner_text('#rg-ls2'));g.keyboard.press('Control+2');g.keyboard.press('F6');pump(.5);ck('F6 adds a layer from Clips',M()['st']==3 and g.inner_text('#rg-lb').strip()=='Done');g.click('#rg-lb');pump(.4);ck('bar button',M()['st']==2)
    g.keyboard.press('Control+6');g.evaluate('scrollTo(0,0)');shot('looper');g.click('#rg-lu');pump(.4);ck('undo becomes redo',g.inner_text('#rg-lu')=='Redo');g.click('[data-lo=half]');pump(.4);ck('no layers at half speed',g.locator('.lp [data-l=main]').is_disabled());g.click('[data-lo=half]');g.keyboard.press('F7');pump(1.6);ck('F7 stops',M()['st']==4);g.click('.lp [data-l=clear]');pump(.4);ck('clear',M()['st']==0)
    # notes: switch between two without a back button
    g.keyboard.press('Control+9');g.click('#np-new');g.fill('#np-text','Bends\nWork on the G string');g.wait_for_timeout(600);g.click('#np-new');g.fill('#np-text','Songs to learn');g.wait_for_timeout(600);g.locator('.np-item',has_text='Bends').click();ck('notes side by side',g.input_value('#np-text').startswith('Bends') and g.is_visible('#np-items'));shot('note_open')
    # drop a clip
    d=base64.b64encode(open('/tmp/Blues_lick.webm','rb').read()).decode()
    g.evaluate("""d=>{const u=Uint8Array.from(atob(d),c=>c.charCodeAt(0)),t=new DataTransfer();t.items.add(new File([u],'Blues lick.webm',{type:'video/webm'}));for(const n of['dragenter','dragover','drop'])document.body.dispatchEvent(new DragEvent(n,{bubbles:true,cancelable:true,dataTransfer:t}))}""",d)
    g.wait_for_selector('#player:not([hidden])',timeout=8000);pump(4);ck('dropped video opens',g.input_value('#title')=='Blues lick');ck('sidebar stays',g.is_visible('#appnav'))
    T=lambda:g.evaluate("document.getElementById('v').currentTime");t=T();g.keyboard.press('ArrowRight');pump(.4);ck('right arrow',T()>t+.5,(t,T()));g.keyboard.press('a');g.keyboard.press('Shift+ArrowRight');pump(.5);g.keyboard.press('b');pump(.4);ck('A/B keys',g.is_visible('#hA') and g.is_visible('#hB'))
    r=g.inner_text('#readout');g.keyboard.press('ArrowDown');ck('speed key',g.inner_text('#readout')!=r);g.click('#fwd1');g.keyboard.press(' ');pump(1);ck('space plays',not g.evaluate("document.getElementById('v').paused"));g.keyboard.press(' ');pump(.4);ck('space pauses',g.evaluate("document.getElementById('v').paused"))
    g.click('#secName');g.keyboard.type('ab l');ck('typing is safe',g.input_value('#secName')=='ab l');shot('player');g.keyboard.press('Control+2');pump(.8);ck('leaves clip',g.is_visible('#library'));shot('library_one')
    left=g.evaluate("[...document.querySelectorAll('main *')].filter(e=>!e.children.length&&/\\\\bTap (to|the|any)|iPhone|Safari|on the phone/.test(e.textContent)).map(e=>e.textContent.slice(0,90))");ck('no phone wording',not left,left);ck('no page errors',not errs,errs);b.close()
a.quit()
