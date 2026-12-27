// Woodshed pedals. Included by dsp.h (needs Biquad, Reverb and db2lin). Every process() here is [audio]: no locks, no allocation.
#pragma once
namespace ws {
enum Ped { PD_SQUEEZE, PD_QUACK, PD_BASEMENT, PD_VELCRO, PD_BANSHEE, PD_LONE, PD_DOUBLE, PD_WHIRL, PD_DAYDREAM, PD_NIGHTMARE, PD_LANTERN, PD_MOON, PD_COUNT };
constexpr int PD_SLOTS = 12, PD_ROW = 14, PD_END = 15; // slot 0 is the (first) footswitch
struct PedDef { const char* id; ParamInfo k[PD_SLOTS]; };
#define K10(id, d) {id, 0, 10, d}
#define NONE {"", 0, 1, 0}
inline const PedDef kPeds[PD_COUNT] = {
  {"squeeze",  {{"squeeze.on",0,1,0}, K10("squeeze.sustain",5), K10("squeeze.attack",4), K10("squeeze.blend",10), K10("squeeze.level",5), NONE,NONE,NONE,NONE,NONE,NONE,NONE}},
  {"quack",    {{"quack.on",0,1,0}, K10("quack.sense",5), K10("quack.peak",6), K10("quack.decay",4), K10("quack.level",5), {"quack.dir",0,1,0}, NONE,NONE,NONE,NONE,NONE,NONE}},
  {"basement", {{"basement.on",0,1,0}, K10("basement.dry",7), K10("basement.one",6), K10("basement.two",0), K10("basement.tone",4), NONE,NONE,NONE,NONE,NONE,NONE,NONE}},
  {"velcro",   {{"velcro.on",0,1,0}, K10("velcro.fuzz",7), K10("velcro.rip",2), K10("velcro.tone",5), K10("velcro.level",5), NONE,NONE,NONE,NONE,NONE,NONE,NONE}},
  {"banshee",  {{"banshee.on",0,1,0}, K10("banshee.fuzz",6), K10("banshee.octave",8), K10("banshee.tone",5), K10("banshee.level",5), NONE,NONE,NONE,NONE,NONE,NONE,NONE}},
  {"lone",     {{"lone.on",0,1,0}, K10("lone.drive",3), K10("lone.tone",5), K10("lone.level",6), NONE,NONE,NONE,NONE,NONE,NONE,NONE,NONE}},
  {"double",   {{"double.on",0,1,0}, K10("double.driveA",3), K10("double.levelA",5), K10("double.driveB",5), K10("double.levelB",5), K10("double.tone",6), {"double.on2",0,1,0}, NONE,NONE,NONE,NONE,NONE}},
  {"whirl",    {{"whirl.on",0,1,0}, K10("whirl.speed",4), K10("whirl.depth",7), K10("whirl.level",5), {"whirl.mode",0,1,0}, NONE,NONE,NONE,NONE,NONE,NONE,NONE}},
  {"daydream", {{"daydream.on",0,1,0}, K10("daydream.time",5), K10("daydream.modify",5), K10("daydream.length",5), K10("daydream.speed",7.5f), K10("daydream.clock",10), K10("daydream.mix",5), {"daydream.on2",0,1,0}, {"daydream.wet",0,2,0}, {"daydream.loop",0,2,0}, K10("daydream.grit",0), NONE}},
  {"nightmare",{{"nightmare.on",0,1,0}, K10("nightmare.time",5), K10("nightmare.modify",5), K10("nightmare.length",5), K10("nightmare.speed",6), K10("nightmare.clock",10), K10("nightmare.mix",5), {"nightmare.on2",0,1,0}, {"nightmare.wet",0,2,0}, {"nightmare.loop",0,2,0}, K10("nightmare.grit",3), NONE}},
  {"lantern",  {{"lantern.on",0,1,1}, K10("lantern.decay",4), K10("lantern.predelay",2), K10("lantern.mix",2.5f), K10("lantern.bass",5), K10("lantern.treble",5), K10("lantern.mod",2), {"lantern.type",0,2,1}, {"lantern.voice",0,2,1}, NONE,NONE,NONE}},
  {"moonreel", {{"moonreel.on",0,1,0}, {"moonreel.mode",0,11,5}, K10("moonreel.rate",4), K10("moonreel.repeats",4), K10("moonreel.echo",4.5f), K10("moonreel.reverb",4), K10("moonreel.bass",5), K10("moonreel.treble",5), K10("moonreel.age",3), NONE,NONE,NONE}},
};
#undef K10
#undef NONE
inline bool pedOn(int d, const float* v) { return v[0] > .5f || (d == PD_DOUBLE && v[6] > .5f) || ((d == PD_DAYDREAM || d == PD_NIGHTMARE) && v[7] > .5f); }
inline float knobLevel(float k) { return k * k / 25; } // 5 = same volume in and out, 10 = +12 dB

// Runs a distortion at 4x the sample rate. About a quarter millisecond of delay.
struct Over {
  static constexpr int OS = 4, T = 48; float h[T], u[T / OS * 2] = {0}, d[T * 2] = {0}; int ui = 0, di = 0;
  void setup() { double s = 0; for (int i = 0; i < T; i++) { double m = i - (T - 1) / 2.0, fc = .42 / OS; h[i] = (float)(std::sin(2 * kPi * fc * m) / (kPi * m) * (.42 - .5 * std::cos(2 * kPi * i / (T - 1)) + .08 * std::cos(4 * kPi * i / (T - 1)))); s += h[i]; } for (auto& q : h) q /= (float)s; std::memset(u, 0, sizeof u); std::memset(d, 0, sizeof d); }
  template <class F> inline float run(float in, F f) { constexpr int N = T / OS; ui = ui ? ui - 1 : N - 1; u[ui] = u[ui + N] = in;
    for (int k = 0; k < OS; k++) { float x = 0; for (int t = 0; t < N; t++) x += h[t * OS + k] * u[ui + t]; di = di ? di - 1 : T - 1; d[di] = d[di + T] = f(x * OS); }
    float y = 0; for (int t = 0; t < T; t++) y += h[t] * d[di + t]; return y; } };
inline float diode(float u, float k) { return k * std::asinh(u / k); } // diodes in an op-amp's feedback loop: unity when quiet, logarithmic when pushed

struct Squeeze { double sr; float g = 1; void setup(double s) { sr = s; g = 1; }
  void process(float* x, int n, const float* v) { float th = db2lin(-14 - 3.2f * v[1]), up = db2lin(1.55f * v[1]), at = (float)std::exp(-1 / ((.0008 + .004 * v[2]) * sr)), rl = (float)std::exp(-1 / (.18 * sr)), b = v[3] / 10, lv = knobLevel(v[4]);
    for (int i = 0; i < n; i++) { float a = std::fabs(x[i]), w = a > th ? std::pow(th / a, .8f) : 1; g = w < g ? w + (g - w) * at : w + (g - w) * rl; x[i] = (x[i] * g * up * b + x[i] * (1 - b)) * lv; } } };
struct Quack { double sr; float e = 0, lo = 0, bp = 0; void setup(double s) { sr = s; e = lo = bp = 0; }
  void process(float* x, int n, const float* v) { float s = std::pow(10.f, v[1] * .16f), q = 1 / (1 + v[2] * .7f), dc = (float)std::exp(-1 / ((.03 + .035 * v[3]) * sr)), at = (float)(1 - std::exp(-1 / (.004 * sr))), lv = knobLevel(v[4]) * .72f; bool down = v[5] > .5f;
    for (int i = 0; i < n; i++) { float a = std::fabs(x[i]); e = a > e ? e + (a - e) * at : e * dc; float m = std::tanh(e * s * 1.4f); if (down) m = 1 - m; float f = 2 * std::sin((float)kPi * 260 * std::pow(9.f, m) / (float)sr); lo += f * bp; float h = x[i] - lo - q * bp; bp += f * h; x[i] = (bp * .8f + lo * .45f) * lv; } } };
struct Basement { Biquad a, b, c, l1, l2; float f1 = 1, f2 = 1, pk = 0; bool hi = false; double sr; float tn = -1;
  void setup(double s) { sr = s; a.hp(55, .7, s); b.lp(170, .8, s); c.lp(230, .7, s); for (auto* q : {&a, &b, &c, &l1, &l2}) q->clear(); tn = -1; }
  void process(float* x, int n, const float* v) { if (v[4] != tn) { tn = v[4]; l1.lp(180 + tn * 90, .7, sr); l2.lp(140 + tn * 50, .7, sr); } float d = v[1] / 7, o = v[2] / 4, t = v[3] / 4, dc = (float)std::exp(-1 / (.05 * sr));
    for (int i = 0; i < n; i++) { float s = c.run(b.run(a.run(x[i]))); pk = std::max(std::fabs(s), pk * dc); if (!hi && s > pk * .25f && pk > 1e-4f) { hi = true; f1 = -f1; if (f1 > 0) f2 = -f2; } else if (hi && s < -pk * .25f) hi = false;
      x[i] = x[i] * d + l1.run(s * f1) * o * 2 + l2.run(s * f2 * f1) * t * 2; } } }; // flip-flops cut the string's pitch in half, then in half again
struct Velcro { Over o; MuffCircuit c; float e = 0; double sr; void setup(double s) { sr = s; o.setup(); c.setup(s * 4); e = 0; }
  void process(float* x, int n, const float* v) { float f = v[1] / 10, su = .002f * std::pow(200.f, f), rip = v[2] / 10, th = rip * rip * .035f, lv = knobLevel(v[4]) * db2lin(lerp3(v[1], -5.9f, -8.9f, -9.7f)), dc = (float)std::exp(-1 / (.012 * sr)); c.setTone(v[3] / 10);
    for (int i = 0; i < n; i++) { float a = x[i]; e = std::max(std::fabs(a), e * dc); float open = rip < .02f ? 1 : std::clamp((e - th) / (th * .6f + .0004f), 0.f, 1.f); // starved battery: quiet notes sputter shut
      x[i] = o.run(a * 1.6f, [&](float q) { return c.run(q, su, rip * .9f); }) * open * lv; } } };
struct Banshee { Over o; Pole h1, dc, dc2, t; double sr; void setup(double s) { sr = s; o.setup(); h1.set(160, s); dc.set(60, s * 4); dc2.set(30, s * 4); }
  void process(float* x, int n, const float* v) { float g = db2lin(14 + 2.6f * v[1]), w = v[2] / 10, g2 = 1.5f + v[1] * .45f, lv = knobLevel(v[4]) * db2lin(lerp3(v[1], -11.3f, -22.2f, -23.5f)); t.set(900 * std::pow(8.f, v[3] / 10), sr);
    for (int i = 0; i < n; i++) x[i] = t.lp(o.run(h1.hp(x[i]), [&](float q) { q = std::tanh(q * g); float r = dc.hp(std::fabs(q)) * 1.7f; return dc2.hp(std::tanh((r * w + q * (1 - w)) * g2)); })) * lv; } }; // folding the wave in half doubles its pitch
struct Lone { Over o; ScreamerCircuit c; void setup(double s) { o.setup(); c.setup(s * 4); }
  void process(float* x, int n, const float* v) { float d = v[1] / 10, lv = knobLevel(v[3]) * db2lin(lerp3(v[1], -12.3f, -13.9f, -14.4f)); d *= d; c.setTone(v[2] / 10); // the drive pot has an audio taper
    for (int i = 0; i < n; i++) x[i] = o.run(x[i] * 1.8f, [&](float q) { return c.run(q, d); }) * lv; } };
struct Double { Over o[2]; RoyalCircuit c[2]; Pole t; double sr; float w[2] = {0, 0}; void setup(double r) { sr = r; for (int i = 0; i < 2; i++) { o[i].setup(); c[i].setup(r * 4); w[i] = 0; } }
  void side(int k, float* x, int n, bool on, float d, float lv) { float to = on ? 1 : 0, st = (float)(1 / (.008 * sr)); if (!on && w[k] == 0) return; float m = knobLevel(lv) * db2lin(k ? lerp3(d, -17.5f, -19.2f, -20.1f) : lerp3(d, -17.5f, -20.7f, -22.9f)); c[k].setDrive(d / 10);
    for (int i = 0; i < n; i++) { w[k] = std::clamp(w[k] + (to > w[k] ? st : -st), 0.f, 1.f); float y = o[k].run(x[i] * (k ? .7f : .4f), [&](float q) { return -c[k].run(q, k == 1); }) * m; x[i] += (y - x[i]) * w[k]; } }
  void process(float* x, int n, const float* v) { side(0, x, n, v[0] > .5f, v[1], v[2]); side(1, x, n, v[6] > .5f, v[3], v[4]); t.set(1400 * std::pow(9.f, v[5] / 10), sr); for (int i = 0; i < n; i++) x[i] = t.lp(x[i]); } };
struct Whirl { double sr; float z[4] = {0}, ph = 0, lamp = 0; void setup(double s) { sr = s; for (auto& q : z) q = 0; ph = 0; lamp = .3f; }
  void process(float* x, int n, const float* v) { float sp = .35f * std::pow(24.f, v[1] / 10) / (float)sr, dp = v[2] / 10, lv = knobLevel(v[3]); bool vib = v[4] > .5f; const float C[4] = {15e-9f, 220e-9f, 470e-12f, 4.7e-9f}, up = (float)(1 - std::exp(-1 / (.012 * sr))), dn = (float)(1 - std::exp(-1 / (.045 * sr))); // the four mismatched capacitors that make a vibe throb instead of whoosh
    for (int i = 0; i < n; i++) { ph += sp; if (ph >= 1) ph -= 1; float s = .5f + .5f * std::sin(2 * (float)kPi * ph); s *= s; lamp += (s - lamp) * (s > lamp ? up : dn); float R = 4.7e3f + 220e3f * std::pow(.02f, lamp * dp + (1 - dp) * .45f), y = x[i]; // the bulb: quick to glow, slow to fade; its light drops the cells' resistance
      for (int k = 0; k < 4; k++) { float w = std::min(1 / (2 * R * C[k] * (float)sr), 3.f), a = (w - 1) / (w + 1), o = a * y + z[k]; z[k] = y - a * o; y = o; } x[i] = (vib ? y : (x[i] + y) * .72f) * lv; } } };

// Daydream (kind 0) and Nightmare (kind 1): a live ambience channel and a looper that's always listening, sharing one clock.
// The whole engine ticks at the clock's rate, so turning Clock down makes everything longer, lower and grainier together.
class Dream {
  static constexpr int N = 1 << 17, W = 1 << 16; int kind_ = 0; double sr_ = 48000; std::vector<float> b_, e_; int w_ = 0, ew_ = 0; Reverb rv_; Biquad aa_, out_; float ph_ = 0, y0_ = 0, y1_ = 0, lastC_ = -1; bool held_ = false;
  int end_ = 0, len_ = 0; float pos_ = 0, gp_ = 0, loopW_ = 0, wetW_ = 0; // looper
  float sp_ = 0, sStart_ = 0, sDir_ = 1; int slice_ = 0; float env_ = 0, slow_ = 0; int hold_ = 0; Biquad radio_; float st_ = 0, stT_ = .3f, drift_ = 0, tapeD_ = 0, lp_ = 0, sh_[2] = {0, 0}, flip_ = 1; int flipT_ = 0; uint32_t r_ = 0x1234567;
  float rnd() { r_ ^= r_ << 13; r_ ^= r_ >> 17; r_ ^= r_ << 5; return (r_ >> 8) * (1.f / 16777216.f); }
  static float at(const std::vector<float>& b, int mask, float p) { float f = std::floor(p); int i = (int)f; float t = p - f; return b[i & mask] * (1 - t) + b[(i + 1) & mask] * t; }
  float loopAt(float p) { while (p < 0) p += len_; while (p >= len_) p -= len_; float edge = std::min(p, len_ - p), fd = std::min(1.f, edge / std::min(240.f, len_ * .1f)); return at(b_, N - 1, (float)(end_ - len_ + N) + p) * fd; }
  static float win(float x) { return .5f - .5f * std::cos(2 * (float)kPi * x); }
  // moves through the recent past at another speed: pitch shifting, or a slippery echo when the window is long
  float shift(float& p, float ratio, float span) { p += (1 - ratio) / span; p -= std::floor(p); float q = p + .5f; q -= std::floor(q); return at(e_, W - 1, ew_ + W - 2 - p * span) * win(p) + at(e_, W - 1, ew_ + W - 2 - q * span) * win(q); }
  static float speed(float k) { static const float s[7] = {-2, -1, -.5f, .25f, .5f, 1, 2}; return s[std::clamp((int)(k * .7f), 0, 6)]; }
  float loop(const float* v) { int mode = (int)(v[9] + .5f); float k = v[4]; len_ = std::clamp((int)(1200 * std::pow(100.f, v[3] / 10)), 1200, N - 4096);
    bool hit = env_ > slow_ * 1.7f + .004f && hold_ <= 0; if (hit) hold_ = 3600;
    if (kind_ == 0) {
      if (mode == 0) { pos_ += speed(k); while (pos_ < 0) pos_ += len_; while (pos_ >= len_) pos_ -= len_; return loopAt(pos_); }               // tape: speed and direction
      if (mode == 1) { float rate = (k - 5) / 5, g = 4300; pos_ += rate; while (pos_ < 0) pos_ += len_; while (pos_ >= len_) pos_ -= len_; gp_ += 1 / g; if (gp_ >= 1) { gp_ -= 1; sStart_ = pos_; } if (gp_ >= .5f && gp_ - 1 / g < .5f) sp_ = pos_; // stretch: same pitch, any speed, even stopped
        float q = gp_ + .5f; if (q >= 1) q -= 1; return loopAt(sStart_ + gp_ * g) * win(gp_) + loopAt(sp_ + q * g) * win(q); }
      if (hit) pos_ = rnd() > .5f ? 0 : (float)(int)(rnd() * 4) * len_ / 4; pos_ += 1; if (pos_ >= len_) pos_ -= len_; return loopAt(pos_) * std::min(1.f, env_ * (4 + k * 6)); }                                                                              // touch: your picking restarts and swells it
    if (mode == 0) { int L = std::max(600, len_ / 8); sp_ += 1; if (sp_ >= L) { sp_ = 0; slice_ = (slice_ + 1) & 7; bool wild = rnd() < k / 10; int s = wild ? (int)(rnd() * 8) : slice_; float o = rnd(); sDir_ = wild ? (o < .3f ? -1.f : o < .5f ? 2.f : o < .62f ? .5f : 1.f) : 1; sStart_ = (float)s * L; flip_ = wild && rnd() < .15f ? 0.f : 1.f; } // shards
      float edge = std::min(sp_, L - sp_), f = std::min(1.f, edge / 90); return loopAt(sStart_ + (sDir_ < 0 ? L + sDir_ * sp_ : std::fmod(sDir_ * sp_, (float)L))) * f * flip_; }
    if (mode == 1) { if (hit && rnd() < k / 10) pos_ = rnd() * len_; pos_ += 1; if (pos_ >= len_) pos_ -= len_; lp_ += (std::min(1.f, env_ * 26) - lp_) * .004f; return loopAt(pos_) * lp_ * 1.3f; }                                                                                  // mask: the loop only speaks while you do
    if (rnd() < (.2f + k) * 3e-6f) stT_ = rnd(); st_ += (stT_ - st_) * .00012f; drift_ += (rnd() - .5f) * .002f; drift_ *= .9995f; float tune = st_ * 5 + drift_, d = tune - std::round(tune), sig = std::max(0.f, 1 - std::fabs(d) * 3.2f);                                       // static: drifting between stations made of your last phrases
    pos_ += 1; if (pos_ >= len_) pos_ -= len_; float a = at(b_, N - 1, end_ + N - 1 - len_ * .2f - std::round(tune) * 19000.f + std::fmod(pos_ + tune * 700, (float)len_) * .8f); return radio_.run(a * sig * 1.6f + (rnd() - .5f) * (.03f + .11f * (1 - sig)) * (.25f + 6 * std::min(slow_ + .03f, .2f))) * .5f; }
  float wet(float x, const float* v) { int mode = (int)(v[8] + .5f); float t = v[1], m = v[2], y = 0, l, r;
    if (kind_ == 0) {
      if (mode == 0) { e_[ew_] = x; float s = shift(sh_[0], 1 + (m > 5 ? (m - 5) * .0012f : 0), 2600) * std::min(1.f, m / 5); rv_.run(x * (1 - .5f * std::min(1.f, m / 5)) + s, 1 + t * 1.8f, l, r); return (l + r) * .55f; }                                                                         // haze
      if (mode == 1) { float d = 1500 * std::pow(38.f, t / 10); tapeD_ += ((tapeD_ == 0 ? d : d) - tapeD_) * (tapeD_ == 0 ? 1.f : .0004f); y = at(e_, W - 1, ew_ + W - tapeD_); lp_ += (y - lp_) * .5f; e_[ew_] = std::tanh(x + lp_ * m * .104f); return y; }                                   // echo
      e_[ew_] = x; return shift(sh_[0], speed(m), 2400 * std::pow(18.f, t / 10)); }                                                                                                                                                                                                               // slip
    if (mode == 0) { e_[ew_] = std::tanh(x + lp_ * .45f); float d = shift(sh_[0], .5f, 5200) * (m * .07f) + shift(sh_[1], 1 - .004f * m, 3100); rv_.run(x * .3f + d * .75f, 3 + t * 1.6f, l, r); y = l + r; lp_ += (y * (.2f + m * .05f) - lp_) * .35f; return std::tanh(y * 1.3f) * .55f; }                      // murk: reverb that sinks
    if (mode == 1) { float d = 2000 * std::pow(20.f, t / 10); tapeD_ += (d - tapeD_) * (tapeD_ == 0 ? 1.f : .0004f); if (--flipT_ <= 0) { flipT_ = (int)std::max(400.f, d); flip_ = rnd() < m / 10 ? (rnd() < .5f ? .5f : .3333f) : 1; } y = at(e_, W - 1, ew_ + W - tapeD_) * .5f + at(e_, W - 1, ew_ + W - tapeD_ * flip_) * .42f; lp_ += (y - lp_) * .3f; e_[ew_] = std::tanh((x + lp_ * .62f) * 1.2f); return y; } // relay
    e_[ew_] = x; if (--flipT_ <= 0) { flipT_ = (int)(1500 * std::pow(24.f, t / 10)); static const float iv[7] = {.5f, .6674f, .75f, 1.335f, 1.4983f, 2, -1}; int c = (int)(m * .65f); flip_ = iv[rnd() < .35f ? (int)(rnd() * 7) % 7 : std::min(c, 5)]; } return shift(sh_[0], flip_, 3300) * .8f + shift(sh_[1], flip_ < 0 ? 1.5f : flip_ * .5f, 4100) * .5f; } // flip: harmonies that change their mind
  float tick(float x, const float* v) { bool on = v[7] > .5f, wet1 = v[0] > .5f; float a = std::fabs(x); env_ = a > env_ ? env_ + (a - env_) * .08f : env_ * .99965f; slow_ += (env_ - slow_) * .0005f; if (hold_ > 0) hold_--;
    if (on && !held_) { held_ = true; end_ = w_; pos_ = gp_ = sp_ = 0; sStart_ = 0; slice_ = 0; } if (!on && loopW_ <= 0) held_ = false;
    if (!held_) { b_[w_] = x; w_ = (w_ + 1) & (N - 1); }                                                                     // always listening until you step on it
    loopW_ = std::clamp(loopW_ + (on ? .004f : -.002f), 0.f, 1.f); wetW_ = std::clamp(wetW_ + (wet1 ? .004f : -.0005f), 0.f, 1.f);
    float L = held_ ? loop(v) * loopW_ : 0, y = L * (1 - .45f * wetW_); if (wetW_ > 0) y += wet((wet1 ? x : 0) + L * .8f, v) * wetW_; else e_[ew_] = 0; ew_ = (ew_ + 1) & (W - 1); if (!std::isfinite(y)) y = 0; return y; }
public:
  void setup(double s, int kind) { kind_ = kind; sr_ = s; b_.assign(N, 0.f); e_.assign(W, 0.f); rv_.setup(s); w_ = ew_ = 0; held_ = false; loopW_ = wetW_ = 0; y0_ = y1_ = ph_ = lp_ = tapeD_ = env_ = slow_ = 0; lastC_ = -1; aa_.clear(); out_.clear(); radio_.peak(1500, .8, 14, s); radio_.clear(); r_ = 0x1234567 + kind; }
  void process(float* x, int n, const float* v) {
    static const float cl[11] = {.125f, .1667f, .1875f, .25f, .3333f, .375f, .5f, .5946f, .6667f, .75f, 1}; float c = cl[std::clamp((int)(v[5] + .5f), 0, 10)]; if (c != lastC_) { lastC_ = c; aa_.lp(c * sr_ * .42, .7, sr_); out_.lp(std::max(1400., c * sr_ * .45), .7, sr_); } // musical steps: octaves, fifths, fourths
    float m = v[6] / 10, dry = std::min(1.f, 2 * (1 - m)), wt = std::min(1.f, 2 * m) * 1.1f, g = v[10] / 10, dr = 1 + g * g * 22, mk = 1 / std::sqrt(dr), step = kind_ && g > .4f ? std::pow(2.f, 9 - (g - .4f) * 9) : 0;
    for (int i = 0; i < n; i++) { float a = c < 1 ? aa_.run(x[i]) : x[i]; ph_ += c; if (ph_ >= 1) { ph_ -= 1; y0_ = y1_; y1_ = tick(a, v); } float y = c < 1 ? out_.run(y0_ + (y1_ - y0_) * std::min(1.f, ph_)) : y1_; if (g > .01f) { y = std::tanh(y * dr) * mk; if (step > 0) y = std::round(y * step) / step; } x[i] = x[i] * dry + y * wt; }
  }
};

} // namespace ws
#include "reverb.h"
namespace ws {
class Board {
public:
  std::atomic<uint64_t> want; uint64_t live; // up to 15 four-bit entries, left to right; PD_ROW marks where the second row starts. Every pedal runs before the amp
  static uint64_t pack(const std::vector<int>& o) { uint64_t r = ~0ull; for (size_t i = 0; i < o.size() && i < 15; i++) r = (r & ~(15ull << (4 * i))) | ((uint64_t)o[i] << (4 * i)); return r; }
  Board() : want(pack({PD_VELCRO, PD_BANSHEE, PD_LONE, PD_DOUBLE, PD_ROW, PD_DAYDREAM, PD_LANTERN})), live(want) {}
  void setup(double s) { sr = s; sq.setup(s); qk.setup(s); ba.setup(s); ve.setup(s); bn.setup(s); lo.setup(s); db.setup(s); wh.setup(s); dd.setup(s, 0); nm.setup(s, 1); la.setup(s); mr.setup(s); live = want; for (auto& w : wet) w = 0; first = true; }
  // [audio] top row left to right, then the bottom row. 
  void run(float* x, int n, const std::atomic<float>* p, float* tmp) { float a = first ? 1.f : (float)(1 - std::exp(-n / (.015 * sr)));
    for (int i = 0; i < 15; i++) { int d = (int)(live >> (4 * i) & 15); if (d == PD_END) break; if (d >= PD_COUNT) continue;
      float* v = val[d]; for (int k = 0; k < PD_SLOTS; k++) { float t = p[d * PD_SLOTS + k]; const ParamInfo& q = kPeds[d].k[k]; bool stepped = (q.hi <= 2 && q.lo == 0) || q.hi == 11; v[k] = stepped ? t : v[k] + (t - v[k]) * a; }
      bool on = pedOn(d, v), dream = d == PD_DAYDREAM || d == PD_NIGHTMARE, tail = dream || d == PD_LANTERN || d == PD_MOON; if (!on && wet[d] <= 0 && !dream) continue;
      std::memcpy(tmp, x, sizeof(float) * n); one(d, tmp, n, v); float st = (float)(1 / ((!on && tail ? 2.5 : .008) * sr)); // loops and reverbs fade out; stompboxes just switch
      for (int j = 0; j < n; j++) { wet[d] = std::clamp(wet[d] + (on ? st : -st), 0.f, 1.f); x[j] += (tmp[j] - x[j]) * wet[d]; if (!std::isfinite(x[j])) x[j] = 0; } if (wet[d] <= 0) { if (d == PD_LANTERN) la.rest(); else if (d == PD_MOON) mr.rest(); } }
    first = false; }
  // [audio] true while something that rings on is switched on: then the gate belongs before the pedals, so it can't cut their tails
  bool rings(const std::atomic<float>* p) const { for (int i = 0; i < 15; i++) { int d = (int)(live >> (4 * i) & 15); if (d == PD_END) break; if (d < PD_DAYDREAM || d >= PD_COUNT) continue; if (p[d * PD_SLOTS] > .5f || (d < PD_LANTERN && p[d * PD_SLOTS + 7] > .5f) || wet[d] > 0) return true; } return false; }
private:
  double sr = 48000; bool first = true; float val[PD_COUNT][PD_SLOTS] = {}, wet[PD_COUNT] = {}; Squeeze sq; Quack qk; Basement ba; Velcro ve; Banshee bn; Lone lo; Double db; Whirl wh; Dream dd, nm; Lantern la; MoonReel mr;
  void one(int d, float* x, int n, const float* v) { switch (d) { case PD_SQUEEZE: sq.process(x, n, v); break; case PD_QUACK: qk.process(x, n, v); break; case PD_BASEMENT: ba.process(x, n, v); break; case PD_VELCRO: ve.process(x, n, v); break; case PD_BANSHEE: bn.process(x, n, v); break; case PD_LONE: lo.process(x, n, v); break; case PD_DOUBLE: db.process(x, n, v); break; case PD_WHIRL: wh.process(x, n, v); break; case PD_DAYDREAM: dd.process(x, n, v); break; case PD_NIGHTMARE: nm.process(x, n, v); break; case PD_LANTERN: la.process(x, n, v); break; case PD_MOON: mr.process(x, n, v); break; } }
};
} // namespace ws
