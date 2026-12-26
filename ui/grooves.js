// Every groove, fill and song shape the drummer knows. One string per drum, one character per step:
// X accent, x normal, o soft, g ghost note, . rest. The number of characters sets the step length.
(() => {
const V = { k: 0, s: 1, r: 2, h: 3, l: 4, o: 5, p: 6, d: 7, b: 8, c: 9, t1: 10, t2: 11, t3: 12, tb: 13, sh: 14, cb: 15, cl: 16, ch: 17, cg: 18, bh: 19, bg: 20, tr: 21, ck: 22, cc: 23 };
const G = []; let cat = ''; const g = (n, bpm, v, o = {}) => G.push({ id: n.toLowerCase().replace(/[^a-z0-9]+/g, '-'), n, cat, bpm, v, ts: [4, 4], sw: 0, ...o });
const BB = '....X.......X...', E8 = 'x.o.x.o.x.o.x.o.', S16 = 'xgogxgogxgogxgog', Q4 = 'x...x...x...x...', OFF = '..x...x...x...x.', P24 = '....x.......x...';
cat = 'Rock';
g('Straight rock', 112, { k: 'X.......X.X.....', s: BB, h: E8 }, { b: { k: 'X.....x.X.X.....' } });
g('Driving eighths', 138, { k: 'X.x...x.X.x.....', s: BB, h: 'x.x.x.x.x.x.x.x.' }, { b: { k: 'X.x...x.X.x...x.' } });
g('Four on the floor rock', 122, { k: 'X...X...X...X...', s: BB, h: E8 });
g('Classic riff rock', 96, { k: 'X..x....X.x.....', s: BB, l: 'x.o.x.o.x.o.x.o.' }, { b: { k: 'X..x..x...x..x..' } });
g('Big slow rock', 74, { k: 'X......xX.x.....', s: 'g...X..g....X..g', h: E8 }, { b: { k: 'X..x...x..xx....' } });
g('Half-time rock', 144, { k: 'X.....x...x.....', s: '........X.......', l: 'x...o...x...o...' }, { b: { k: 'X.....x...x...x.' } });
g('Arena stomp', 82, { k: 'X.X.....X.X.....', s: BB, cl: BB, t3: 'x.x.....x.x.....' });
g('Tom anthem', 104, { k: 'X...X...X...X...', s: BB, t3: 'x.oxx.o.x.oxx.o.', t2: '......x.......x.' });
g('Punk', 184, { k: 'X...X.X.X...X.X.', s: BB, h: 'x.x.x.x.x.x.x.x.' });
g('Surf', 164, { k: 'X.......X.......', s: '....X.x.....X...', d: E8, t3: 'o...o...o...o...' }, { b: { s: '....X.x.....X.x.' } });
g('Garage', 132, { k: 'X.....x.X.......', s: '....X..x....X...', l: 'x...x...x...x...', tb: P24 });
g('Double kick metal', 156, { k: 'xxxxxxxxxxxxxxxx', s: BB, d: Q4 });
g('Gallop', 148, { k: 'X.xxX.xxX.xxX.xx', s: BB, h: 'x.x.x.x.x.x.x.x.' });
cat = 'Pop and indie';
g('Pop beat', 116, { k: 'X.....x.X.......', s: BB, h: E8 }, { b: { k: 'X.....x.X.....x.' } });
g('Pop ballad', 72, { k: 'X......xX.......', s: BB, h: E8 }, { b: { k: 'X......xX.x.....' } });
g('Soft ballad', 66, { k: 'X.........x.....', r: BB, h: E8, sh: S16 });
g('Indie sixteens', 118, { k: 'X..x..x...x..x..', s: BB, h: 'xoxoxoxoxoxoxoxo' });
g('Dance rock', 126, { k: 'X...X...X...X...', s: BB, h: 'x...x...x...x...', l: OFF });
g('Synth pop', 108, { k: 'X.......X.......', s: BB, h: 'xoxoxoxoxoxoxoxo', cl: BB });
g('Rolling snare', 126, { k: 'X...X...X...X...', s: 'ooXoooXoooXoooXo', tb: P24 });
g('Acoustic singer', 92, { k: 'X.....x...x.....', r: BB, sh: 'x.o.x.o.x.o.x.o.' });
cat = 'Blues';
g('Texas shuffle', 126, { k: 'X..x..X..x..', s: 'g.gX.gg.gX.g', h: 'x.xx.xx.xx.x' }, { b: { s: 'g.gX.gg.gX.x' } });
g('Chicago shuffle', 112, { k: 'X....xX.....', s: '...X.....X..', h: 'x.ox.ox.ox.o' }, { b: { k: 'X....xX..x.x' } });
g('Slow blues 12/8', 58, { k: 'X....xX.....', s: '...X.....X..', h: 'xooxooxooxoo' }, { b: { k: 'X....xX.x..x' } });
g('Slow blues ride', 54, { k: 'X....oX....x', s: '...X.o...X..', d: 'xooxooxooxoo', p: '...x.....x..' });
g('Flat-tire shuffle', 100, { k: 'X..X..X..X..', s: '...X.g...X.g', h: '..x..x..x..x', p: 'x..x..x..x..' });
g('Half-time shuffle', 92, { k: 'X....x.........x........', s: '.g..g..g..g.X....g..g..g', h: 'x.xx.xx.xx.xx.xx.xx.xx.x' }, { b: { k: 'X....x............x..x..' } });
g('Boogie', 158, { k: 'X..X..X..X..', s: 'o.oX.oo.oX.o', d: 'x..x.xx..x.x' });
g('Blues rock straight', 104, { k: 'X..x....X.......', s: BB, h: E8 }, { b: { k: 'X..x....X.x..x..' } });
g('Rhumba blues', 118, { k: 'X.....x.X.....x.', r: '...x..x.....x...', t3: 'g..x..g.x...g...', t1: '..........x...x.', sh: 'x.o.x.o.x.o.x.o.' });
g('Minor blues', 88, { k: 'X....xX.....', r: '...X.....X..', d: 'x.ox.ox.ox.o', p: '...x.....x..' });
g('Jump blues', 164, { k: 'X..o..X..o..', s: '...X..g..X.g', d: 'x..x.xx..x.x', p: '...x.....x..' });
cat = 'Funk and soul';
g('Tight funk', 102, { k: 'X.x.......x..x..', s: '....X..g.g..X..g', h: 'x.x.x.x.x.x.x.x.' }, { b: { k: 'X.x....x..x..x..' } });
g('Late backbeat funk', 98, { k: 'X..x..x...x.....', s: '....X..g.g...X..', h: 'xoxoxoxoxoxoxoxo' });
g('Pocket soul', 90, { k: 'X......x..x.....', s: BB, h: 'xoxoxoxoxoxoxoxo' }, { b: { k: 'X......x..xx....' }, sw: 25 });
g('Soul stomp', 126, { k: 'X...X...X...X...', s: 'X...X...X...X...', h: E8, tb: OFF });
g('Ghost-note groove', 94, { k: 'X..x......x..x..', s: '.g..X.gg.gg.X.g.', h: 'x.x.x.x.x.x.x.x.' }, { b: { s: '.g..X.gg.gg.X.gg' } });
g('Second line', 98, { k: 'X..x..x...x...x.', s: 'x.gog.ogg.ogo.go', p: P24 }, { sw: 35 });
g('Go-go', 100, { k: 'X..x..x...x..x..', s: '....X.......X..g', h: 'x.xxx.xxx.xxx.xx', cb: 'x...x..x..x.x...', ch: '..x...xx..x...xx' }, { sw: 60 });
g('Disco', 118, { k: 'X...X...X...X...', s: BB, h: 'x...x...x...x...', o: OFF });
g('Disco funk sixteens', 114, { k: 'X...X...X...X..x', s: BB, h: 'xoxoxoxoxoxoxoxo', cl: BB, tb: 'gogogogogogogogo' });
g('Slow jam', 68, { k: 'X..x......x.....', s: BB, h: 'x.oox.oox.oox.oo' }, { b: { k: 'X..x......x...xx' }, sw: 20 });
g('Broken funk', 108, { k: 'X.x....x..x...x.', s: '....X..g.X.g....', h: 'x.x.x.x.x.x.x.x.' }, { b: { s: '....X..g.g..X..g' } });
cat = 'Trio and neo-soul';
g('Trio pocket', 92, { k: 'X......x.xx.....', s: '....X..g....X..g', h: 'x.ogx.ogx.ogx.og' }, { sw: 30, b: { k: 'X......x.xx..x..' } });
g('Neo-soul lean', 78, { k: 'X..x...x..x.....', s: '....X.g..g..X...', h: 'x.o.x.o.x.o.x.o.' }, { sw: 55, b: { k: 'X..x...x..x..x..' } });
g('Rim-click soul', 84, { k: 'X..x......x.....', r: '....X..x....X...', h: 'x.o.x.o.x.o.x.oo' }, { sw: 40 });
g('Slow twelve-eight trio', 62, { k: 'X....xX....x', s: '...X.....X..', d: 'xooxooxooxoo' }, { b: { k: 'X....xX.x..x' } });
g('Open-road trio', 120, { k: 'X.......X.x.....', s: '....X..g....X...', d: E8, p: P24 });
g('Lazy sixteens', 86, { k: 'X.....xx..x.....', r: '....X.......X..o', h: 'xogoxogoxogoxogo' }, { sw: 45 });
cat = 'Jazz';
g('Medium swing', 138, { k: 'g..g..g..g..', d: 'x..x.xx..x.x', p: '...x.....x..', s: '.....g......' }, { b: { s: '........g..o' } });
g('Up-tempo swing', 216, { k: 'g..g..g..g..', d: 'x..x.xx..x.x', p: '...x.....x..' }, { b: { s: '.....o..g...', k: 'g..g..g..g.o' } });
g('Jazz ballad', 62, { k: 'g.....g.....', d: 'x..x.ox..x.o', p: '...o.....o..', s: 'g..o..g..o..' });
g('Jazz waltz', 156, { k: 'x........', d: 'x..x.xx..', p: '...x.....', s: '........g' }, { ts: [3, 4], b: { s: '.....o...' } });
g('Slow walk', 104, { k: 'g..g..g..g..', d: 'x..x.xx..x.x', p: '...x.....x..', r: '.........x..' });
g('Bossa nova', 128, { k: 'o..oo..oo..oo..o', r: 'x..x..x...x..x..', h: 'xogoxogoxogoxogo' });
g('Fusion ride', 112, { k: 'X..x..x...x..x..', s: '....X..g.g..X.g.', d: 'x.xxx.xxx.xxx.xx', p: P24 });
cat = 'Country and folk';
g('Train beat', 112, { k: 'X...X...X...X...', s: 'ooXoooXoooXoooXo' }, { b: { s: 'ooXoooXoooXooXXo' } });
g('Two-step', 116, { k: 'X.......X.......', r: BB, h: E8 });
g('Country shuffle', 124, { k: 'X.....X.....', r: '...X.....X..', h: 'x.ox.ox.ox.o' });
g('Country rock', 120, { k: 'X......xX.......', s: BB, h: E8, tb: P24 });
g('Folk stomp', 100, { k: 'X...X...X...X...', cl: BB, tb: OFF });
g('Bluegrass drive', 138, { k: 'X...X...X...X...', s: '..x...x...x...x.', sh: S16 });
cat = 'Latin and world';
g('Samba', 104, { k: 'X..xX..xX..xX..x', r: 'x.x..x.x.x.xx.x.', h: 'xooxxooxxooxxoox', sh: 'xooxxooxxooxxoox' });
g('Cha-cha', 122, { k: 'X...........x...', cb: 'X...x...X...x...', r: '....X...........', t1: '............x.x.', ch: '....x.......x.x.', cg: 'o...............' });
g('Songo', 100, { k: '...x..x....x..x.', s: '....X..g.g..o..g', cb: 'x...x...x...x...', h: OFF });
g('Afro 12/8', 112, { k: 'X.....x..x..', cb: 'x.x.xx.x.x.x', r: '...x.....x..', cg: '....x.....xx' });
g('Afrobeat', 108, { k: 'X..x......x..x..', s: '....x..g.g..x.g.', h: 'x.xox.xox.xox.xo', sh: S16 });
g('Reggae one drop', 74, { k: '........X.......', r: '........X.......', h: 'x.o.x.o.x.o.x.oo' }, { sw: 45 });
g('Reggae rockers', 78, { k: 'X.......X.......', r: '........X.......', h: 'x.o.x.o.x.o.x.o.' }, { sw: 35 });
g('Steppers dub', 72, { k: 'X...X...X...X...', r: '........X.....x.', h: 'x.o.x.o.x.o.x.o.' }, { sw: 40 });
g('Ska', 152, { k: 'X.......X.......', s: BB, h: '..X...X...X...X.' });
g('Reggaeton', 94, { k: 'X...X...X...X...', s: '...x..X....x..X.' });
g('Congas and shaker', 96, { cg: 'o..ox.....xx....', ch: '..o...x.o....oxo', sh: S16, k: 'o.......o.......' });
cat = 'Hip-hop and electronic';
g('Boom bap', 90, { k: 'X..x....x.x.....', s: BB, h: 'x.x.x.x.x.x.x.x.' }, { sw: 50, b: { k: 'X..x....x.x..x..' } });
g('Dusty lo-fi', 76, { k: 'X.....xx..x.....', s: BB, h: 'x.o.x.o.x.oox.o.' }, { sw: 60 });
g('Trip-hop', 82, { k: 'X.....x...x.....', s: '....X..g....X...', h: 'x.o.x.oox.o.x.o.' }, { sw: 30, b: { k: 'X.x.......x..x..' } });
g('Trap', 70, { k: 'X.........x...x.....x...........', s: '................X...............', h: 'x.x.x.x.x.xxx.x.x.x.x.x.xxxxx.x.' });
g('House', 124, { k: 'X...X...X...X...', cl: BB, o: OFF, h: 'x.oxx.oxx.oxx.ox' });
g('Techno', 130, { k: 'X...X...X...X...', o: OFF, r: '...x..x...x..x..', cl: '............x...' });
g('Breakbeat', 128, { k: 'X.x.......x.....', s: '....X..o.o..X..o', h: 'x.x.x.x.x.x.x.x.' }, { b: { k: 'X.x.......xx....', s: '....X..o.o....X.' } });
g('Drum and bass', 172, { k: 'X.........x.....', s: BB, h: 'x.x.x.x.x.x.x.x.' }, { b: { k: 'X.x.......x.....' } });
g('Synthwave', 96, { k: 'X...X...X...X...', s: BB, h: 'xoxoxoxoxoxoxoxo', t2: '..............x.' });
cat = 'Odd time';
g('Waltz', 108, { k: 'X...........', s: '....x...x...', h: 'x.o.x.o.x.o.' }, { ts: [3, 4] });
g('Rock waltz', 126, { k: 'X.......x...', s: '....X.......', h: 'x.o.x.o.x.o.' }, { ts: [3, 4], b: { s: '....X.....x.' } });
g('6/8 ballad', 56, { k: 'X.....', s: '...X..', h: 'xooxoo' }, { ts: [2, 4], sig: '6/8', b: { k: 'X...xx' } });
g('6/8 rock', 72, { k: 'X...x.', s: '...X..', l: 'x.ox.o' }, { ts: [2, 4], sig: '6/8', b: { k: 'X.x.x.' } });
g('5/4 rock', 126, { k: 'X.......x.x.........', s: '....X.......X.......', h: 'x.o.x.o.x.o.x.o.x.o.' }, { ts: [5, 4], b: { s: '....X.......X.....x.' } });
g('5/4 swing', 164, { k: 'g.....g..g.....', d: 'x..x.xx..x..x..', p: '...x........x..', r: '.....x..x......' }, { ts: [5, 4] });
g('7/8 groove', 152, { k: 'X.....x.......', s: '....X.....X...', h: 'x.o.x.o.x.o.x.' }, { ts: [7, 8], b: { k: 'X.....x.....x.' } });
g('7/4 riff', 116, { k: 'X.......X.....x.........x...', s: '....X.......X.......X.......', h: 'x.o.x.o.x.o.x.o.x.o.x.o.x.o.' }, { ts: [7, 4] });
cat = 'Sparse and ambient';
g('Heartbeat', 60, { k: 'X..o............', r: '........o.......' });
g('Slow toms', 66, { k: 'X...............', t3: 'x.....o...x.....', t2: '......x.......o.' });
g('Shaker and kick', 84, { k: 'X.......x.......', sh: S16 });
g('Cymbal wash', 58, { c: 'g...............', d: 'o...g...o...g...', k: 'o.........o.....' });
g('Tambourine pulse', 92, { tb: 'o.g.x.g.o.g.x.g.', k: 'X.......X.......' });
cat = 'Just a click';
g('Click', 80, { ck: 'X...............', cc: '....x...x...x...' });
g('Click in eighths', 80, { ck: 'X...............', cc: '..o.x.o.x.o.x.o.' });
g('Click on 2 and 4', 100, { ck: '....X.......X...' });
g('Click triplets', 80, { ck: 'X...........', cc: '.ooxooxooxoo' });
g('Sticks', 90, { r: 'X...x...x...x...' });

// Fills, a beat at a time from the end of the bar. "a" for straight beats (4 steps), "t" for triplet beats (3 steps)
const F = [
  { id: 'snare', n: 'Snare', a: { s: 'x.x.x.x.xoxoXxXX' }, t: { s: 'x.xx.xxxxXXX' } },
  { id: 'round', n: 'Around the toms', a: { s: 'XxxxX...........', t1: '.....xxx........', t2: '........Xxxx....', t3: '............Xxxx', k: 'X...X...X...X...' }, t: { s: 'Xxx.........', t1: '...Xxx......', t2: '......Xxx...', t3: '.........Xxx', k: 'X..X..X..X..' } },
  { id: 'simple', n: 'Simple', a: { s: '....X...x.x.X.X.', k: 'X.......X...X.X.', h: 'x.x.x.x.........' }, t: { s: '...X..x..X.X', k: 'X.....X..X.X', h: 'x.xx.x......' } },
  { id: 'triplets', n: 'Snare and toms', a: { s: 'X..xX..xX.......', t1: '.xx..xx.........', t2: '.........xx.....', t3: '...........xXxXx', k: 'X...X...X...X.X.' }, t: { s: 'X..X..X.....', t1: '.xx.xx......', t2: '.......xx...', t3: '.........Xxx', k: 'X..X..X..X..' } },
  { id: 'kicks', n: 'With kicks', a: { s: 'X.x.X.x.X..xX.x.', t3: '.....x...xx..x.x', k: '...x..xx..x....x' }, t: { s: 'X..X..X..X..', t3: '.x..x..x..x.', k: '..x..x..x..x' } },
  { id: 'floor', n: 'Floor build', a: { t3: 'x.x.x.x.xxxxXXXX', s: '........x.x.XXXX', k: 'X...X...X...X...' }, t: { t3: 'x.xx.xxxxXXX', s: '......x.xXXX', k: 'X..X..X..X..' } },
  { id: 'flam', n: 'Accents', a: { s: 'X..X..X.X..X..X.', t3: 'x..x..x.x..x..x.', k: 'X.....X.......X.' }, t: { s: 'X.X.X.X.X.XX', t3: 'x.x.x.x.x.xx', k: 'X...X...X...' } },
  { id: 'stop', n: 'Drop out', a: { k: 'X...........X...', s: '................', h: 'x...............' }, t: { k: 'X........X..', h: 'x...........' } },
  { id: 'click', n: 'Rim roll', a: { r: 'x..xx..xx.xxXxXx' }, t: { r: 'x.xx.xxxxXxX' } },
  { id: 'open', n: 'Open hats', a: { o: 'x...x...x...x...', s: '....X...X...X.X.', k: 'X..x..x...x...x.' }, t: { o: 'x..x..x..x..', s: '...X..X..X.X', k: 'X....x..x..x' } }];

const FEEL = [['strip', 'Bare'], ['light', 'Light'], ['main', 'Main'], ['big', 'Big']], TIME = [['', 'As written'], ['h', 'Closed hats'], ['l', 'Loose hats'], ['o', 'Open hats'], ['d', 'Ride'], ['b', 'Ride bell'], ['c', 'Crash'], ['t3', 'Floor tom'], ['r', 'Rim'], ['-', 'None']];
const PERC = [['tb2', 'Tambourine 2 & 4'], ['tb8', 'Tambourine 8ths'], ['sh', 'Shaker'], ['cl', 'Claps'], ['cb', 'Cowbell'], ['cg', 'Congas'], ['bg', 'Bongos'], ['tr', 'Triangle'], ['ck', 'Click']];
const LV = { X: 1, x: .74, o: .5, g: .26 }, PPQ = 96, bars = q => q.ts[0] * PPQ * 4 / q.ts[1];
const steps = q => Math.max(...Object.values(q.v).map(s => s.length)), tri = q => { const st = bars(q) / steps(q); return (PPQ / st) % 3 === 0; };
let seed = 1; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
// o: {feel, time, sw, perc:[], n: bar number, crash, fill: beats, style, big: extra}
function bar(q, o = {}) {
  const T = bars(q), out = [], odd = o.n % 2 === 1, src = { ...q.v, ...(q.b && odd ? q.b : {}) }, feel = o.feel || 'main', N = steps(q), tr3 = tri(q);
  if (feel === 'big' && !o.time) { if (src.h && !src.o) { src.l = src.l || src.h; delete src.h; } }
  const add = (v, str, amp = 1) => { const st = T / str.length; for (let i = 0; i < str.length; i++) { const a = LV[str[i]]; if (a) out.push([Math.round(i * st), v, a * amp]); } };
  let time = o.time; const lead = ['h', 'l', 'd', 'o'].find(k => src[k] && k !== 'o') || (src.o ? 'o' : null);
  if (time && lead) { const p = src[lead]; delete src[lead]; if (lead !== 'o') delete src.o; if (time !== '-') { const every = N / (T / PPQ); src[time] = time === 'c' || time === 'b' ? [...p].map((c, i) => i % every === 0 ? 'x' : '.').join('') : time === 'o' ? [...p].map((c, i) => i % Math.max(1, every / 2) === 0 ? (c === '.' ? '.' : 'x') : '.').join('') : p; } }
  else if (time && time !== '-') src[time] = Array.from({ length: Math.round(T / (PPQ / 2)) }, (_, i) => i % 2 ? 'o' : 'x').join('');
  for (const k in src) { let v = V[k], amp = 1, s = src[k]; const isTime = 'hlod'.includes(k) || k === time;
    if (feel === 'strip') { if (k === 's' || k === 'r') { v = V.r; s = s.replace(/[gox]/g, '.'); } else if (!['k', 'h', 'd', 'l', 'ck', 'cc'].includes(k)) continue; if (isTime && !['ck', 'cc'].includes(k)) { v = V.h; amp = .55; s = [...s].map((c, i) => i % (N / (T / PPQ)) === 0 ? c : '.').join(''); } if (k === 'k') { amp = .7; s = s.replace(/[go]/g, '.'); } }
    if (feel === 'light') { if (k === 's') { s = s.replace(/g/g, '.'); v = q.cat === 'Jazz' ? v : V.r; } amp = isTime ? .72 : .78; if (k === 'l' && !time) v = V.h; if (k === 'c' && !time) amp = .5; }
    if (feel === 'big') { amp = 1.22; if (k === 'r' && q.cat !== 'Jazz' && q.cat !== 'Latin and world' && q.cat !== 'Just a click') v = V.s; }
    if (k === 'c' && time === 'c') amp *= .62; if (k === 't3' && time === 't3') amp *= .8;
    add(v, s, amp); }
  const B = Math.round(T / PPQ), per = (o.perc || []), rep = s => Array.from({ length: Math.ceil(T / PPQ) }, (_, i) => s[i % s.length]).join(''), wide = tr3 ? 3 : 4, cell = (a, b) => { const sub = tr3 ? b : a, L = Math.ceil(T / PPQ); for (let i = 0; i < L; i++) for (let k = 0; k < wide; k++) { const x = LV[sub[i % sub.length][k]]; if (x && (i + k / wide) * PPQ < T) out.push([Math.round((i + k / wide) * PPQ), cellV, x]); } }; let cellV = 0;
  for (const p of per) { if (p === 'tb2') { cellV = V.tb; cell(['....', 'X...'], ['...', 'X..']); } if (p === 'tb8') { cellV = V.tb; cell(['o.x.'], ['o.x']); } if (p === 'sh') { cellV = V.sh; cell(['xgog'], ['xgo']); } if (p === 'cl') { cellV = V.cl; cell(['....', 'X...'], ['...', 'X..']); } if (p === 'cb') { cellV = V.cb; cell(['x...'], ['x..']); }
    if (p === 'cg') { cellV = V.cg; cell(['o..o', 'x...', '..xx', '....'], ['o..', 'x..', '..x', '.x.']); cellV = V.ch; cell(['..g.', '..x.', 'o...', '.oxo'], ['..g', '..x', 'o..', '..x']); } if (p === 'bg') { cellV = V.bh; cell(['x.ox', '..x.'], ['x.o', '.x.']); cellV = V.bg; cell(['....', 'x...'], ['...', 'x..']); } if (p === 'tr') { cellV = V.tr; cell(['x.o.', 'o.x.'], ['x.o', 'o.x']); } if (p === 'ck') { cellV = V.cc; cell(['.   ', 'x...', 'x...', 'x...'], ['.  ', 'x..', 'x..', 'x..']); out.push([0, V.ck, 1]); } }
  if (o.fill) { const f = F.find(x => x.id === o.style) || F[Math.floor(rnd() * 7)], L = Math.min(o.fill, 4), beats = Math.min(L, Math.floor(T / PPQ)), from = T - beats * PPQ, keep = x => x[0] < from || x[1] >= V.tb; const kept = out.filter(keep); out.length = 0; out.push(...kept);
    const pat = tr3 ? f.t : f.a, n = tr3 ? 3 : 4, full = Object.values(pat)[0].length, st = PPQ / n, hush = feel === 'strip' ? .5 : feel === 'light' ? .72 : feel === 'big' ? 1.15 : 1; for (const k in pat) for (let i = full - beats * n; i < full; i++) { const a = LV[pat[k][i]]; if (a) out.push([Math.round(from + (i - (full - beats * n)) * st), feel === 'light' && k === 's' && beats < 2 ? V.r : V[k], a * hush * (.8 + .2 * (i / full))]); } }
  if (o.crash) { for (let i = out.length - 1; i >= 0; i--) if (out[i][0] === 0 && [3, 4, 5, 7].includes(out[i][1])) out.splice(i, 1); out.push([0, V.c, feel === 'light' ? .55 : .92]); if (!out.some(x => x[0] === 0 && x[1] === V.k)) out.push([0, V.k, .8]); }
  const sw = (o.sw === undefined || o.sw === null ? q.sw : o.sw) / 100; if (sw && !tr3) for (const h of out) { const e = h[0] % 48; if (e >= 12) h[0] += Math.round(e === 24 ? 8 * sw : e > 24 ? 4 * sw : 4 * sw); }
  const seen = new Map(); for (const h of out) { if (h[0] >= T) continue; const id = h[0] * 32 + h[1], w = seen.get(id); if (!w || w[2] < h[2]) seen.set(id, [h[0], h[1], Math.round(Math.min(1, h[2]) * 100) / 100]); }
  return { t: T, h: [...seen.values()].sort((a, b) => a[0] - b[0]) }; }
const SONGS = [
  ['Rock song', 116, [['Intro', 'straight-rock', 'light', 4], ['Verse', 'straight-rock', 'main', 8], ['Chorus', 'driving-eighths', 'big', 8], ['Verse', 'straight-rock', 'main', 8], ['Chorus', 'driving-eighths', 'big', 8], ['Bridge', 'half-time-rock', 'main', 8], ['Solo', 'straight-rock', 'big', 16], ['Chorus', 'driving-eighths', 'big', 8]]],
  ['Texas blues', 124, [['Intro', 'texas-shuffle', 'light', 4], ['Verse', 'texas-shuffle', 'main', 12], ['Verse', 'texas-shuffle', 'main', 12], ['Solo', 'texas-shuffle', 'big', 24], ['Break', 'chicago-shuffle', 'strip', 12], ['Verse', 'texas-shuffle', 'big', 12]]],
  ['Slow blues', 58, [['Intro', 'slow-blues-12-8', 'light', 4], ['Verse', 'slow-blues-12-8', 'light', 12], ['Verse', 'slow-blues-12-8', 'main', 12], ['Solo', 'slow-blues-ride', 'big', 12], ['Verse', 'slow-blues-12-8', 'light', 12]]],
  ['Trio jam', 90, [['Intro', 'rim-click-soul', 'light', 4], ['Verse', 'trio-pocket', 'main', 8], ['Chorus', 'trio-pocket', 'big', 8], ['Verse', 'trio-pocket', 'main', 8], ['Chorus', 'trio-pocket', 'big', 8], ['Solo', 'open-road-trio', 'big', 16], ['Outro', 'rim-click-soul', 'light', 8]]],
  ['Pop ballad', 72, [['Intro', 'soft-ballad', 'strip', 4], ['Verse', 'soft-ballad', 'light', 8], ['Chorus', 'pop-ballad', 'main', 8], ['Verse', 'soft-ballad', 'light', 8], ['Chorus', 'pop-ballad', 'big', 8], ['Bridge', 'slow-toms', 'main', 8], ['Chorus', 'pop-ballad', 'big', 8]]],
  ['Jazz standard', 138, [['Intro', 'medium-swing', 'light', 4], ['A', 'medium-swing', 'light', 8], ['A', 'medium-swing', 'light', 8], ['B', 'medium-swing', 'main', 8], ['A', 'medium-swing', 'light', 8], ['Solos', 'medium-swing', 'main', 32]]],
  ['Ambient build', 60, [['Start', 'cymbal-wash', 'light', 8], ['Add', 'heartbeat', 'main', 8], ['Grow', 'slow-toms', 'main', 8], ['Full', 'big-slow-rock', 'big', 16], ['Fall', 'heartbeat', 'light', 8]]]];
window.__wsGrooves = { V, G, F, FEEL, TIME, PERC, SONGS, bar, bars, steps, tri, PPQ, LV };
})();
