// Runs inside YouTube's and Instagram's own players, so Woodshed's speed and loop buttons can work them. It plays, pauses, moves and slows the video that's already there.
// It never downloads anything, and it leaves ads alone.
(() => {
const H = location.hostname, yt = /(^|\.)youtube(-nocookie)?\.com$/.test(H), ig = /(^|\.)instagram\.com$/.test(H); if (!(yt || ig) || window.__wsBridge) return;
const own = window.top === window, HOME = 'https://playwoodshed.app', host = own && window.chrome && window.chrome.webview; if (own ? !host : window.parent !== window.top || !/\/embed(\/|$)/.test(location.pathname)) return; window.__wsBridge = true;
const out = m => own ? host.postMessage(JSON.stringify(m)) : parent.postMessage({ wsv: m }, HOME), Q = s => document.querySelector(s);
let v = null, rate = 0, vol = 1, pitch = true, seekN = 0, started = false, t0 = Date.now(), gone = false, lastAd = false;
const ad = () => yt && !!Q('.ad-showing,.ad-interrupting');
const pick = () => { if (yt) return Q('video.html5-main-video') || Q('video'); let best = null, top = 0; for (const x of document.querySelectorAll('video')) { const r = x.getBoundingClientRect(), a = Math.max(0, Math.min(innerWidth, r.right) - Math.max(0, r.left)) * Math.max(0, Math.min(innerHeight, r.bottom) - Math.max(0, r.top)) * (x.paused ? 1 : 1.5); if (a > top) { top = a; best = x; } } return best; };
const title = () => { if (yt) { const e = Q('.ytp-title-link'), n = (e && e.textContent.trim()) || document.title.replace(/ - YouTube$/, '').trim(); return n === 'YouTube' ? '' : n; } const e = Q('.UsernameText') || Q('header a[href^="/"]') || [...document.querySelectorAll('a[href*="instagram.com/"]')].find(a => /^[\w.]{2,30}$/.test(a.textContent.trim())); return e && /^[\w.]{2,30}$/.test(e.textContent.trim()) ? 'Reel by @' + e.textContent.trim() : ''; };
const tell = x => { if (!v) return; const a = ad(); out({ t: a ? null : v.currentTime, dur: a || !isFinite(v.duration) ? 0 : v.duration, paused: v.paused, rate: v.playbackRate, ended: v.ended, ad: a, title: title(), ...x }); };
const tune = () => { if (!v || !started) return; if (ad()) { if (!lastAd && v.playbackRate !== 1) v.playbackRate = 1; lastAd = true; return; } lastAd = false; if (rate && Math.abs(v.playbackRate - rate) > .001) v.playbackRate = rate; if (v.preservesPitch !== pitch) v.preservesPitch = pitch; };
const onPlay = () => { started = true; tune(); tell(); }, onSeeked = () => { const n = seekN; seekN = 0; tell(n ? { sk: n } : {}); }, on = { play: onPlay, playing: onPlay, pause: () => tell(), ended: () => tell(), seeked: onSeeked, ratechange: tune, loadedmetadata: () => { tune(); tell(); } };
const find = () => { const n = pick(); if (n === v) return; if (v) for (const k in on) v.removeEventListener(k, on[k]); v = n; if (v) { for (const k in on) v.addEventListener(k, on[k]); if (!v.paused) started = true; v.volume = vol; tell(); } };
async function play() { if (!v) { const b = Q('.ytp-large-play-button,[aria-label="Play"]'); if (b) b.click(); return; } if (ig) v.muted = false; v.volume = vol;
  if (!started && ig && !own) { const b = Q('[aria-label="Control"]') || Q('[aria-label="Play"]'); if (b) { b.click(); await new Promise(r => setTimeout(r, 350)); } } // Instagram's own play button, so its overlay goes away
  if (v && v.paused) v.play().catch(e => { if (e && e.name === 'NotAllowedError') out({ blocked: true }); }); }
function take(m) { if (!m || typeof m !== 'object') return; find(); switch (m.c) {
  case 'play': play(); break; case 'pause': if (v && !ad()) v.pause(); break;
  case 'seek': if (!v || ad() || !isFinite(m.t) || !v.readyState) { out({ sk: m.n }); break; } seekN = m.n; v.currentTime = Math.max(0, m.t); break;
  case 'rate': rate = Math.min(2, Math.max(.25, +m.r || 1)); tune(); break; case 'vol': vol = Math.min(1, Math.max(0, +m.v || 0)); if (v) v.volume = vol; break; case 'pitch': pitch = !!m.on; tune(); break; case 'hello': gone = false; t0 = Date.now(); out({ here: true }); tell(); break; } }
if (own) host.addEventListener('message', e => { try { take(JSON.parse(e.data)); } catch (x) {} }); else addEventListener('message', e => { if (e.origin === HOME && e.source === parent && e.data && e.data.wsc) take(e.data.wsc); });
setInterval(() => { find(); tune(); tell(); if (!own && !gone && Date.now() - t0 > (v ? 1e9 : 7000)) { gone = true; out({ none: true }); } const er = yt && Q('.ytp-error'); if (er && !gone && er.getBoundingClientRect().height) { gone = true; out({ none: true, why: (er.innerText || '').trim().split('\n')[0].slice(0, 140) }); } }, 100);
addEventListener('keydown', e => { if (/^F([3-9]|11)$/.test(e.key) || ((e.ctrlKey || e.metaKey) && /^[1-8]$/.test(e.key))) { e.preventDefault(); out({ key: e.key, shift: e.shiftKey, ctrl: e.ctrlKey || e.metaKey }); } }, true); // Woodshed's shortcuts still work after you click in the video
const hi = () => { out({ here: true }); find(); }; document.readyState === 'loading' ? document.addEventListener('DOMContentLoaded', hi) : hi();
})();
