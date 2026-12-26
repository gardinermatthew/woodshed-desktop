# Makes build/plugin.html: the empty page the Rig screen is drawn on inside a plugin window. Everything is packed in, so it needs no internet.
import base64,os
d=os.path.dirname(os.path.abspath(__file__));b=lambda n:base64.b64encode(open(f'{d}/../art/fonts/{n}.ttf','rb').read()).decode()
css=open(d+'/plugin.css').read();face=''.join("@font-face{font-family:'%s';font-weight:%s;src:url(data:font/ttf;base64,%s)}"%(f,w,b(n)) for f,w,n in(('Barlow','400 700','barlow'),('Barlow Condensed','400 800','barlowc')))
open(d+'/../build/plugin.html','w').write(f'''<!DOCTYPE html><html class="desk" data-theme="dark" lang="en"><meta charset="utf-8"><title>Woodshed Rig</title><style>{face}{css}</style>
<nav id="appnav"></nav><main></main><script>window.Woodshed={{clipOpen:()=>false,showView:()=>{{}},view:()=>''}};document.addEventListener('DOMContentLoaded',()=>setTimeout(()=>{{const b=document.querySelector('#appnav button');b&&b.click()}}));</script></html>''')
