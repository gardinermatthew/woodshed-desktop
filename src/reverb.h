// Lantern: spring, plate and hall reverb, three of each. Included by pedals.h. Everything in process() is [audio].
#pragma once
namespace ws {
struct DLine { std::vector<float> b; int w = 0, n = 1; void setup(int max) { b.assign(max + 4, 0.f); n = max; w = 0; } void size(int k) { n = std::clamp(k, 1, (int)b.size() - 4); } void clear() { std::fill(b.begin(), b.end(), 0.f); w = 0; }
  inline float tap(int d) const { int i = w - d; if (i < 0) i += (int)b.size(); return b[i]; } inline float tapf(float d) const { int i = (int)d; float f = d - i; return tap(i) + (tap(i + 1) - tap(i)) * f; } inline float end() const { return tap(n); }
  inline void put(float x) { b[w] = x; if (++w >= (int)b.size()) w = 0; }
  inline float ap(float x, float g) { float d = end(), v = x - g * d; put(v); return d + g * v; } inline float apf(float x, float g, float len) { float d = tapf(len), v = x - g * d; put(v); return d + g * v; } };
struct Lfo { float s = 0, c = 1, k = 0; void set(double hz, double sr) { k = (float)(2 * std::sin(kPi * hz / sr)); } inline float run() { s += k * c; c -= k * s; return s; } };

// Real springs smear high notes later than low ones, which is the "boing". A long chain of stretched allpasses does the same.
struct SpringTank { static constexpr int S = 3, AP = 64, K = 8; float z[S][AP][K] = {}; int zi = 0, k = 5, cnt = 2, stages = 56; DLine d[S]; Pole lp[S], lp2[S]; Biquad hp; float a = .6f, len[S] = {}; Lfo l[S]; double sr;
  void setup(double s) { sr = s; for (auto& q : d) q.setup((int)(s * .11)); hp.hp(130, .7, s); }
  void pick(int v) { static const float ms[3][S] = {{33.1f, 41.7f, 0}, {37.9f, 48.3f, 0}, {43.3f, 56.9f, 71.3f}}; static const float cut[3] = {5200, 3300, 3900}; cnt = v == 2 ? 3 : 2; stages = v == 1 ? 44 : 60; a = v == 0 ? .64f : .58f; k = (int)std::lround(sr / (v == 1 ? 7600 : 9200)); k = std::clamp(k, 1, K);
    std::memset(z, 0, sizeof z); zi = 0; hp.clear(); for (int i = 0; i < S; i++) { d[i].clear(); len[i] = (float)(ms[v][i] * sr / 1000); lp[i].set(cut[v], sr); lp2[i].set(cut[v] * 1.5, sr); lp[i].z = lp2[i].z = 0; l[i].set(.7 + i * .43, sr); } }
  float run(float x, float t60, float mod) { float y = 0; x = hp.run(x); for (int s = 0; s < cnt; s++) { float back = d[s].tapf(len[s] * (1 + l[s].run() * mod * .006f)), g = std::pow(10.f, -3 * (len[s] / (float)sr + stages * k * .9f / (float)sr) / t60), v = lp2[s].lp(lp[s].lp(x - back * g));
      for (int i = 0; i < stages; i++) { float& m = z[s][i][zi]; float u = v - a * m; v = a * u + m; m = u; } d[s].put(v); y += s == 1 ? -v : v; } if (++zi >= k) zi = 0; return y; } };
// A studio plate: Jon Dattorro's published figure-eight tank
struct PlateTank { DLine in[4], ap[4], dl[4]; Pole bw, dm[2]; float sc = 1, L1 = 0, L2 = 0, df = .7f; Lfo l; double sr;
  void setup(double s) { sr = s; int m = (int)(s / 29761 * 1.25 * 4600); for (auto& q : in) q.setup(m / 8); for (auto& q : ap) q.setup(m); for (auto& q : dl) q.setup(m); }
  void pick(int v) { static const float size[3] = {.82f, 1.f, 1.18f}, band[3] = {11000, 7500, 4800}, damp[3] = {8500, 5200, 3000}; sc = (float)(sr / 29761 * size[v]); const int I[4] = {142, 107, 379, 277}, A[4] = {672, 1800, 908, 2656}, D[4] = {4453, 3720, 4217, 3163};
    for (int i = 0; i < 4; i++) { in[i].clear(); ap[i].clear(); dl[i].clear(); in[i].size((int)(I[i] * sc)); ap[i].size((int)(A[i] * sc)); dl[i].size((int)(D[i] * sc)); } bw.set(band[v], sr); bw.z = 0; for (auto& q : dm) { q.set(damp[v], sr); q.z = 0; } L1 = L2 = 0; df = v == 0 ? .72f : .68f; l.set(.9, sr); }
  float run(float x, float t60, float mod) { x = bw.lp(x); x = in[1].ap(in[0].ap(x, .75f), .75f); x = in[3].ap(in[2].ap(x, .625f), .625f); float g = std::pow(10.f, -3 * .19f * sc * 29761 / (float)sr / t60), q = l.run() * (2 + mod * 22) * sc, c = l.c * (2 + mod * 22) * sc;
    auto T = [&](DLine& d, int k) { return d.tap((int)(k * sc)); }; float a = ap[0].apf(x + g * L2, -df, ap[0].n - 26 * sc + q); float o1 = dl[0].end(); dl[0].put(a); o1 = dm[0].lp(o1) * g; o1 = ap[1].ap(o1, .5f); float e1 = dl[1].end(); dl[1].put(o1);
    float b = ap[2].apf(x + g * L1, -df, ap[2].n - 26 * sc + c); float o2 = dl[2].end(); dl[2].put(b); o2 = dm[1].lp(o2) * g; o2 = ap[3].ap(o2, .5f); float e2 = dl[3].end(); dl[3].put(o2); L1 = e1 * g; L2 = e2 * g;
    return T(dl[2], 266) + T(dl[2], 2974) - T(ap[3], 1913) + T(dl[3], 1996) - T(dl[0], 1990) - T(ap[1], 187) - T(dl[1], 1066); } };
// Halls: sixteen echo paths feeding each other. Bass and Treble change how long the lows and highs ring, not just their level.
struct HallTank { static constexpr int L = 16; DLine d[L], in[4]; Pole lo[L], hi[L]; float len[L], G[L][3] = {}, lt = -1, lb = -1, lr = -1; Lfo m[4]; double sr;
  void setup(double s) { sr = s; for (auto& q : d) q.setup((int)(s * .19)); for (auto& q : in) q.setup((int)(s * .05)); }
  void pick(int v) { static const float ms[L] = {41.3f, 45.1f, 49.7f, 53.9f, 58.3f, 62.9f, 67.1f, 71.9f, 76.3f, 82.1f, 87.7f, 93.1f, 99.7f, 106.3f, 113.9f, 121.7f}, size[3] = {.36f, .8f, 1.35f}, hc[3] = {4200, 3600, 3000}, di[4] = {4.7f, 7.3f, 12.1f, 17.9f};
    for (int i = 0; i < L; i++) { len[i] = (float)(ms[i] * size[v] * sr / 1000); d[i].clear(); lo[i].set(260, sr); hi[i].set(hc[v], sr); lo[i].z = hi[i].z = 0; } for (int i = 0; i < 4; i++) { in[i].clear(); in[i].size((int)(di[i] * (.5f + size[v]) * sr / 1000)); m[i].set(.31 + i * .17, sr); } lt = -1; }
  float run(float x, float t60, float bass, float treb, float mod) { if (t60 != lt || bass != lb || treb != lr) { lt = t60; lb = bass; lr = treb; for (int i = 0; i < L; i++) { float s = -3 * len[i] / (float)sr; G[i][0] = std::min(.9995f, std::pow(10.f, s / (t60 * std::pow(2.2f, (bass - 5) / 5)))); G[i][1] = std::pow(10.f, s / t60); G[i][2] = std::pow(10.f, s / (t60 * .42f * std::pow(2.6f, (treb - 5) / 5))); } }
    for (int i = 0; i < 4; i++) x = in[i].ap(x, .62f); float y[L], o = 0, w[4]; for (int i = 0; i < 4; i++) w[i] = m[i].run() * (1.5f + mod * 26);
    for (int i = 0; i < L; i++) { float r = i < 8 ? d[i].tapf(len[i] + (i & 1 ? w[i >> 1] : -w[i >> 1])) : d[i].tap((int)len[i]); o += (i * 7 & 8) ? -r : r; float h = hi[i].lp(r), l = lo[i].lp(h); y[i] = l * G[i][0] + (h - l) * G[i][1] + (r - h) * G[i][2]; }
    for (int s = 1; s < L; s <<= 1) for (int i = 0; i < L; i += s * 2) for (int j = i; j < i + s; j++) { float a = y[j], b = y[j + s]; y[j] = a + b; y[j + s] = a - b; } // every path into every other
    for (int i = 0; i < L; i++) d[i].put(y[i] * .25f + (i & 1 ? -x : x) * .35f); return o; } };

class Lantern { SpringTank sp; PlateTank pl; HallTank ha; DLine pre_; Biquad lo_, hi_; double sr_ = 48000; int cur_ = -1; float dk_ = 0, pd_ = 0, tb_ = -1, tt_ = -1, on_ = 0; bool stale_ = true;
public:
  void setup(double s) { sr_ = s; sp.setup(s); pl.setup(s); ha.setup(s); pre_.setup((int)(s * .26)); cur_ = -1; dk_ = 0; tb_ = -1; stale_ = true; }
  void rest() { stale_ = true; } // fully faded out: start clean next time
  void process(float* x, int n, const float* v) {
    int want = std::clamp((int)(v[7] + .5f), 0, 2) * 3 + std::clamp((int)(v[8] + .5f), 0, 2); if (stale_) { cur_ = -1; pre_.clear(); lo_.clear(); hi_.clear(); pd_ = 0; stale_ = false; }
    float d = v[1] / 10, m = v[3] / 10 * (float)kPi / 2, dry = std::cos(m), wet = std::sin(m), mod = v[6] / 10, pd = 1 + (float)(sr_ * .25 * std::pow(v[2] / 10, 2)); if (pd_ == 0) pd_ = pd;
    static const float t0[9] = {.6f, .6f, .9f, .5f, .6f, .7f, .25f, .6f, 1.2f}, rng[9] = {6, 6, 6, 12, 12, 12, 9, 10, 13}; // shortest decay, and how many times longer the longest is
    static const float lvl[9] = {0.692f, 0.822f, 0.851f, 0.624f, 0.692f, 0.832f, 0.417f, 0.653f, 0.912f}; float ds = (float)(1 / (.012 * sr_)), os = (float)(1 / (.006 * sr_)), t = 1, g = 1; auto tune = [&] { int c = std::max(cur_, 0); t = t0[c] * std::pow(rng[c], d); g = lvl[c] / std::sqrt(t); }; tune();
    if (v[4] != tb_ || v[5] != tt_ || cur_ < 0) { tb_ = v[4]; tt_ = v[5]; bool hall = want >= 6; lo_.shelf(220, hall ? 0 : (tb_ - 5) * 2.4, false, sr_); hi_.shelf(2600, hall ? (tt_ - 5) * .5 : (tt_ - 5) * 2.4, true, sr_); }
    for (int i = 0; i < n; i++) { if (cur_ != want) { dk_ -= ds; if (dk_ <= 0) { dk_ = 0; cur_ = want; if (cur_ < 3) sp.pick(cur_); else if (cur_ < 6) pl.pick(cur_ - 3); else ha.pick(cur_ - 6); tb_ = -1; tune(); } } else dk_ = std::min(1.f, dk_ + ds); // changing type dips, swaps, and comes back
      on_ = std::clamp(on_ + (v[0] > .5f ? os : -os), 0.f, 1.f); pre_.put(x[i] * on_); pd_ += (pd - pd_) * .0006f; float a = pre_.tapf(pd_), y = 0; if (cur_ >= 0) y = cur_ < 3 ? sp.run(a, t, mod) : cur_ < 6 ? pl.run(a, t, mod) : ha.run(a, t, tb_ < 0 ? v[4] : tb_, tt_, mod);
      x[i] = x[i] * dry + hi_.run(lo_.run(y)) * g * dk_ * wet; } }
};
} // namespace ws
