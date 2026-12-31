// Desktop layout for Woodshed. Rearranges playwoodshed.app inside the desktop app only; the website itself isn't changed.
(() => {
if (window.top !== window || !window.chrome || !window.chrome.webview || window.__wsDesk) return; window.__wsDesk = true;
const send = o => window.chrome.webview.postMessage(JSON.stringify(o));
const CSS = `
html.desk{--side:204px;--bar:76px;scroll-padding:16px 0 calc(var(--bar) + 16px);--hi:color-mix(in srgb,var(--ink) 9%,transparent);scrollbar-color:var(--line) transparent}
html.desk body{font-size:15px;padding:0 0 var(--bar) var(--side);height:auto;min-height:100%}
html.desk main{max-width:1800px;margin:0;padding:22px 30px 34px}
html.desk button,html.desk .pick,html.desk .btn2,html.desk nav,html.desk .lbl,html.desk h1,html.desk h2,html.desk h3{user-select:none;-webkit-user-select:none}
html.desk button:not(:disabled):hover,html.desk .pick:hover,html.desk .filebtn:hover,html.desk .venmo:hover{filter:brightness(1.12)}
html.desk[data-theme="light"] button:not(:disabled):hover{filter:brightness(.95)}
/* sidebar */
html.desk #appnav,html.desk #appnav[hidden]{position:fixed;left:0;top:0;bottom:var(--bar);overflow-y:auto;width:var(--side);z-index:9;margin:0;padding:18px 10px 12px;border-radius:0;background:var(--surface);border-right:1px solid var(--line);display:flex!important;flex-direction:column;gap:2px;grid-template-columns:none}
html.desk #appnav .brand{display:flex;align-items:center;gap:10px;font:700 25px/1 "Barlow Condensed",sans-serif;padding:0 10px 18px;user-select:none}
html.desk #appnav .brand img{width:30px;height:30px;border-radius:7px}
html.desk #appnav button{display:flex;align-items:center;gap:12px;min-height:38px;padding:0 10px;border-radius:7px;font:600 15px/1 "Barlow",system-ui,sans-serif;text-align:left;color:var(--muted);flex:none}
html.desk #appnav button:hover{background:var(--hi);color:var(--ink);filter:none}
html.desk #appnav button[aria-selected="true"]{background:var(--bg);color:var(--ink);box-shadow:inset 3px 0 0 var(--accent)}
html.desk #appnav button svg{width:19px;height:19px;margin:0;flex:none;fill:currentColor}html.desk #appnav button[aria-selected="true"] svg{fill:var(--accent)}
html.desk #appnav button kbd{margin-left:auto;font:400 12px "Barlow",sans-serif;color:var(--muted);opacity:.75}
html.desk #appnav .push{margin-top:auto}
/* page furniture */
html.desk .vhead,html.desk #ear header{margin:0 0 18px;align-items:center;justify-content:flex-start;gap:16px;min-height:38px}
html.desk .vhead h1,html.desk #ear h1{font-size:34px;line-height:1}
html.desk .vhead>.pick,html.desk .vhead>.right{margin-left:auto}html.desk #ear .score{margin-left:auto}
html.desk .pick{padding:0 18px;min-height:38px;border-radius:8px;font-size:15px}
html.desk .btn2,html.desk #ear .btn{min-height:36px;border-radius:8px;padding:0 14px;font-size:15px}
html.desk .card,html.desk .fine,html.desk .an{border-radius:10px;padding:16px;margin-top:0}
html.desk .card h3{font-size:20px;margin-bottom:8px}
html.desk select.sel{border-radius:8px;font-size:15px;min-height:38px}
html.desk .presets{flex-wrap:wrap;overflow:visible}html.desk .presets button{padding:7px 12px;border-radius:7px;font-size:15px;flex:0 1 auto;min-width:46px}
html.desk .extras button{padding:7px 14px;font-size:14px}
html.desk .subtabs,html.desk #ear .tabs{display:inline-flex;gap:2px;border-radius:9px;padding:3px}
html.desk .subtabs button,html.desk #ear .tabs button{min-height:32px;padding:0 18px;border-radius:7px;font:600 15px "Barlow",sans-serif}
html.desk .stompbtn{width:84px;height:84px;margin-top:8px}html.desk .stompbtn svg{width:32px;height:32px}
html.desk input[type=range]{height:24px}
html.desk .lbl{margin:16px 0 6px}html.desk .hint{line-height:1.45}
html.desk .wbar{top:0;border-radius:8px;margin:0 0 16px}
html.desk .split{display:grid;grid-template-columns:minmax(0,1.25fr) minmax(0,1fr);gap:20px;align-items:start}
html.desk .col{display:grid;gap:16px;min-width:0}html.desk .col.flow{display:block}
html.desk .sheet{align-items:center;padding:24px}html.desk .sheet-card{max-width:820px;border-radius:12px;padding:20px;border:1px solid var(--line)}
/* clips */
html.desk #library .intro{margin:0 0 18px}
html.desk .clips{display:grid;grid-template-columns:repeat(auto-fill,minmax(210px,1fr));gap:18px;margin:0}
html.desk .clips .empty-lib{grid-column:1/-1;border:2px dashed var(--line);border-radius:12px;padding:90px 20px}
html.desk .clip{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:8px;padding:8px 8px 10px;border:0;border-radius:10px;background:var(--surface);position:relative;align-content:start}
html.desk .clip:hover{box-shadow:inset 0 0 0 1px var(--accent)}
html.desk .clip img,html.desk .clip .ph{grid-column:1/-1;width:100%;height:auto;aspect-ratio:16/10;border-radius:6px;background:var(--bg);cursor:pointer}
html.desk .clip-open>div:last-child{padding-left:4px;cursor:pointer}html.desk .clip-title{font-size:15px}html.desk .clip-meta{font-size:13px}
html.desk .clip .remove{align-self:start;opacity:0;font-size:13px;padding:6px 8px}html.desk .clip:hover .remove,html.desk .clip .remove:focus-visible,html.desk .clip .remove.confirm{opacity:1}
html.desk.dropping::after{content:"Drop the video to add it";position:fixed;inset:12px;z-index:50;display:grid;place-items:center;border:3px dashed var(--accent);border-radius:16px;background:color-mix(in srgb,var(--bg) 86%,transparent);font:700 34px "Barlow Condensed",sans-serif;pointer-events:none}
/* player */
html.desk #player .topbar{margin-bottom:14px}html.desk #player .title-input{font-size:26px}
html.desk #player .split{grid-template-columns:minmax(0,1.75fr) minmax(320px,1fr);gap:24px}
html.desk #player .col.l{position:sticky;top:16px;display:block}html.desk #player .col.r{display:block}
html.desk #player video{max-height:max(220px,calc(100vh - 568px))}html.desk #player .zwave{height:92px}
html.desk .transport button{height:42px;border-radius:8px}html.desk .loop button{padding:9px 4px;border-radius:8px}
html.desk #player .speed{margin-top:0}html.desk .readout{font-size:48px}html.desk .nudge button{width:40px;height:40px;font-size:21px}
html.desk .key button{height:40px;border-radius:8px}html.desk .key{grid-template-columns:44px 1fr 44px auto}
html.desk #player .an{margin-top:14px}html.desk #player h2{font-size:20px;margin:20px 0 8px}html.desk #player .card,html.desk #player .fine{margin-top:12px}
/* workout, ear, tools */
html.desk .rtimer{margin:6px auto 10px}
html.desk #ear .split{margin-top:16px}html.desk #ear .estage,html.desk #ear .answers{margin:0}html.desk #ear details{margin:0;border-radius:10px}html.desk #ear .estage{border-radius:10px}
html.desk #ear .stomp{width:100px;height:100px}html.desk #ear .ans{min-height:52px}
html.desk #t-keybar{display:grid;max-width:460px;margin:14px 0 0}html.desk #t-keybar[hidden]{display:none!important}
html.desk .tpanel>.split{margin-top:18px}html.desk .tpanel .col.r{background:var(--surface);border-radius:10px;padding:4px 18px 18px}
html.desk .tpanel .col.r .presets button,html.desk .tpanel .col.r .nbtns button{background:var(--bg)}html.desk .tpanel .col.r .presets button.on{background:var(--ink);color:var(--bg)}
html.desk .tpanel .col.r .nbtns button.ok{background:var(--accent)}html.desk .tpanel .col.r .card{padding:14px 0 0;background:transparent}html.desk .tpanel .col.r .rec{margin-top:18px;border-top:1px solid var(--line);border-radius:0}
html.desk .tpanel .col.r .card .btn2,html.desk .tpanel .col.r .btn2{background:var(--bg)}html.desk .tpanel .col.r .btn2.pri,html.desk .tpanel .col.r .card .btn2.pri,html.desk .tpanel .col.r .card .rec-go{background:var(--accent);color:var(--accent-ink)}html.desk .tpanel .col.r .card .rec-go.on{background:var(--loop);color:#fff}
html.desk #bandv .tpanel>.split{align-items:start}html.desk #bandv .tpanel .col.r .bpl,html.desk #bandv .tpanel .col.r .gs button:not(.del),html.desk #bandv .tpanel .col.r .bsave input{background:var(--bg)}html.desk #bandv .col.l>.lbl:first-child{margin-top:0}html.desk .bneck{max-height:200px}html.desk .tpanel .col.l>.sel+.card{margin-top:12px}html.desk .neck{margin-top:20px}html.desk .nk{width:100%}
/* notepad: list and page side by side */
html.desk #notepad{display:grid;grid-template-columns:320px minmax(0,1fr);gap:24px}html.desk #notepad[hidden]{display:none!important}
html.desk #np-list,html.desk #np-list[hidden]{display:block!important}html.desk #np-back{display:none}
html.desk #np-new{width:auto;margin-left:auto}html.desk .np-search{margin:0;border-radius:8px}
html.desk .np-item{padding:10px;border-radius:7px;border:0}html.desk .np-item:hover,html.desk .np-item.open{background:var(--surface);filter:none}
html.desk #np-edit .topbar{margin:0 0 18px;min-height:38px}html.desk .np-text{min-height:calc(100vh - var(--bar) - 180px);border-radius:10px;padding:18px 20px;resize:none}
html.desk #np-hold{display:grid;place-items:center;color:var(--muted);border:2px dashed var(--line);border-radius:12px;min-height:calc(100vh - var(--bar) - 60px)}
html.desk #np-edit:not([hidden])~#np-hold{display:none}
/* settings */
html.desk #settings .split{grid-template-columns:minmax(0,1fr) minmax(0,1fr)}
html.desk .keys{display:grid;grid-template-columns:auto 1fr;gap:7px 16px;margin:0;font-size:14px}html.desk .keys dt{font-weight:600;white-space:nowrap}html.desk .keys dd{margin:0;color:var(--muted)}
@media (max-width:1120px){html.desk{--side:172px}html.desk main{padding:18px 20px 28px}html.desk #appnav button kbd{display:none}html.desk #notepad{grid-template-columns:250px minmax(0,1fr)}}`;
const root = () => document.documentElement, style = Object.assign(document.createElement('style'), { textContent: CSS });
const early = () => { root().classList.add('desk'); root().append(style); };
if (root()) early(); else { const o = new MutationObserver(() => { if (root()) { o.disconnect(); early(); } }); o.observe(document, { childList: true }); }

const ICON = {
  workout: 'M4 9h2V6h3v5h6V6h3v3h2v6h-2v3h-3v-5H9v5H6v-3H4z', practice: 'M4 5h16v14H4zm6 3.5v7l6-3.5z', ear: 'M12 3a7 7 0 0 0-7 7v7a3 3 0 0 0 3 3h2v-8H7v-2a5 5 0 0 1 10 0v2h-3v8h2a3 3 0 0 0 3-3v-7a7 7 0 0 0-7-7z',
  band: 'M3 19V9h4v10zm5 0V4h4v15zm5 0v-8h4v8zm5 0V7h3v12z',
  tools: 'M5 3h2v8h2v3H7v7H5v-7H3v-3h2zm6 0h2v3h2v3h-2v12h-2V9H9V6h2zm6 0h2v11h2v3h-2v4h-2v-4h-2v-3h2z' };
const MAC = !!window.__wsMac;
const WORDS = [[/This video isn’t stored on the phone anymore\. Choose it again from Photos;/, 'This video isn’t stored in the app. Choose the file again;'], [/ On iPhone, allow microphone access when asked\./, ' To tune your electric through your interface, use Tuner in the bar below.'], [/^Match phone$/, MAC ? 'Match Mac' : 'Match Windows'],
  [/ Use it to move between Safari and the home-screen app, or to a new[^.]*\./, ' Use it to bring your clips and progress over from the browser.'], [/After an update, close the app completely and reopen it to get the new version\./, 'Website updates show up here by themselves. Press ' + (MAC ? '⌘R' : 'F5') + ' to check.'],
  [/\bTap (to|again|the|anywhere|any|a|one|New)\b/g, 'Click $1'], [/· tap any/, '· click any'], [/Add a screen recording to start\./, 'Drop a video here, or press Add a video.']];
if (MAC) { // Mac laptops keep the F keys for brightness and volume, so the Play menu has ⌘ shortcuts instead
  const K = { F3: '⌘D', F4: '⌘E', F6: '⌘L', F7: '⌘.', F8: '⌘T', F9: '⇧⌘R', F11: '⌃⌘F' }, fix = s => s.replace(/Shift \+ (F3|F6)\b/g, (m, k) => '⇧' + K[k]).replace(/\bF(11|[346789])\b/g, m => K[m] || m).replace(/\bAlt \+/g, 'Option +').replace(/\bCtrl \+/g, '⌘');
  WORDS.push([/\bF4 switches slow/, '⌘E switches slow']); addEventListener('mouseover', e => { const b = e.target.closest && e.target.closest('[title]'); if (b) { const t = fix(b.title); if (t !== b.title) b.title = t; } }, true); }
function reword(n) { if (n.nodeType === 1) { const w = document.createTreeWalker(n, NodeFilter.SHOW_TEXT); let t; while ((t = w.nextNode())) reword(t); return; }
  if (n.nodeType !== 3 || !n.parentElement || n.parentElement.closest('.clip-title,.np-item,.bt,.sec-load,textarea,style,script')) return; let s = n.data; for (const [a, b] of WORDS) s = s.replace(a, b); if (s !== n.data) n.data = s; }

function init() {
  const $ = id => document.getElementById(id), nav = $('appnav'), main = document.querySelector('main'); if (!nav || !main || !window.Woodshed) { root().classList.remove('desk'); return; }
  document.head.append(style); const mk = (t, c, h) => Object.assign(document.createElement(t), { className: c || '', innerHTML: h || '' });
  // sidebar
  const brand = mk('div', 'brand', '<img src="icons/crt-icon-192.png" alt="">Woodshed'); nav.prepend(brand); nav.setAttribute('aria-orientation', 'vertical');
  nav.querySelectorAll('button').forEach(b => { const v = b.dataset.view; if (ICON[v]) b.insertAdjacentHTML('afterbegin', `<svg viewBox="0 0 24 24" aria-hidden="true"><path fill-rule="evenodd" d="${ICON[v]}"/></svg>`); else b.append(b.getAttribute('aria-label')); }); nav.querySelector('[data-view=notes]').classList.add('push');
  // two-pane screens: move the existing pieces into columns (their handlers move with them)
  const pane = (host, left, right, before, flow) => { const s = mk('div', 'split'), l = mk('div', 'col l' + (flow ? ' flow' : '')), r = mk('div', 'col r' + (flow ? ' flow' : '')); host.insertBefore(s, before || null); l.append(...left.filter(Boolean)); r.append(...right.filter(Boolean)); s.append(l, r); return s; };
  const kids = e => [...e.children], cut = (e, n) => { const k = kids(e), i = k.indexOf(n); return [k.slice(0, i + 1), k.slice(i + 1)]; };
  { const w = $('workout'), c = kids(w), focus = $('w-focus').closest('.card'), prog = $('w-kpis').closest('.card'), routine = $('w-blocks').closest('.card'); pane(w, [$('w-run'), routine, $('w-editor')], [focus, prog]); }
  { const e = $('ear'), d = [...e.querySelectorAll(':scope>details')]; d.forEach(x => x.open = true); pane(e, [e.querySelector('.estage'), $('ear-answers')], d, e.querySelector(':scope>.enote')); }
  { const p = $('player'), all = kids(p).slice(1), i = all.indexOf(p.querySelector('.speed')); pane(p, all.slice(0, i), all.slice(i), null, true); }
  for (const [id, last] of [['tp-drone', '.center'], ['tp-met', '.swing'], ['tp-prog', '.card:not(.rec)'], ['tp-tuner', '.center:not(.card)']]) { const t = $(id), n = t && t.querySelector(':scope>' + last); if (n) { const [a, b] = cut(t, n); pane(t, a, b, null, true); } }
  for (const k of ['bass', 'keys', 'gtr']) { const t = $('tp-' + k), n = t && $(k + '-gs'); if (n) { const [a, b] = cut(t, n); pane(t, a, b, null, true); } }
  { const t = $('tp-mix'); if (t) { const [a, b] = cut(t, $('bm-pl')); pane(t, a, b, null, true); } }
  { const t = $('tp-scales'), nk = $('s-neck'), k = kids(t), i = k.indexOf(nk); pane(t, [k[0]], k.slice(1, i), nk, true); }
  { const t = $('tp-fret'), nk = $('f-neck'), k = kids(t), c = t.querySelector(':scope>.card'), i = k.indexOf(c); pane(t, k.slice(i, k.indexOf(nk)), k.slice(0, i), nk).lastChild.classList.add('flow'); }
  // clips: button in the header, drop a video anywhere
  $('library').querySelector('.vhead').append($('addFile').closest('label')); const files = e => e.dataTransfer && [...e.dataTransfer.types].includes('Files'); let depth = 0;
  addEventListener('dragenter', e => { if (files(e)) { depth++; root().classList.add('dropping'); } }); addEventListener('dragleave', e => { if (files(e) && --depth <= 0) { depth = 0; root().classList.remove('dropping'); } }); addEventListener('dragover', e => { if (files(e)) e.preventDefault(); });
  addEventListener('drop', e => { if (!files(e)) return; e.preventDefault(); depth = 0; root().classList.remove('dropping'); const f = [...e.dataTransfer.files].find(x => /^video\//.test(x.type) || /\.(mp4|mov|m4v|webm|mkv)$/i.test(x.name)); if (!f) return; if (Woodshed.clipOpen() || Woodshed.view() !== 'practice') Woodshed.showView('practice'); const d = new DataTransfer(); d.items.add(f); $('addFile').files = d.files; $('addFile').dispatchEvent(new Event('change')); });
  // notepad
  $('notepad').append(Object.assign(mk('div', '', 'Pick a note on the left, or start a new one.'), { id: 'np-hold' })); $('np-list').querySelector('.vhead').append($('np-new'));
  const leave = () => { if (!$('np-edit').hidden) $('np-back').onclick(); }; $('np-new').addEventListener('click', leave, true); $('np-items').parentElement.addEventListener('click', e => { const b = e.target.closest('.np-item[data-id]'); if (!b) return; const id = b.dataset.id; leave(); setTimeout(() => $('np-items').querySelectorAll('.np-item').forEach(x => x.classList.toggle('open', x.dataset.id === id))); }, true);
  // settings: shortcuts
  const keys = (mk('div', 'card', `<h3>Keyboard</h3><dl class="keys">${MAC ? '<dt>⌘ 1 to 9</dt><dd>Switch screens</dd><dt>Option + 1 to 0</dt><dd>Step on pedal 1 to 10 (add Shift for its second switch)</dd><dt>⌘ D</dt><dd>Drums: play or stop (⇧⌘ D plays a fill)</dd><dt>⌘ E</dt><dd>Rotary speaker slow or fast</dd><dt>⌘ L</dt><dd>Loop: record, play, add a layer</dd><dt>⌘ .</dt><dd>Stop the loop (⇧⌘ L undoes a layer)</dd><dt>⌘ T</dt><dd>Tuner on or off</dd><dt>⇧⌘ R</dt><dd>Record your guitar, or stop</dd><dt>⌃⌘ F</dt><dd>Full screen</dd>' : '<dt>Ctrl + 1 to 9</dt><dd>Switch screens</dd><dt>Alt + 1 to 0</dt><dd>Step on pedal 1 to 10 (add Shift for its second switch)</dd><dt>F3</dt><dd>Drums: play or stop (Shift + F3 plays a fill)</dd><dt>F4</dt><dd>Rotary speaker slow or fast</dd><dt>F6</dt><dd>Loop: record, play, add a layer</dd><dt>F7</dt><dd>Stop the loop (Shift + F6 undoes a layer)</dd><dt>F8</dt><dd>Tuner on or off</dd><dt>F9</dt><dd>Record your guitar, or stop</dd><dt>F11</dt><dd>Full screen</dd>'}<dt>Space</dt><dd>Play or pause the open clip</dd><dt>← →</dt><dd>Move 1 second (with Shift, 5 seconds)</dd><dt>↑ ↓</dt><dd>Clip speed</dd><dt>A, B, L</dt><dd>Set loop start, set loop end, loop on or off</dd></dl>`)); { const c = [...$('settings').querySelectorAll(':scope>.card')]; pane($('settings'), [c[0], keys, c[3]], [c[1], c[2]]); }
  nav.querySelector('[data-view=practice]').addEventListener('click', () => { if (Woodshed.clipOpen() && Woodshed.view() === 'practice') $('back').onclick(); }, true);
  reword(main); new MutationObserver(m => m.forEach(x => { x.type === 'characterData' ? reword(x.target) : x.addedNodes.forEach(reword); })).observe(main, { childList: true, subtree: true, characterData: true });
  // shortcuts
  addEventListener('keydown', e => { const typing = e.target.closest && e.target.closest('input:not([type=range]):not([type=file]),textarea,select');
    if (e.key === 'F11') { e.preventDefault(); if (!e.repeat) send({ cmd: 'fullscreen' }); return; }
    if ((MAC ? e.metaKey : e.ctrlKey) && !e.altKey && !e.shiftKey && /^[0-9]$/.test(e.key)) { const b = [...nav.querySelectorAll('button')][(+e.key || 10) - 1]; if (b) { e.preventDefault(); b.click(); } return; }
    if (e.key === 'F8' || e.key === 'F9') { const b = document.getElementById(e.key === 'F8' ? 'rg-tn' : 'rg-rc'); if (b && !e.repeat) { e.preventDefault(); if (!b.disabled) b.click(); } return; }
    if (typing || e.ctrlKey || e.altKey || e.metaKey || $('player').hidden || !$('chordsheet').hidden || (e.target.closest && e.target.closest('.kn'))) return;
    const range = e.target.type === 'range', k = { ' ': 'play', ArrowLeft: e.shiftKey ? 'back5' : 'back1', ArrowRight: e.shiftKey ? 'fwd5' : 'fwd1', ArrowUp: 'faster', ArrowDown: 'slower', a: 'setA', b: 'setB', l: 'loopToggle' }[e.key.length === 1 ? e.key.toLowerCase() : e.key]; if (!k || (range && e.key.startsWith('Arrow'))) return; e.preventDefault(); if (e.key === ' ' && e.repeat) return; $(k).click(); }, true);
  addEventListener('keyup', e => { if (e.key === ' ' && !$('player').hidden && e.target.tagName === 'BUTTON') e.preventDefault(); }, true); // Space already played the clip; don't also press the focused button
  const theme = () => { const c = getComputedStyle(root()); send({ cmd: 'theme', bar: c.getPropertyValue('--surface').trim(), dark: c.colorScheme.includes('dark') }); }; theme(); new MutationObserver(theme).observe(root(), { attributes: true, attributeFilter: ['data-theme'] }); matchMedia('(prefers-color-scheme:dark)').addEventListener('change', theme);
  dispatchEvent(new Event('resize'));
}
document.readyState === 'loading' ? document.addEventListener('DOMContentLoaded', init) : init();
})();
