# Makes build/channel.html: the Woodshed Vocal panel with its fonts packed in, so it needs no internet.
import base64,os
d=os.path.dirname(os.path.abspath(__file__));b=lambda n:base64.b64encode(open(f'{d}/../art/fonts/{n}.ttf','rb').read()).decode()
face=''.join("@font-face{font-family:'%s';font-weight:%s;src:url(data:font/ttf;base64,%s)}"%(f,w,b(n)) for f,w,n in(('Barlow','400 700','barlow'),('Barlow Condensed','400 800','barlowc')))
G=lambda i,*s:f'<radialGradient id="{i}" cx=".36" cy=".28" r=".85">'+''.join(f'<stop offset="{o}" stop-color="{c}"/>' for o,c in s)+'</radialGradient>'
screws=''.join(f'<div class="screw" style="{p};--a:{a}deg"></div>' for p,a in(('left:7px;top:7px',20),('right:7px;top:7px',-40),('left:7px;bottom:5px',75),('right:7px;bottom:5px',8)))
page=f'''<!DOCTYPE html><html lang="en"><meta charset="utf-8"><title>Woodshed Vocal</title><style>{face}{open(d+'/channel.css').read()}</style>
<svg width="0" height="0" style="position:absolute"><defs>{G('bk',(0,'#5b5652'),(.5,'#2a2725'),(1,'#0d0c0b'))}{G('bk2',(0,'#46423f'),(.6,'#211f1d'),(1,'#141211'))}{G('br',(0,'#fff0c2'),(.45,'#d9b36a'),(1,'#7d5a1f'))}{G('face',(0,'#fff6da'),(.7,'#f3dfad'),(1,'#d9b878'))}</defs></svg>
<div id="fit"><div id="box"><div id="panel">{screws}<header><h1>Woodshed Vocal</h1><span>Tube preamp, opto compressor and EQ</span><select id="presets" aria-label="Starting points"></select></header>
<section id="pre"></section><div id="meter"><svg viewBox="0 0 300 172"><rect x="2" y="2" width="296" height="168" rx="12" fill="#0c0b09" stroke="#c9a45a" stroke-width="3"/><rect x="12" y="12" width="276" height="148" rx="6" fill="url(#face)"/><g id="scale" font-family="Barlow"></g><clipPath id="cw"><rect x="12" y="12" width="276" height="148" rx="6"/></clipPath><g clip-path="url(#cw)"><g id="needle"><path d="M152 178V58" stroke="#0003" stroke-width="3"/><path d="M150 176V54" stroke="#15100c" stroke-width="2.2"/></g><path d="M112 162a38 26 0 0 1 76 0z" fill="#15100c"/><path d="M12 12H288V44L12 96Z" fill="#fff" opacity=".13"/></g></svg></div><section id="comp"></section><section id="eq"></section><section id="outp"></section>
</div></div></div><script>{open(d+'/channel.js').read()}</script></html>'''
open(d+'/../build/channel.html','w').write(page)
# The same panel for the app's Vocal screen, in a frame of its own. The app's shortcuts still work after you click in it.
hook='''<style>#outp .lamp .sw{display:none}</style><script>window.__wsHost=o=>parent.__wsVocal(o);addEventListener('keydown',e=>{if(e.target.tagName==='INPUT')return;if(/^F\\d+$/.test(e.key)||((e.ctrlKey||e.metaKey)&&/^[1-9]$/.test(e.key))||(e.altKey&&/^Digit/.test(e.code))){e.preventDefault();parent.dispatchEvent(new parent.KeyboardEvent('keydown',{key:e.key,code:e.code,ctrlKey:e.ctrlKey,metaKey:e.metaKey,altKey:e.altKey,shiftKey:e.shiftKey,repeat:e.repeat,bubbles:true,cancelable:true}))}},true);</script><script>'''
import json
open(d+'/../build/vocal.js','w').write('if(window.top===window)window.__wsVocalPage='+json.dumps(page.replace('<script>',hook,1)).replace('</','<\\/')+';')
