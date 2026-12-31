// The real thing on a Mac: drums from the engine, metronome from WebKit, and how far apart they end up
const w=t=>new Promise(r=>setTimeout(r,t)),q=s=>document.querySelector(s),key=k=>dispatchEvent(new KeyboardEvent('keydown',{key:k,bubbles:true}));
key('F3');await w(4000);const tab=[...document.querySelectorAll('#appnav button')].find(b=>/Tools/.test(b.textContent));tab.click();await w(300);[...document.querySelectorAll('#t-tabs button')].find(b=>/Metronome/.test(b.textContent)).click();await w(300);
q('#m-go').click();const held=q('#b-stat').textContent;await w(7000);const e=[];for(let i=0;i<40;i++){e.push(__wsSync.info().err*1000);await w(100)}const i=__wsSync.info(),m=e.filter(x=>x!=null).map(Math.abs).sort((a,b)=>a-b);
return JSON.stringify({synced:i.live&&m.length>20&&m[m.length>>1]<4,held,middle:m[m.length>>1],worst:m[m.length-1],live:i.live,ctx:i.on,on:q('#m-go').classList.contains('on'),bpm:[q('#m-bpm').value,q('#b-bpm').textContent],bar:i.B,status:q('#rg-st').textContent})
