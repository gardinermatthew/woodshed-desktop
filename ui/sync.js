// Keeps the website's tools (Metronome, Changes, Scales, a recorded loop) in time with the drums. The drums run on the audio interface's clock and
// the tools on the browser's, so this compares the two all the time. The website has one clock for all its tools and follows the drums through window.__wsBand.
(() => {
  if (window.top !== window || !window.chrome || !window.chrome.webview || window.__wsPlugin) return;
  const send = o => window.chrome.webview.postMessage(JSON.stringify(o)), now = () => performance.now(), later = window.setTimeout.bind(window), clamp = (v, a, b) => Math.min(b, Math.max(a, v));
  let P = { nudge: 0 }; try { P = { ...P, ...JSON.parse(localStorage.getItem('woodshed-sync') || '{}') }; } catch (e) {} const keep = () => { try { localStorage.setItem('woodshed-sync', JSON.stringify(P)); } catch (e) {} };
  let D = null, S = null, ctx = null; // the drummer (filled in by drums.js), the website's side, and its audio clock

  // ---- three clocks: the engine's, the page's (performance.now) and the browser audio's ----
  const pings = []; let ask = 0, E = null; const ping = () => { const p = { id: ++ask, a: now() }; ping.p = p; send({ cmd: 'clock', id: p.id }); };
  const pong = m => { const p = ping.p; if (!p || p.id !== m.id) return; const b = now(); pings.push({ r: b - p.a, o: m.t - (p.a + b) / 2 }); if (pings.length > 24) pings.shift(); E = pings.reduce((x, y) => y.r < x.r ? y : x).o; if (ping.n > 0) { ping.n--; later(ping, 15); } };
  const map = { k: null, at: 0 }; function mapping() { // audio seconds minus page seconds, for the sound leaving the speakers right now
    const p = now(); if (map.k != null && p - map.at < 20) return map.k; let k = null; const o = ctx.getOutputTimestamp ? ctx.getOutputTimestamp() : null; if (o && o.contextTime > 0 && o.performanceTime > 0) k = o.contextTime - o.performanceTime / 1000; const g = ctx.currentTime - (ctx.outputLatency || ctx.baseLatency || 0) - p / 1000; if (k == null || Math.abs(k - g) > .4) k = g;
    map.at = p; map.k = map.k == null || Math.abs(k - map.k) > .03 ? k : map.k + (k - map.k) * .08; return map.k; }
  const B = { ok: false, t: 0, spq: .5, len: 4, n: -1, seen: 0, moved: 0, lat: .01 }; // the drums' bar: when it's heard (page time), seconds per quarter note, quarters in it
  function drums(d) { const c = d.ck; if (!d.on || !c || E == null) { if (!d.on) B.ok = false; return; } const p = now(); let t = c.t - E + c.lat * 1000 - c.q * c.spq * 1000; B.lat = c.lat;
    if (B.ok && Math.abs(c.spq - B.spq) < 1e-9 && B.len === c.len) { const x = B.t + (d.n - B.n) * B.len * B.spq * 1000, e = t - x; t = Math.abs(e) < 25 ? x + e * .12 : (B.moved = p, t); } else B.moved = p;
    Object.assign(B, { ok: true, t, spq: c.spq, len: c.len, n: d.n, seen: p }); }
  const live = () => B.ok && D && D.on() && now() - B.seen < 600;

  // ---- what the website asks for. It reads this as it loads, so it has to be here first ----
  window.__wsBand = { v: 2, pick: d => D && D.pick(d), dial: () => D ? D.dial() : { feel: 'main', sw: 0 }, site: s => { S = s; paint(); if (D && D.loaded()) S.tempo(D.bpm()); }, on: () => !!D && D.on(), name: () => D ? D.name() : 'Drums', groove: () => D && D.groove(), len: () => D ? D.len() : 4, tri: () => !!D && D.tri(),
    set: b => { if (D && D.loaded() && D.bpm() !== b) D.set(b); }, play: () => D && D.play(), stop: () => D && D.stop(), show: () => D && D.show(), phrase: () => D && D.phrase(),
    clock: c => { if (ctx !== c) { ctx = c; map.k = null; } return live() ? { t: (B.t + P.nudge) / 1000 + mapping(), len: B.len, spq: B.spq } : null; } };

  // ---- lining up by ear, on the website's band strip ----
  let row = null; function paint() { if (S) S.changed(); if (row) { row.hidden = !(D && D.on()); row.querySelector('i').textContent = (P.nudge > 0 ? '+' : P.nudge < 0 ? '−' : '') + Math.abs(P.nudge) + ' ms'; } }
  function init() { const band = document.getElementById('band'); if (!band) return;
    document.head.append(Object.assign(document.createElement('style'), { textContent: '#band .ear{display:flex;align-items:center;gap:8px;margin-top:8px;font-size:14px;color:var(--muted)}#band .ear[hidden]{display:none}#band .ear i{font-style:normal;min-width:52px;text-align:center;color:var(--ink);font-variant-numeric:tabular-nums}#band .ear .btn2{min-height:30px;padding:2px 11px;background:var(--bg)}#band{max-width:640px}' }));
    row = Object.assign(document.createElement('div'), { className: 'ear', hidden: true, innerHTML: '<span title="Only needed if the tools sound a touch early or late against the drums">Line up by ear</span><button class="btn2" data-n="-5" aria-label="Tools earlier">−</button><i></i><button class="btn2" data-n="5" aria-label="Tools later">+</button>' }); band.append(row);
    row.onclick = e => { const b = e.target.closest('button'); if (!b) return; P.nudge = clamp(P.nudge + +b.dataset.n, -150, 150); keep(); paint(); };
    window.setInterval(() => { if (D && D.on()) ping(); }, 1500); paint(); }
  window.chrome.webview.addEventListener('message', e => { let m; try { m = JSON.parse(e.data); } catch (x) { return; } if (m.ev === 'clock') pong(m); else if (m.ev === 'meter' && m.drums) drums(m.drums); });
  window.__wsSync = { drummer: d => { D = d; paint(); ping.n = 8; ping(); }, tempo: b => S && S.tempo(b), paint, form: () => S ? S.form() : 0, started: () => { ping.n = 10; ping(); },
    wait: () => { // drums starting while the tools play: how long until their next bar
      const t = S && ctx0() && S.next(); if (t == null || t === false) return 0; const L = S.barSec() * 1000; let w = (t - mapping()) * 1000 - B.lat * 1000 - P.nudge - now() - 6; while (w < 30) w += L; return w; }, info: () => ({ ...(S ? S.info() : {}), E, B: { ...B }, live: live() }) };
  function ctx0() { if (!ctx && window.Guitar) ctx = window.Guitar.ctx(); return ctx; }
  document.readyState === 'loading' ? document.addEventListener('DOMContentLoaded', init) : init();
})();
