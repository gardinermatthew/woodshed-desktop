// Woodshed Vocal: a tube preamp, opto compressor and four-band EQ in one strip. Our own model, built from the published figures of the
// Avalon VT-737sp (ranges, corner frequencies, bandwidths, distortion, headroom, signal order). It was not measured from a real unit.
#pragma once
#include "dsp.h"
#include "json.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <vector>

namespace ws {
enum C { C_IN, C_GAIN, C_HIGH, C_PHASE, C_HPF_ON, C_HPF, C_COMP, C_THR, C_RATIO, C_ATT, C_REL, C_PRE, C_SC, C_EQ, C_BASS_F, C_BASS, C_LM_F, C_LM_X, C_LM_Q, C_LM, C_HM_F, C_HM_X, C_HM_Q, C_HM, C_TREB_F, C_TREB, C_OUT, C_LINK, C_COUNT };
enum CKind { K_SWITCH, K_LIST, K_DB, K_HZ, K_MS, K_RATIO };
struct ChanInfo { const char *id, *name; float lo, hi, def; CKind kind; bool log; const char* list; };
inline constexpr ChanInfo kChan[C_COUNT] = {
  {"input", "Input", 0, 2, 0, K_LIST, false, "Line,Mic,Instrument"}, {"gain", "Gain", -28, 28, 0, K_DB, false, ""}, {"high", "High Gain", 0, 1, 0, K_SWITCH, false, ""}, {"phase", "Phase Flip", 0, 1, 0, K_SWITCH, false, ""},
  {"hpfOn", "Low Cut On", 0, 1, 0, K_SWITCH, false, ""}, {"hpf", "Low Cut", 30, 140, 80, K_HZ, true, ""},
  {"comp", "Compressor On", 0, 1, 0, K_SWITCH, false, ""}, {"thr", "Threshold", -30, 20, 0, K_DB, false, ""}, {"ratio", "Ratio", 1, 20, 3, K_RATIO, true, ""}, {"att", "Attack", 2, 200, 15, K_MS, true, ""}, {"rel", "Release", 100, 5000, 250, K_MS, true, ""}, {"pre", "EQ Before Compressor", 0, 1, 0, K_SWITCH, false, ""}, {"sc", "Mids To Sidechain", 0, 1, 0, K_SWITCH, false, ""},
  {"eq", "EQ On", 0, 1, 1, K_SWITCH, false, ""}, {"bassF", "Bass Frequency", 0, 3, 2, K_LIST, false, "15 Hz,30 Hz,60 Hz,150 Hz"}, {"bass", "Bass", -24, 24, 0, K_DB, false, ""},
  {"lmF", "Low Mid Frequency", 30, 450, 250, K_HZ, true, ""}, {"lmX", "Low Mid x10", 0, 1, 0, K_SWITCH, false, ""}, {"lmQ", "Low Mid Narrow", 0, 1, 0, K_SWITCH, false, ""}, {"lm", "Low Mid", -16, 16, 0, K_DB, false, ""},
  {"hmF", "High Mid Frequency", 200, 2800, 500, K_HZ, true, ""}, {"hmX", "High Mid x10", 0, 1, 1, K_SWITCH, false, ""}, {"hmQ", "High Mid Narrow", 0, 1, 0, K_SWITCH, false, ""}, {"hm", "High Mid", -16, 16, 0, K_DB, false, ""},
  {"trebF", "Treble Frequency", 0, 3, 1, K_LIST, false, "10 kHz,15 kHz,20 kHz,32 kHz"}, {"treb", "Treble", -20, 20, 0, K_DB, false, ""}, {"out", "Output", -45, 10, 0, K_DB, false, ""}, {"link", "Stereo Link", 0, 1, 1, K_SWITCH, false, ""}};
struct ChanPreset { const char* name; std::vector<std::pair<C, float>> v; }; // everything not listed goes to its default
inline const std::vector<ChanPreset>& chanPresets() { static const std::vector<ChanPreset> p = {
  {"Everything flat", {}},
  {"Smooth Lead Vocal", {{C_IN, 1}, {C_GAIN, 4}, {C_HPF_ON, 1}, {C_HPF, 80}, {C_COMP, 1}, {C_THR, 2}, {C_RATIO, 3}, {C_ATT, 18}, {C_REL, 260}, {C_LM_F, 280}, {C_LM, -2}, {C_HM_F, 420}, {C_HM, 1.5}, {C_TREB_F, 2}, {C_TREB, 4}, {C_OUT, -1}}},
  {"Up-Front Rap Vocal", {{C_IN, 1}, {C_GAIN, 7}, {C_HPF_ON, 1}, {C_HPF, 95}, {C_COMP, 1}, {C_THR, 4}, {C_RATIO, 6}, {C_ATT, 5}, {C_REL, 140}, {C_LM_F, 330}, {C_LM, -3}, {C_HM_F, 380}, {C_HM, 2.5}, {C_TREB_F, 1}, {C_TREB, 4}, {C_OUT, 0}}},
  {"Airy Pop Vocal", {{C_GAIN, 2}, {C_HPF_ON, 1}, {C_HPF, 110}, {C_COMP, 1}, {C_THR, 1}, {C_RATIO, 4}, {C_ATT, 10}, {C_REL, 180}, {C_LM_F, 350}, {C_LM, -3}, {C_TREB_F, 3}, {C_TREB, 11}, {C_OUT, 1}}},
  {"Warm Voice-Over", {{C_IN, 1}, {C_GAIN, 6}, {C_HPF_ON, 1}, {C_HPF, 50}, {C_COMP, 1}, {C_THR, 3}, {C_RATIO, 4}, {C_ATT, 12}, {C_REL, 400}, {C_BASS_F, 3}, {C_BASS, 3}, {C_LM_F, 400}, {C_LM, -2.5}, {C_TREB_F, 0}, {C_TREB, 1.5}, {C_OUT, 0}}},
  {"Tame the S's", {{C_COMP, 1}, {C_SC, 1}, {C_THR, 2}, {C_RATIO, 5}, {C_ATT, 2}, {C_REL, 100}, {C_LM_F, 200}, {C_LM, -10}, {C_HM_F, 700}, {C_HM, 14}, {C_HM_Q, 1}}},
  {"Acoustic Guitar", {{C_GAIN, 2}, {C_HPF_ON, 1}, {C_HPF, 75}, {C_COMP, 1}, {C_THR, 2}, {C_RATIO, 2.5f}, {C_ATT, 35}, {C_REL, 300}, {C_LM_F, 220}, {C_LM, -3}, {C_TREB_F, 1}, {C_TREB, 3}}},
  {"Bass DI", {{C_IN, 2}, {C_GAIN, 8}, {C_COMP, 1}, {C_THR, 4}, {C_RATIO, 4}, {C_ATT, 40}, {C_REL, 350}, {C_BASS_F, 2}, {C_BASS, 4}, {C_LM_F, 300}, {C_LM, -2}, {C_HM_F, 1200}, {C_HM_X, 0}, {C_HM, 3}, {C_OUT, -1}}},
}; return p; }

inline nlohmann::json chanInfo() { nlohmann::json l = nlohmann::json::array(), n = l; for (auto& q : kChan) l.push_back({{"id", q.id}, {"name", q.name}, {"lo", q.lo}, {"hi", q.hi}, {"def", q.def}, {"kind", (int)q.kind}, {"log", q.log}, {"list", q.list}}); for (auto& q : chanPresets()) n.push_back(q.name); return {{"ev", "info"}, {"list", l}, {"presets", n}}; } // for the panel

class Channel {
public:
  std::atomic<float> p[C_COUNT]; std::atomic<float> vuOut{-60}, gr{0}, peak{0}; // meters: dB on the VU scale (0 VU = +4 dBu = -18 dBFS), gain reduction in dB
  Channel() { for (int i = 0; i < C_COUNT; i++) p[i] = kChan[i].def; }
  int latency() const { return lat_; } void wipe() { wipe_ = true; } // forget what's still ringing, at the start of the next block
  void prepare(double sr) {
    sr_ = sr; os_ = sr < 60000 ? 4 : sr < 120000 ? 2 : 1; fs_ = sr * os_; lat_ = 0; taps_.clear();
    if (os_ > 1) { int n = 40 * os_ + 1; taps_.resize(n); double fc = std::min(.5, (20000 + sr - 20000) / 2 / sr) / os_, sum = 0; auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 40; k++) { t *= x / 2 / k; s += t * t; } return s; }; // linear phase, flat to 20 kHz
      for (int i = 0; i < n; i++) { double x = i - (n - 1) / 2., w = 2 * x / (n - 1), h = x == 0 ? 2 * fc : sin(2 * kPi * fc * x) / (kPi * x); taps_[i] = (float)(h * i0(8 * sqrt(std::max(0., 1 - w * w))) / i0(8)); sum += taps_[i]; } for (auto& t : taps_) t /= (float)sum; lat_ = 40; }
    for (auto& c : ch_) { c = {}; c.up.assign(82, 0.f); c.down.assign(2 * std::max<size_t>(1, taps_.size()), 0.f); } for (int i = 0; i < C_COUNT; i++) s_[i] = goal(i); order_ = p[C_PRE] > .5f; fade_ = 1; env_[0] = env_[1] = {}; g_[0] = g_[1] = 1; meterOut_ = 0; first_ = true; tune(); }
  // up to two channels, in place is fine
  void process(const float* const* in, float* const* out, int nch, int n) { FlushTiny ft; nch = std::min(nch, 2); if (wipe_.exchange(false)) { for (auto& c : ch_) { std::fill(c.up.begin(), c.up.end(), 0.f); std::fill(c.down.begin(), c.down.end(), 0.f); for (One* o : {&c.hpf, &c.bass, &c.treb, &c.dcA, &c.dcB, &c.core}) o->z = 0; for (Biquad* q : {&c.lm, &c.hm, &c.slm, &c.shm}) q->clear(); } env_[0] = env_[1] = {}; g_[0] = g_[1] = 1; } for (int at = 0; at < n; at += kChunk) { int m = std::min(kChunk, n - at); step(m); for (int c = 0; c < nch; c++) up(ch_[c], in[c] + at, x_[c], m); run(nch, m * os_); for (int c = 0; c < nch; c++) down(ch_[c], x_[c], out[c] + at, m); meters(out, at, nch, m); } }
private:
  static constexpr int kChunk = 8; static constexpr float kRail = 3.2f /* each stage; the chain together tops out around +30 dBu */, kU = 22 /* dBu at 0 dBFS */;
  struct One { double b0 = 1, b1 = 0, a1 = 0, z = 0; inline float run(float x) { double y = b0 * x + z; z = b1 * x - a1 * y; return (float)y; } void set(double B0, double B1, double A0, double A1) { b0 = B0 / A0; b1 = B1 / A0; a1 = A1 / A0; } // the coefficient change keeps the memory: knobs turn quietly
    void hp(double f, double sr) { double K = tan(kPi * f / sr); set(1, -1, 1 + K, K - 1); } void low(double f, double db, double sr) { double K = tan(kPi * f / sr), r = pow(10, db / 40); set(1 + K * r, K * r - 1, 1 + K / r, K / r - 1); } void high(double f, double db, double sr) { double K = tan(kPi * std::min(f, sr * .45) / sr), r = pow(10, db / 40), G = r * r; set(G + K * r, K * r - G, 1 + K * r, K * r - 1); } };
  struct Env { float hold = 0, fast = 0, slow = 0; }; struct Strip { std::vector<float> up, down; int ui = 0, di = 0; One hpf, bass, treb, dcA, dcB, core; Biquad lm, hm, slm, shm; float in = 0; };
  std::atomic<bool> wipe_{false}; Strip ch_[2]; std::vector<float> taps_; float x_[2][kChunk * 4]; double sr_ = 48000, fs_ = 192000; int os_ = 4, lat_ = 0; float s_[C_COUNT] = {}; bool order_ = false, first_ = true; float fade_ = 1; Env env_[2]; float g_[2] = {1, 1}; double meterOut_ = 0; float pre_ = 1, post_ = 1, cut_ = 0, mic_ = 0;
  float goal(int i) const { static constexpr float bf[] = {15, 30, 60, 150}, tf[] = {10000, 15000, 20000, 32000}; float v = p[i]; auto on = [&](int k) { return p[k] > .5f; };
    switch (i) { case C_BASS_F: return log2f(bf[std::clamp((int)lroundf(v), 0, 3)]); case C_TREB_F: return log2f(tf[std::clamp((int)lroundf(v), 0, 3)]); case C_HPF: return log2f(v); case C_LM_F: return log2f(v * (on(C_LM_X) ? 10 : 1)); case C_HM_F: return log2f(v * (on(C_HM_X) ? 10 : 1));
      case C_LM_Q: case C_HM_Q: return v > .5f ? .85f : .2f; case C_PHASE: return v > .5f ? -1.f : 1.f; case C_GAIN: return v + (on(C_HIGH) ? lroundf(p[C_IN]) == 0 ? 8 : 18 : 0); // as published: more push for a mic or instrument than for a line input
      case C_IN: return lroundf(v) == 1 ? 1.f : 0.f; default: return v; } }
  void tune() { auto f = [&](int i) { return exp2(s_[i]); }; float e = s_[C_EQ], m = e * (1 - s_[C_SC]); for (auto& c : ch_) { c.hpf.hp(f(C_HPF), fs_); c.bass.low(f(C_BASS_F), s_[C_BASS] * e, fs_); c.treb.high(f(C_TREB_F), s_[C_TREB] * e, fs_); c.lm.peak(f(C_LM_F), s_[C_LM_Q], s_[C_LM] * m, fs_); c.hm.peak(f(C_HM_F), s_[C_HM_Q], s_[C_HM] * m, fs_);
      c.slm.peak(f(C_LM_F), s_[C_LM_Q], s_[C_LM] * s_[C_SC], fs_); c.shm.peak(f(C_HM_F), s_[C_HM_Q], s_[C_HM] * s_[C_SC], fs_); if (first_) { c.dcA.hp(4, fs_); c.dcB.hp(3, fs_); c.core.hp(45, fs_); } } first_ = false; }
  void step(int m) { bool moved = false; float k = 1 - expf(-m / (float)(.012 * sr_)); for (int i = 0; i < C_COUNT; i++) { float t = goal(i), d = t - s_[i]; if (d == 0) continue; s_[i] = std::fabs(d) < 1e-4f * (1 + std::fabs(t)) ? t : s_[i] + d * k; moved |= i >= C_HPF; } if (moved) tune(); // knobs glide over about 12 ms
    bool want = p[C_PRE] > .5f; float d = m / (float)(.004 * sr_); if (want != order_) { fade_ -= d; if (fade_ <= 0) { fade_ = 0; order_ = want; } } else if (fade_ < 1) fade_ = std::min(1.f, fade_ + d); } // swapping the order dips for a moment instead of clicking
  void up(Strip& c, const float* in, float* o, int m) { if (os_ == 1) { for (int i = 0; i < m; i++) o[i] = in[i]; return; } for (int i = 0; i < m; i++) { c.ui = c.ui ? c.ui - 1 : 40; c.up[c.ui] = c.up[c.ui + 41] = in[i]; const float* h = &c.up[c.ui]; for (int k = 0; k < os_; k++) { float y = 0; for (int j = 0, t = k; t < (int)taps_.size(); j++, t += os_) y += h[j] * taps_[t]; *o++ = y * os_; } } }
  void down(Strip& c, const float* x, float* o, int m) { if (os_ == 1) { for (int i = 0; i < m; i++) o[i] = x[i]; return; } int N = (int)taps_.size(); for (int i = 0; i < m; i++) { for (int k = 0; k < os_; k++) { c.di = c.di ? c.di - 1 : N - 1; c.down[c.di] = c.down[c.di + N] = *x++; if (k) continue; const float* h = &c.down[c.di]; float y = 0; for (int j = 0; j < N; j++) y += h[j] * taps_[j]; o[i] = y; } } }
  // One triode follower: nearly straight, a little second harmonic, and a rounded wall at the top
  static inline float tube(float x, float k) { float u = x * (1 / kRail); u += k * u * u; float q = u * u; return u / std::sqrt(std::sqrt(1 + q * q)) * kRail; }
  void run(int nch, int n) {
    float g1 = db2lin(s_[C_GAIN]) * s_[C_PHASE], g2 = db2lin(s_[C_OUT]) * fade_, cut = s_[C_HPF_ON], mic = s_[C_IN], di = 1 / (float)n, pg = pre_, og = post_, pc = cut_, pm = mic_; float key[2] = {0, 0};
    for (int c = 0; c < nch; c++) { auto& t = ch_[c]; float* x = x_[c]; for (int i = 0; i < n; i++) { float a = (i + 1) * di, v = x[i] * (pg + (g1 - pg) * a), mi = pm + (mic - pm) * a;
        if (mi > 0) { float lo = v - t.core.run(v), q = lo * lo; v += mi * (lo / std::sqrt(1 + 1.6f * q) - lo); } // the mic transformer's iron: only deep, loud notes push it
        v = tube(v, .02f); float h = t.hpf.run(v); v += (h - v) * (pc + (cut - pc) * a); v = t.dcA.run(tube(v, .014f)); if (order_) v = eq(t, v); x[i] = v; float k = t.shm.run(t.slm.run(v)); key[c] = std::max(key[c], std::fabs(k)); } }
    float tg[2]; for (int c = 0; c < nch; c++) tg[c] = squash(env_[c], (nch == 2 && s_[C_LINK] > .5f) ? std::max(key[0], key[1]) : key[c], n); gr = std::max(env_[0].fast, nch == 2 ? env_[1].fast : 0.f) * s_[C_COMP];
    for (int c = 0; c < nch; c++) { auto& t = ch_[c]; float* x = x_[c]; for (int i = 0; i < n; i++) { float a = (i + 1) * di, v = x[i] * (g_[c] + (tg[c] - g_[c]) * a); v = tube(v, .010f); if (!order_) v = eq(t, v); x[i] = t.dcB.run(tube(v * (og + (g2 - og) * a), .008f)); } g_[c] = tg[c]; }
    pre_ = g1; post_ = g2; cut_ = cut; mic_ = mic; }
  static inline float eq(Strip& t, float v) { return t.treb.run(t.hm.run(t.lm.run(t.bass.run(v)))); }
  // The light cell: quick to dim, and slower to recover the longer it has been lit
  float squash(Env& e, float key, int n) { auto k = [&](double sec) { return 1 - expf((float)(-n / (sec * fs_))); }; e.hold = std::max(key, e.hold * (1 - k(.025))); float r = std::max(1.f, s_[C_RATIO]), L = 20 * log10f(e.hold + 1e-6f) - 3.01f + kU, W = 5 + 14 / r, o = L - s_[C_THR], sl = 1 - 1 / r, want = o <= -W / 2 ? 0 : o >= W / 2 ? o * sl : sl * (o + W / 2) * (o + W / 2) / (2 * W); want = std::min(want, 40.f);
    double at = s_[C_ATT] * .001 / 2.3, re = s_[C_REL] * .001 / 2.3; if (want > e.fast) e.fast += (want - e.fast) * k(at); else e.fast += (std::max(want, std::min(e.fast, e.slow)) - e.fast) * k(re); float lit = want * .45f; e.slow += (lit - e.slow) * k(lit > e.slow ? .6 : re * 3); return db2lin(-e.fast * s_[C_COMP]); }
  void meters(float* const* out, int at, int nch, int m) { double b = 0; float pk = 0; for (int c = 0; c < nch; c++) for (int i = 0; i < m; i++) { double o = out[c][at + i]; b += o * o; pk = std::max(pk, (float)std::fabs(o)); } b /= nch * m; double k = 1 - exp(-m / (.11 * sr_)); meterOut_ += (b - meterOut_) * k; vuOut = (float)(10 * log10(meterOut_ + 1e-9) + 18); peak = std::max(pk, peak.load() * (float)(1 - m / (.4 * sr_))); }
};
} // namespace ws
