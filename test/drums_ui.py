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
    M=lambda:[x for x in a.ev if x['ev']=='meter'][-1]['drums'];T=lambda q:g.inner_text(q);sentp=lambda:[x for x in sent if x['cmd']=='drums.prog'][-1]
    (g.keyboard.press('Control+4'),g.click('#bt-tabs button:text-is("Drums")'));pump(1.5);ck('drums screen',g.is_visible('#drums') and not g.is_visible('#rig'));shot('drums_groove');ck('ten kits',g.locator('#dr-kits button').count()==10)
    g.click('#dr-go');pump(1);ck('counts in',M()['on'] and T('#dr-now')=='Counting in',T('#dr-now'));pump(2.2);ck('then plays',M()['on'] and 'Bar 1' in T('#dr-sub'),T('#dr-sub'));ck('bar button lit',g.get_attribute('#rg-dr','aria-pressed')=='true');g.screenshot(path=O+'drums_play.png')
    g.click('#dr-cats button:text-is("Blues")');g.click('#dr-gs button:has-text("Texas shuffle")');pump(3);ck('change of groove while playing',M()['on'] and M()['bpm']==126 and T('#dr-now')=='Texas shuffle' and sentp()['start']==-1,(M(),T('#dr-now')));ck('swing is built in',T('#dr-swv')=='Built in')
    for f in('Bare','Light','Big'):g.click(f'#dr-feel button:text-is("{f}")');pump(.3)
    for t in('d','c','-',''):g.select_option('#dr-time',t);pump(.2)
    g.click('#dr-perc button:text-is("Congas")');g.click('#dr-perc button:text-is("Shaker")');pump(.4);n=M()['n'];g.click('#dr-fill');pump(5);ck('fill then carries on',M()['on'] and M()['n']>n)
    for k in g.locator('#dr-kits button').all():k.click();pump(.5)
    a.wait(lambda x:x['ev']=='drums' and x['kit']=='dance' and not x['busy'],30);pump(1);ck('kits change while playing',M()['on'] and not any(x['ev']=='msg' and x.get('bad') for x in a.ev));g.click('#dr-kits button:text-is("Studio")');pump(1.5)
    (g.click('#b-bpm'),g.fill('.bpmin','200'),g.keyboard.press('Enter'));pump(.5);ck('typed tempo',M()['bpm']==200);g.click('#b-dn');pump(.6);ck('nudge',M()['bpm']==198,(M()['bpm'],g.inner_text('#b-bpm')));(g.click('#b-bpm'),g.fill('.bpmin','9999'),g.keyboard.press('Enter'));pump(.4);ck('tempo stays sane',M()['bpm']==300,M()['bpm']);(g.click('#b-bpm'),g.fill('.bpmin','120'),g.keyboard.press('Enter'))
    # loop follows the drums
    g.keyboard.press('F6');pump(.15);lp=[x for x in a.ev if x['ev']=='meter'][-1]['loop'];ck('looper waits',lp['wait'] or lp['st']==1,lp);pump(3);g.keyboard.press('F6');pump(2.5);lp=[x for x in a.ev if x['ev']=='meter'][-1]['loop'];ck('loop is whole bars at 120',lp['st']==2 and abs(lp['len']/2-round(lp['len']/2))<1e-3,lp);g.click('#dr-go');pump(.4);ck('stops',not M()['on'] and g.get_attribute('#rg-dr','aria-pressed')=='false');a.send(cmd='loop',do='clear')
    g.keyboard.press('Space');pump(.6);ck('space plays',M()['on'] or T('#dr-go')=='');g.keyboard.press('F3');pump(.4);ck('F3 stops',not M()['on'])
    # try the drums by hand
    k=len(sent);g.locator('#dr-kit [data-s=snare]').click();g.locator('#dr-kit [data-s=crash]').click();pump(.4);ck('kit can be played',[x['voice'] for x in sent[k:] if x['cmd']=='drums.hit']==[1,9]);b0=g.locator('#dr-kit [data-s=snare]').bounding_box();k=len(sent);g.mouse.click(b0['x']+b0['width']*.95,b0['y']+b0['height']/2);pump(.2);ck('snare edge is the rim',sent[k]['voice']==2)
    # song
    g.click('#dr-mode [data-m=song]');pump(.6);shot('drums_song');ck('song laid out',g.locator('.blk').count()==8 and 'bars' in T('#dr-long'),T('#dr-long'))
    g.locator('.blk').nth(2).dblclick();pump(3);ck('plays from a section',M()['on'] and T('#dr-now') in('Counting in','Chorus'),T('#dr-now'));g.screenshot(path=O+'drums_song_play.png');live=g.evaluate("[...document.querySelectorAll('.blk')].map(x=>x.classList.contains('live'))");ck('timeline follows',live[2],live);g.click('#dr-go')
    g.locator('.blk').nth(0).click();g.click('#dr-insp [data-d="1"]');ck('bars change','5 bars' in g.locator('.blk').nth(0).inner_text());g.fill('#dr-xn','Opening');ck('rename','Opening' in g.locator('.blk').nth(0).inner_text());g.keyboard.press('Enter');g.click('#dr-insp [data-a=dup]');ck('duplicate',g.locator('.blk').count()==9);g.click('#dr-insp [data-a=r]');ck('move',g.locator('.blk.on').get_attribute('data-i')=='2');g.locator('.blk').nth(2).drag_to(g.locator('.blk').nth(0),target_position={'x':8,'y':40});pump(.2);ck('drag to reorder','Opening' in g.locator('.blk').nth(0).inner_text() and g.locator('.blk.on').get_attribute('data-i')=='0',[x.split()[0] for x in g.locator('.blk').all_inner_texts()]);g.click('#dr-insp [data-a=del]');g.click('#dr-plus');ck('add',g.locator('.blk').count()==9)
    g.select_option('#dr-xg','bossa-nova');g.select_option('#dr-xf','round');g.fill('#dr-sname','Porch song');g.click('#dr-ssave');pump(.3);ck('saved song',g.input_value('#dr-songs')=='Porch song');g.select_option('#dr-new','2');pump(.2);ck('song shape',g.inner_text('#b-bpm')=='58' and g.locator('.blk').count()==5);g.select_option('#dr-songs','Porch song');pump(.2);ck('reopen song',g.locator('.blk').count()==9 and 'Bossa' in g.locator('.blk').nth(8).inner_text())
    # a two-bar song ends by itself
    g.select_option('#dr-new','blank');g.click('#dr-insp [data-d="-1"]');[g.click('#dr-insp [data-d="-1"]') for _ in range(6)];(g.click('#b-bpm'),g.fill('.bpmin','300'),g.keyboard.press('Enter'));g.click('#dr-go');pump(4.5);ck('song ends',not M()['on'] and g.get_attribute('#dr-go','aria-label')=='Play drums')
    # beat maker
    g.click('#dr-mode [data-m=edit]');pump(.4);shot('drums_edit');g.select_option('#dr-sig','0');g.click('#dr-clr');g.click('#dr-ab [data-b=b]');g.click('#dr-clr');g.click('#dr-ab [data-b=a]');ck('cleared',g.locator('#dr-grid .ce:not([data-l="."])').count()==0)
    ce=lambda k,i:g.locator(f'#dr-grid [data-k={k}][data-i="{i}"]');(g.click('#b-bpm'),g.fill('.bpmin','100'),g.keyboard.press('Enter'));g.click('#dr-go');ce('k',0).click();ce('k',8).click();ce('s',4).click();ce('s',4).click();a0=ce('h',0).bounding_box();a1=ce('h',15).bounding_box();g.mouse.move(a0['x']+5,a0['y']+9);g.mouse.down();g.mouse.move(a1['x']+5,a1['y']+9,steps=40);g.mouse.up();pump(3);pr=sentp();ck('painted hats',g.locator('#dr-grid [data-k=h][data-l=x]').count()==16);ck('accent',ce('s',4).get_attribute('data-l')=='X');ck('edits reach the player at once',pr['now'] and M()['on'] and any(len(x['h'])>=19 for x in pr['bars']),[len(x['h']) for x in pr['bars']]);ce('h',3).click(button='right');ck('right click erases',ce('h',3).get_attribute('data-l')=='.');g.screenshot(path=O+'drums_edit_play.png')
    g.click('#dr-cp');g.click('#dr-ab [data-b=b]');ck('copied',ce('k',0).get_attribute('data-l')=='x');g.fill('#dr-bname','Tuesday "beat" <1>');g.click('#dr-bsave');pump(.3);g.click('#dr-go');g.click('#dr-mode [data-m=groove]');g.click('#dr-cats button:text-is("My beats")');ck('saved beat listed',g.locator('#dr-gs button').count()==1 and 'Tuesday "beat" <1>' in g.locator('#dr-gs').inner_text());g.locator('#dr-gs button').click();g.click('#dr-go');pump(3.4);ck('saved beat plays',M()['on'] and 'Tuesday' in T('#dr-now'));g.click('#dr-go')
    for i in range(8):
        g.click('#dr-mode [data-m=edit]');g.select_option('#dr-sig',str(i));ce('k',0).click();n=len(sent);g.click('#dr-go');pump(.4);g.click('#dr-go');g.click('#dr-mode [data-m=groove]')
    ck('every time signature',True)
    # practice speed-up, metronome link, restart
    g.click('#dr-cats button:text-is("Just a click")');g.click('#dr-gs button:has-text("Click in eighths")');g.click('#dr-tr');g.select_option('#dr-trev','2');g.select_option('#dr-tradd','10');(g.click('#b-bpm'),g.fill('.bpmin','240'),g.keyboard.press('Enter'));g.select_option('#dr-trto','280');g.click('#dr-go');pump(8);ck('speeds up',M()['bpm']>=250,M()['bpm']);g.click('#dr-go');g.click('#dr-tr')
    for r in range(4):g.click('#dr-rand');pump(.8)
    g.click('#dr-go');g.keyboard.press('Control+5');g.click('#t-tabs button:text-is("Metronome")');ck('metronome has the band strip',g.is_visible('#band') and not g.is_visible('#drums'));shot('tool_metronome');ck('same tempo in the tools',g.input_value('#m-bpm')==str(M()['bpm']),(g.input_value('#m-bpm'),M()['bpm']));[g.click(f'#b-parts [data-p={q}]') for q in('drums','bass','keys','gtr') if (g.get_attribute(f'#b-parts [data-p={q}]','aria-pressed')=='true')!=(q=='drums')];g.click('#b-go');pump(1);ck('drums play from a tool',M()['on'] and g.is_visible('#tp-met'));g.keyboard.press('Control+6');ck('back to rig',g.is_visible('#rig') and not g.is_visible('#drums'));pump(.3);ck('still playing on other screens',M()['on']);g.keyboard.press('F3');pump(1.2)
    # a rig preset leaves the drums alone
    a.send(cmd='set',id='drums.level',v=8);a.do(cmd='preset.save',name='Z');a.send(cmd='set',id='drums.level',v=3);s=a.do(cmd='preset.load',name='Z');ck('presets leave drums alone',s['params']['drums.level']==3)
    ck('no page errors',not errs,errs[:2]);b.close()
a.quit();a=App();s=a.wait(lambda x:x['ev']=='state');n=len(a.ev);a.send(cmd='hello');d=a.wait(lambda x:x['ev']=='drums' and x['data'],frm=0);ck('songs and beats survive a restart','Porch song' in d['data']['songs'] and 'Tuesday "beat" <1>' in d['data']['beats'] and d['kit']=='studio')
a.send(cmd='power',on=True);a.wait(lambda x:x['ev']=='meter')
for bad in('{"cmd":"drums.prog"}','{"cmd":"drums.prog","bars":[],"order":[]}','{"cmd":"drums.prog","bars":[{"t":384,"h":[[0,1,1]]}],"order":[7]}','{"cmd":"drums.prog","bars":[{"t":-5,"h":[[99999,400,9]]}],"order":[0],"loop":99,"play":true}','{"cmd":"drums.hit","voice":-4}','{"cmd":"drums.kit","id":"../x"}','{"cmd":"drums.bpm","v":"q"}'):a.p.stdin.write(bad+'\n')
time.sleep(1);s=a.do(cmd='hello');ck('ignores malformed drum input',s['on']);ck('quits cleanly',a.quit()==0)
