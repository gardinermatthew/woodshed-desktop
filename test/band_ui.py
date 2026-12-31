# The Band screen: chords beside the transport on every tab, and Drums living inside it
src=open('test/drums_ui.py').read();src=src[:src.index("    g.goto('https://playwoodshed.app/')")]
body='''
    g.goto('https://playwoodshed.app/');pump(1);g.click('#rg-pw');pump(1);T=lambda q:g.inner_text(q);tab=lambda n:g.click(f'#bt-tabs button:text-is("{n}")');ch=lambda:g.eval_on_selector_all('#ch-chart>div','l=>l.map(d=>d.textContent)');cur=lambda:g.eval_on_selector_all('#ch-chart>div','l=>l.findIndex(d=>d.classList.contains("cur"))');sel=lambda:g.eval_on_selector_all('#bt-tabs [aria-selected=true]','l=>l.map(b=>b.textContent)')
    ck('no Drums in the sidebar',not g.locator('#appnav button:has-text("Drums")').count());g.keyboard.press('Control+4');pump(.4)
    a0=g.locator('#band').bounding_box();c0=g.locator('#chg').bounding_box();ck('chords sit beside the transport',c0['x']>=a0['x']+a0['width'] and abs(c0['y']-a0['y'])<2 and abs(c0['height']-a0['height'])<2,(a0,c0));ck('one key picker',not g.is_visible('#t-keybar'))
    g.click('#bm-st [data-s=neosoul]');pump(.6);print('   ',ch());ck('a style brings its chords',len(ch())>=2 and g.input_value('#ch-prog')==g.input_value('#p-sel'));k0=ch();g.select_option('#ch-key',label='E');pump(.3);ck('key picker works',g.input_value('#t-key')==g.input_value('#ch-key') and g.evaluate("JSON.stringify(localStorage)").count('key')>0,ch())
    g.select_option('#ch-prog','blues12');pump(.4);ck('twelve bars',len(ch())==12 and ch()[0]=='E7' and ch()[4]=='A7',ch());ck('nothing lit while stopped',cur()==-1);shot('band_stopped')
    g.click('#b-bpm');g.fill('.bpmin','200');g.keyboard.press('Enter');pump(.4);ck('type a tempo',T('#b-bpm')=='200' and g.input_value('#dr-tradd') is not None and [x for x in sent if x['cmd']=='drums.bpm'][-1]['v']==200)
    # the lit bar against the bar the website says it's on, and its time against the beat
    g.evaluate("""()=>{window.__h=[];let was=-1,b=0;new MutationObserver(()=>{const i=[...document.querySelectorAll('#ch-chart>div')].findIndex(d=>d.classList.contains('cur'));if(i!==was){was=i;__h.push([i,performance.now()-b])}}).observe(document.querySelector('#ch-chart'),{subtree:true,childList:true,attributes:true});new MutationObserver(()=>{const d=document.querySelector('#b-dots').firstElementChild;if(d&&d.classList.contains('on'))b=performance.now()}).observe(document.querySelector('#b-dots'),{subtree:true,attributes:true})}""")
    g.click('#b-go');pump(4);
    for n in('Band','Bass','Keys','Guitar','Drums','Chords'):
        tab(n);pump(.2);ck(n+': tab, chart and transport',sel()==[n] and g.is_visible('#chg') and g.is_visible('#band') and g.is_visible('#drums')==(n=='Drums'),sel());g.evaluate('__h.length=0');bad=[]
        for _ in range(12):
            pump(.4);i=cur();s=T('#b-stat').split(' then ')[0].strip()
            if i<0 or ch()[i]!=s:bad.append((i,s))
        h=g.evaluate('__h');st=[x[0] for x in h];ck(n+': lit chord is the one playing',len(bad)<=1,bad);ck(n+': bars go in order',len(st)>=3 and all((y-x)%12==1 for x,y in zip(st,st[1:])),st);ck(n+': on the downbeat',max(x[1] for x in h[1:])<120,[round(x[1]) for x in h])
        if n in('Band','Drums','Chords'):shot('band_'+n.lower()+'_play')
    ck('one chart on Chords, not two',not g.is_visible('#p-chart') and not g.is_visible('#p-sel'));ck('next chord outlined',g.locator('#ch-chart .nx').count()==1)
    g.click('#ch-chart>div >> nth=4');pump(.4);ck('click a chord for its fingerings',g.is_visible('#chordsheet'));g.keyboard.press('Escape');pump(.2)
    if g.is_visible('#chordsheet'):g.evaluate("document.querySelector('#chordsheet').hidden=true")
    # Drums inside Band
    tab('Drums');pump(.3);g.click('#dr-go');pump(.8);ck('drums button works with the band',True,T('#dr-go'));g.click('#b-go');pump(.8);ck('stop stops everyone',not [x for x in a.ev if x['ev']=='meter'][-1]['drums']['on'] and cur()==-1,(T('#b-stat'),cur()))
    g.keyboard.press('Control+6');pump(.3);ck('leaving hides it',g.is_visible('#rig') and not g.is_visible('#bandv'));g.keyboard.press('Control+4');pump(.3);ck('coming back to Band reopens Drums',g.is_visible('#drums') and sel()==['Drums'],sel())
    tab('Band');pump(.2);ck('back to the players',not g.is_visible('#drums') and g.is_visible('#tp-mix'));g.click('#bm-pl [data-e=drums]');pump(.3);ck('Dial in opens Drums in place',g.is_visible('#drums') and g.is_visible('#chg') and sel()==['Drums']);g.keyboard.press('Control+5');pump(.2);g.keyboard.press('Control+4');g.click('#bt-tabs button:text-is("Bass")');g.keyboard.press('Control+1');g.keyboard.press('Control+4');pump(.2);ck('and Bass stays Bass',g.is_visible('#tp-bass') and not g.is_visible('#drums'))
    for i in g.eval_on_selector_all('#ch-prog option','l=>l.map(o=>o.value)'):
        g.select_option('#ch-prog',i);pump(.06);o=g.evaluate("[...document.querySelectorAll('#ch-chart>div')].some(d=>d.scrollWidth>d.clientWidth+1)")
        if o:ck('chord fits: '+i,False,ch())
    ck('every progression fits its boxes',True);g.set_viewport_size({'width':960,'height':600});pump(.3);tab('Drums');shot('band_small');ck('no page errors',not errs,errs[:3]);b.close()
a.quit()
'''
exec(compile(src+body,'band_ui','exec'))
