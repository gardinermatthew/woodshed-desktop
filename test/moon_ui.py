# Moon Reel on the board, with the live engine
src=open('test/drums_ui.py').read();src=src[:src.index("    g.goto('https://playwoodshed.app/')")]
body='''
    def ST():n=len(a.ev);a.send(cmd='hello');pump(.4);return [x for x in a.ev[n:] if x['ev']=='state'][-1]
    g.goto('https://playwoodshed.app/');pump(1);g.keyboard.press('Control+6');g.click('#rg-pw');pump(1);g.click('#rg-add');pump(.3);ck('on the shelf',g.locator('#rg-shelf button:has-text("Moon Reel")').count()==1);g.click('#rg-shelf button:has-text("Moon Reel")');pump(.6);ck('goes on the end of the board',ST()['board'][-1]=='moonreel',ST()['board'])
    m=g.locator('[data-id=moonreel]');ck('seven knobs, twelve modes',m.locator('.kn').count()==7 and m.locator('option').count()==12);m.locator('.fs').click();pump(.4);ck('steps on',ST()['params']['moonreel.on']==1);m.locator('select').select_option('10');pump(.5);ck('mode reaches the engine',ST()['params']['moonreel.mode']==10,ST()['params']['moonreel.mode']);pump(1);ck('no drop-outs',[x for x in a.ev if x['ev']=='meter'][-1]['drops']<5)
    ck('art loaded',g.evaluate("getComputedStyle(document.querySelector('[data-id=moonreel]')).getPropertyValue('--pic').length>0"));shot('moon');m.screenshot(path='/tmp/moon_pedal.png');k=m.locator('.kn').first;ck('rate reads in milliseconds','ms' in (k.get_attribute('aria-valuetext') or ''),k.get_attribute('aria-valuetext'))
    ck('no page errors',not errs,errs);b.close()
a.quit()
'''
exec(compile(src+body,'moon_ui','exec'))
