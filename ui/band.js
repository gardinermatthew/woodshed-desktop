// The Band screen in the desktop app: the chord changes beside the transport, on every Band tab. The website itself isn't changed; it draws its chart under
// Chords, and this shows a live copy of it.
(() => {
if (window.top !== window || !window.chrome || !window.chrome.webview || window.__wsPlugin) return;
const CSS = `
html.desk #bandv{display:grid;grid-template-columns:minmax(0,1.25fr) minmax(0,1fr);column-gap:20px;align-items:start}html.desk #bandv[hidden]{display:none}
html.desk #bandv>*{grid-column:1/-1;min-width:0}html.desk #bandv>.subtabs{justify-self:start}html.desk #bandv>#t-keybar{display:none!important}
html.desk #bandv>#band{grid-column:1;max-width:none;align-self:stretch}html.desk #bandv>#chg{grid-column:2;align-self:stretch;display:flex;flex-direction:column;gap:8px}
html.desk #chg .ch-top{display:grid;grid-template-columns:84px minmax(0,1fr);gap:8px}html.desk #chg .sel{width:100%;background-color:var(--bg);margin:0}
html.desk #chg{container-type:inline-size}html.desk #bandv #tp-prog .rec{margin-top:0;border-top:0}html.desk #chg .chart{flex:1;margin:0;grid-auto-rows:minmax(46px,1fr)}html.desk #chg .chart div{min-height:46px;font-size:var(--fs,22px);cursor:pointer}html.desk #chg .chart div.nx{box-shadow:inset 0 0 0 2px var(--accent)}
html.desk #chg .chart div:hover:not(.cur){filter:brightness(1.12)}html.desk #chg .chart div:focus-visible{outline:2px solid var(--accent)}
html.desk #bandv #p-chart,html.desk #bandv #p-sel{display:none}html.desk #bandv .tpanel .col.l>.card{margin-top:0!important}
html.desk #b-bpm{cursor:text;border-radius:7px}html.desk #b-bpm:hover{background:var(--bg)}html.desk .bpmin{width:58px;font:inherit;text-align:center;background:var(--bg);color:var(--ink);border:0;border-radius:7px;padding:3px 0;-moz-appearance:textfield}html.desk .bpmin::-webkit-inner-spin-button{display:none}`;
function init() {
  const $ = i => document.getElementById(i), band = $('bandv'), src = $('p-chart'), key = $('t-key'), prog = $('p-sel'), stat = $('b-stat'), dots = $('b-dots'), bpm = $('b-bpm'), range = $('b-range'); if (!band || !src || !key || !prog || !stat || !dots || !window.Woodshed) return;
  document.head.append(Object.assign(document.createElement('style'), { textContent: CSS }));
  const box = Object.assign(document.createElement('div'), { id: 'chg', className: 'bandbox', innerHTML: '<div class="ch-top"><select class="sel" id="ch-key" aria-label="Key"></select><select class="sel" id="ch-prog" aria-label="Chord progression"></select></div><div class="chart" id="ch-chart"></div>' }); $('tp-mix').before(box);
  const K = $('ch-key'), G = $('ch-prog'), C = $('ch-chart'); K.innerHTML = key.innerHTML; G.innerHTML = prog.innerHTML; let was = '';
  // copy the website's chart. Same chords: only move the highlight, so the bar's sweep isn't restarted
  function copy() { const from = [...src.children], sig = from.map(d => d.textContent + (d.classList.contains('cont') ? '-' : '')).join('|'), at = from.findIndex(d => d.classList.contains('cur')), n = from.length;
    if (sig !== was) { was = sig; C.innerHTML = from.map((d, i) => `<div class="${d.classList.contains('cont') ? 'cont' : ''}" role="button" tabindex="0" data-k="${i}" aria-label="${d.getAttribute('aria-label') || ''}">${d.innerHTML}</div>`).join(''); const rows = Math.ceil(n / 4); C.style.setProperty('--fs', `min(${rows < 2 ? 38 : rows < 3 ? 32 : rows < 4 ? 27 : 23}px,${(100 / 2.3 / Math.max(...from.map(d => d.textContent.length), 1)).toFixed(2)}cqw)`); }
    C.style.setProperty('--bar', src.style.getPropertyValue('--bar')); [...C.children].forEach((d, i) => { d.classList.toggle('cur', i === at); d.classList.toggle('nx', at >= 0 && n > 1 && i === (at + 1) % n); });
    if (K.value !== key.value) K.value = key.value; if (G.value !== prog.value) G.value = prog.value; }
  new MutationObserver(copy).observe(src, { childList: true, subtree: true, attributes: true, attributeFilter: ['class', 'style'] });
  // The website only keeps its chart going while Chords is open. Picking the key it's already in makes it draw the chart again, with the right bar lit
  let t = 0; const poke = (ms = 12) => { clearTimeout(t); t = setTimeout(() => { if (band.hidden) return; if ($('tp-prog').hidden && key.onchange) key.onchange({ target: key }); copy(); }, ms); };
  new MutationObserver(() => poke()).observe(stat, { childList: true, subtree: true, characterData: true });
  new MutationObserver(() => { const d = dots.firstElementChild; if (d && d.classList.contains('on')) poke(); }).observe(dots, { childList: true, subtree: true, attributes: true, attributeFilter: ['class'] });
  band.addEventListener('click', () => poke(80)); document.addEventListener('woodshed:view', () => poke(0));
  K.onchange = () => { key.value = K.value; key.onchange({ target: key }); copy(); K.blur(); }; G.onchange = () => { prog.value = G.value; prog.onchange({ target: prog }); copy(); G.blur(); };
  const open = d => { const s = d && src.children[+d.dataset.k]; if (s) s.click(); }; C.onclick = e => open(e.target.closest('[data-k]')); C.onkeydown = e => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); e.stopPropagation(); open(e.target.closest('[data-k]')); } };
  // click the tempo to type one
  bpm.title = 'Click to type a tempo'; bpm.onclick = () => { if (bpm.nextElementSibling.className === 'bpmin') return; const x = Object.assign(document.createElement('input'), { type: 'number', className: 'bpmin', min: 30, max: 300, value: bpm.textContent }); x.setAttribute('aria-label', 'Tempo in beats per minute'); let done = false;
    const end = ok => { if (done) return; done = true; const v = Math.round(+x.value); x.remove(); bpm.hidden = false; if (ok && v > 0) { range.value = Math.min(300, Math.max(30, v)); range.dispatchEvent(new Event('input', { bubbles: true })); } };
    x.onkeydown = e => { e.stopPropagation(); if (e.key === 'Enter') end(true); if (e.key === 'Escape') end(false); }; x.onblur = () => end(true); bpm.hidden = true; bpm.after(x); x.focus(); x.select(); };
  poke(0);
}
document.readyState === 'loading' ? document.addEventListener('DOMContentLoaded', init) : init();
})();
