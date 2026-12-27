// Woodshed Desktop - amp, cab and effects. No Windows code in here.
// Everything marked [audio] runs on the ASIO driver's thread: no locks, no allocation, no files.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#if defined(__x86_64__)
#include <immintrin.h>
#endif
#include <Eigen/Dense>
#include "NAM/dsp.h"

namespace ws {
constexpr double kPi = 3.14159265358979323846;
struct FlushTiny { // treat vanishingly small numbers as zero while this exists
#if defined(__x86_64__)
  unsigned old = _mm_getcsr(); FlushTiny() { _mm_setcsr(old | 0x8040); } ~FlushTiny() { _mm_setcsr(old); }
#elif defined(__aarch64__)
  uint64_t old; FlushTiny() { __asm__ volatile("mrs %0, fpcr" : "=r"(old)); uint64_t v = old | 1ull << 24; __asm__ volatile("msr fpcr, %0" : : "r"(v)); } ~FlushTiny() { __asm__ volatile("msr fpcr, %0" : : "r"(old)); }
#endif
};
inline float db2lin(float db) { return std::pow(10.f, db * 0.05f); }

// ---------- knobs ----------
enum P { P_INPUT, P_GATE, P_DRIVE, P_BASS, P_MID, P_TREBLE, P_PRESENCE, P_LEVEL,
         P_DELAY_ON, P_DELAY_MS, P_DELAY_FB, P_DELAY_MIX,
         P_CAB_ON, P_AMP_ON, P_LOOP_LEVEL, P_LOOP_SMOOTH, P_LOOP_FADE, P_LOOP_KEEP, P_LOOP_HALF, P_LOOP_REV, P_ROT_FAST, P_ROT_STOP, P_ROT_DEPTH, P_ROT_BAL, P_ROT_SPREAD,
         P_DR_LEVEL, P_DR_ROOM, P_DR_PUNCH, P_DR_TUNE, P_DR_RING, P_DR_HUMAN, P_DR_BUS, P_DR_SYNC = P_DR_BUS + 7, P_PEDS, P_COUNT = P_PEDS + 144 }; // pedals: 12 slots each, see pedals.h
struct ParamInfo { const char* id; float lo, hi, def; };
inline const ParamInfo kRigParams[P_PEDS] = {
  {"input", -12, 24, 0},      // dB
  {"gate", -80, -30, -80},    // dB, -80 = off
  {"drive", 0, 10, 5},  {"bass", 0, 10, 5}, {"mid", 0, 10, 5}, {"treble", 0, 10, 5}, {"presence", 0, 10, 5},
  {"level", -40, 6, -6},     // dB
  {"delayOn", 0, 1, 0}, {"delayMs", 60, 1000, 380}, {"delayFb", 0, 85, 30}, {"delayMix", 0, 100, 25},
 
  {"cabOn", 0, 1, 1}, {"ampOn", 0, 1, 1},
  {"loop.level", 0, 10, 5}, {"loop.smooth", 0, 10, 7}, {"loop.fade", 0, 10, 3}, {"loop.keep", 0, 10, 10}, {"loop.half", 0, 1, 0}, {"loop.rev", 0, 1, 0},
  {"rotary.fast", 0, 1, 0}, {"rotary.stop", 0, 1, 0}, {"rotary.depth", 0, 10, 6}, {"rotary.balance", 0, 10, 5}, {"rotary.spread", 0, 10, 7},
  {"drums.level", 0, 10, 6}, {"drums.room", 0, 10, 3}, {"drums.punch", 0, 10, 3}, {"drums.tune", 0, 10, 5}, {"drums.ring", 0, 10, 10}, {"drums.human", 0, 10, 4},
  {"drums.kick", 0, 10, 7}, {"drums.snare", 0, 10, 7}, {"drums.hats", 0, 10, 7}, {"drums.cym", 0, 10, 7}, {"drums.toms", 0, 10, 7}, {"drums.perc", 0, 10, 7}, {"drums.click", 0, 10, 7}, {"drums.sync", 0, 1, 1},
};

// ---------- filters ----------
struct Biquad {
  double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  inline float run(float x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float)y; }
  void clear() { z1 = z2 = 0; }
  void set(double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
  void hp(double f, double q, double sr) { double w = 2 * kPi * f / sr, c = cos(w), a = sin(w) / (2 * q); set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a); }
  void lp(double f, double q, double sr) { double w = 2 * kPi * std::min(f, sr * 0.45) / sr, c = cos(w), a = sin(w) / (2 * q); set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a); }
  void peak(double f, double q, double db, double sr) { double A = pow(10, db / 40), w = 2 * kPi * f / sr, c = cos(w), a = sin(w) / (2 * q); set(1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A); }
  void shelf(double f, double db, bool high, double sr) {
    double A = pow(10, db / 40), w = 2 * kPi * f / sr, c = cos(w), al = sin(w) / 2 * sqrt(2.0), s = 2 * sqrt(A) * al, g = high ? -1 : 1;
    set(A * ((A + 1) - g * (A - 1) * c + s), g * 2 * A * ((A - 1) - g * (A + 1) * c), A * ((A + 1) - g * (A - 1) * c - s),
        (A + 1) + g * (A - 1) * c + s, -g * 2 * ((A - 1) + g * (A + 1) * c), (A + 1) + g * (A - 1) * c - s);
  }
};

// ---------- built-in amp heads ----------
// Our own circuits-in-spirit: cascaded tube-style stages run at 4x the sample rate so distortion stays clean of aliasing.
struct TubeStage {
  double sr = 192000; float bias = 0.2f, tb = 0; Biquad hp, lp;
  void setup(double s, double hpHz, double lpHz, float b) { sr = s; bias = b; tb = std::tanh(b); hp.hp(hpHz, 0.6, s); lp.lp(lpHz, 0.6, s); hp.clear(); lp.clear(); }
  inline float run(float x) { return hp.run(lp.run(std::tanh(x + bias) - tb)); }
};
enum Voice { V_CLEAN, V_CRUNCH, V_LEAD, V_COUNT };
class BuiltinAmp {
  static constexpr int OS = 4, TAPS = 64;
  float fir_[TAPS], up_[TAPS * 2] = {0}, dn_[TAPS * 2] = {0}; int ui_ = 0, di_ = 0;
  Biquad tight_, voice_, post_; TubeStage s_[3]; int stages_ = 1; float g_[3] = {1, 1, 1}, out_ = 1; int v_ = 0; float lastDrive_ = -1;
public:
  void setup(int voice, double sr) {
    v_ = voice; double osr = sr * OS, sum = 0;
    for (int i = 0; i < TAPS; i++) { // windowed sinc, cut just under the original Nyquist
      double m = i - (TAPS - 1) / 2.0, fc = 0.42 / OS, s = m == 0 ? 2 * fc : sin(2 * kPi * fc * m) / (kPi * m);
      double w = 0.42 - 0.5 * cos(2 * kPi * i / (TAPS - 1)) + 0.08 * cos(4 * kPi * i / (TAPS - 1)); fir_[i] = (float)(s * w); sum += fir_[i]; }
    for (auto& f : fir_) f = (float)(f / sum);
    memset(up_, 0, sizeof up_); memset(dn_, 0, sizeof dn_); ui_ = di_ = 0; lastDrive_ = -1;
    if (voice == V_CLEAN)  { stages_ = 2; tight_.hp(70, .7, osr);  voice_.peak(650, .7, -3, osr); s_[0].setup(osr, 20, 14000, .15f); s_[1].setup(osr, 20, 11000, .10f); post_.peak(3200, .8, 2, osr); }
    if (voice == V_CRUNCH) { stages_ = 2; tight_.hp(110, .7, osr); voice_.peak(750, .6, 4, osr);  s_[0].setup(osr, 45, 10000, .30f); s_[1].setup(osr, 25, 8500, .18f); post_.peak(2400, .8, 2, osr); }
    if (voice == V_LEAD)   { stages_ = 3; tight_.hp(150, .7, osr); voice_.peak(850, .6, 6, osr);  s_[0].setup(osr, 70, 9000, .30f); s_[1].setup(osr, 50, 7500, .35f); s_[2].setup(osr, 25, 7000, .15f); post_.peak(1800, .7, 1, osr); }
    tight_.clear(); voice_.clear(); post_.clear();
  }
  // [audio]
  void process(const float* in, float* out, int n, float drive) {
    if (drive != lastDrive_) { lastDrive_ = drive; float d = drive / 10;
      if (v_ == V_CLEAN)  { g_[0] = db2lin(2 + 20 * d);  g_[1] = db2lin(2 + 4 * d);   }
      if (v_ == V_CRUNCH) { g_[0] = db2lin(12 + 26 * d); g_[1] = db2lin(6 + 6 * d);   }
      if (v_ == V_LEAD)   { g_[0] = db2lin(20 + 24 * d); g_[1] = db2lin(10 + 8 * d); g_[2] = db2lin(6); }
      // measured so that turning Drive up adds grit, not volume
      static const float mk[V_COUNT][5] = {{5.9f,0.1f,-5.2f,-9.6f,-12.9f},{-8.3f,-13.1f,-15.9f,-17.3f,-17.9f},{-14.7f,-15.8f,-16.2f,-16.4f,-16.4f}}; float q = d * 4; int j = std::min(3, (int)q); out_ = db2lin(mk[v_][j] + (mk[v_][j + 1] - mk[v_][j]) * (q - j)); }
    for (int i = 0; i < n; i++) {
      float acc = 0;
      ui_ = (ui_ + TAPS / OS - 1) % (TAPS / OS); up_[ui_] = up_[ui_ + TAPS / OS] = in[i];
      for (int k = 0; k < OS; k++) {
        float x = 0; for (int t = 0; t < TAPS / OS; t++) x += fir_[t * OS + k] * up_[ui_ + t];
        x = voice_.run(tight_.run(x * OS));
        for (int s = 0; s < stages_; s++) x = s_[s].run(x * g_[s]) * (s + 1 < stages_ ? -1.f : 1.f);
        x = post_.run(x);
        di_ = (di_ + TAPS - 1) % TAPS; dn_[di_] = dn_[di_ + TAPS] = x;
      }
      for (int t = 0; t < TAPS; t++) acc += fir_[t] * dn_[di_ + t];
      out[i] = acc * out_;
    }
  }
};

// ---------- amp slot: a built-in head or a loaded capture ----------
inline float lerp3(float d, float a, float b, float c) { return d < 5 ? a + (b - a) * d / 5 : b + (c - b) * (d - 5) / 5; }
enum Real { R_CLEAN, R_EDGE, R_CRUNCH, R_LEAD, R_COUNT };
struct Amp {
  BuiltinAmp head; std::unique_ptr<nam::DSP> model; float norm = 1; int maxBlock = 0; std::vector<float> tmp;
  int real = -1; // which built-in real amp this is, or -1
  bool thru = false; // "No amp": pedals straight into the cab
  Biquad warm_[2]; // the Clean capture is of an amp set very bright, so it gets some body back and less glare
  std::vector<std::unique_ptr<nam::DSP>> more; std::vector<float> a_, b_; int ph_ = 0; // at 96 or 192 kHz the capture runs 2 or 4 times side by side, each on every 2nd or 4th sample, so it still hears 48 kHz
  void fit(double sr, int block) { block = std::max(block, 64); maxBlock = block; /* before the interface opens there is no block size yet */ tmp.assign(block, 0.f); warm_[0].shelf(240, 4, false, sr); warm_[1].shelf(2600, -9, true, sr); int R = 1 + (int)more.size(); ph_ = 0; a_.assign(block, 0.f); b_.assign(block, 0.f); if (model) model->Reset(sr / R, block); for (auto& m : more) m->Reset(sr / R, block); }
  static int copies(double sr, double want) { int r = (int)std::lround(sr / (want > 0 ? want : 48000)); return r >= 4 ? 4 : r >= 2 ? 2 : 1; }
  // how loud each real amp is as Drive goes 0, 2.5, 5, 7.5, 10, measured with a recorded guitar through its cab
  static float level(int k, float drive) { static const float t[R_COUNT][5] = {{30.4f,22.9f,15.5f,11.6f,7.9f}, {14.4f,7.4f,1.8f,-1.1f,-3.2f}, {1.7f,-2.9f,-5.8f,-7.3f,-8.2f}, {-5.1f,-6.1f,-6.7f,-7.f,-7.2f}}; float q = std::clamp(drive * .4f, 0.f, 4.f); int j = std::min(3, (int)q); return db2lin(t[k][j] + (t[k][j + 1] - t[k][j]) * (q - j)); }
  void process(const float* in, float* out, int n, float drive) { // [audio]
    if (thru) { if (out != in) std::memcpy(out, in, sizeof(float) * n); return; }
    if (!model) { head.process(in, out, n, drive); return; }
    static const float in3[R_COUNT][3] = {{-9, 6, 14}, {-12, 3, 14}, {-15, 0, 12}, {-15, 0, 10}}; float g = db2lin(real >= 0 ? lerp3(drive, in3[real][0], in3[real][1], in3[real][2]) : (drive - 5) * 3); for (int i = 0; i < n; i++) tmp[i] = in[i] * g;
    if (more.empty()) { float *ip = tmp.data(), *op = out; model->process(&ip, &op, n); }
    else { int R = 1 + (int)more.size(); for (int k = 0; k < R; k++) { int f = ((k - ph_) % R + R) % R, c = 0; for (int i = f; i < n; i += R) a_[c++] = tmp[i]; if (!c) continue; float *ip = a_.data(), *op = b_.data(); (k ? more[k - 1] : model)->process(&ip, &op, c); c = 0; for (int i = f; i < n; i += R) out[i] = b_[c++]; } ph_ = (ph_ + n) % R; }
    float o = real >= 0 ? level(real, drive) : norm * db2lin(-(drive - 5) * 1.2f); for (int i = 0; i < n; i++) out[i] = std::isfinite(out[i]) ? out[i] * o : 0.f;
    if (real == R_CLEAN) for (int i = 0; i < n; i++) out[i] = warm_[1].run(warm_[0].run(out[i]));
  }
};

// ---------- cab: zero-latency convolution with an impulse response ----------
struct Cab {
  bool rotary = false; int len = 0, pos = 0, cap = 0; Eigen::VectorXf h, buf; // h reversed, buf mirrored
  void setup(const std::vector<float>& ir) {
    len = (int)ir.size(); cap = len + 8192; h.resize(len); for (int i = 0; i < len; i++) h[len - 1 - i] = ir[i];
    buf = Eigen::VectorXf::Zero(cap); pos = len - 1;
  }
  void process(float* x, int n) { // [audio] slides along a long buffer, so there is no per-sample wrap
    if (pos + n > cap) { std::memmove(buf.data(), buf.data() + pos - (len - 1), sizeof(float) * (len - 1)); pos = len - 1; }
    std::memcpy(buf.data() + pos, x, sizeof(float) * n);
    for (int i = 0; i < n; i++) x[i] = h.dot(buf.segment(pos + i - len + 1, len));
    pos += n;
  }
};

inline std::vector<float> resampleIR(const std::vector<float>& in, double from, double to) {
  if (std::fabs(from - to) < 1) return in;
  double r = from / to, cut = std::min(1.0, to / from); int n = (int)(in.size() / r); std::vector<float> out(n);
  for (int i = 0; i < n; i++) { double c = i * r, s = 0; int R = (int)(24 / cut);
    for (int k = std::max(0, (int)c - R); k <= std::min((int)in.size() - 1, (int)c + R); k++) {
      double d = (k - c), w = 0.5 + 0.5 * cos(kPi * d / (R + 1)), a = kPi * d * cut; s += in[k] * w * cut * (std::fabs(a) < 1e-9 ? 1 : sin(a) / a); }
    out[i] = (float)(s * r); }
  return out;
}
// Trim to at most ~85 ms, fade the tail, and level every cab to the same loudness so switching never jumps.
inline std::vector<float> finishIR(std::vector<float> h, double sr) {
  size_t mx = (size_t)(sr * 0.0853); if (h.size() > mx) h.resize(mx);
  size_t f = h.size() / 8; for (size_t i = 0; i < f; i++) h[h.size() - 1 - i] *= (float)i / f;
  // guitar-weighted level: energy between ~100 Hz and 5 kHz
  Biquad a, b; a.hp(100, .7, sr); b.lp(5000, .7, sr); double e = 0; for (float v : h) { float y = b.run(a.run(v)); e += y * y; }
  float g = e > 1e-12 ? (float)(0.80 / std::sqrt(e)) : 0; for (float& v : h) v *= g; return h;
}
inline std::vector<float> builtinCab(int which, double sr) {
  int n = (int)(sr * 0.0427); std::vector<float> h(n, 0.f); h[0] = 1;
  if (which == 1) { int d = (int)(sr * 0.00062); h[d] += .30f; }                              // second speaker, off axis
  if (which == 2) { h[(int)(sr * 0.00048)] += .34f; h[(int)(sr * 0.00131)] += .20f; h[(int)(sr * 0.0027)] += .08f; }
  std::vector<Biquad> f; auto add = [&] { f.emplace_back(); return &f.back(); }; f.reserve(12);
  if (which == 0) { add()->hp(95, .9, sr);  add()->peak(140, 1.2, 3, sr);  add()->peak(480, .9, -3, sr); add()->peak(2300, 1.1, 5, sr); add()->peak(3700, 2.5, 4, sr); add()->lp(5200, .8, sr); add()->lp(6500, .7, sr); }
  if (which == 1) { add()->hp(80, 1.0, sr); add()->peak(120, 1.3, 3, sr);  add()->peak(420, .9, -4, sr); add()->peak(2700, 1.2, 5, sr); add()->peak(4200, 3.0, -3, sr); add()->lp(4900, .9, sr); add()->lp(6000, .7, sr); }
  if (which == 2) { add()->hp(72, 1.2, sr); add()->peak(105, 1.4, 5, sr);  add()->peak(380, .8, -4, sr); add()->peak(1600, 1.2, 2, sr); add()->peak(3000, 1.6, 5, sr); add()->lp(4500, 1.0, sr); add()->lp(5400, .8, sr); }
  if (which == 3) { add()->hp(65, .8, sr); add()->peak(180, 1, 2, sr); add()->peak(450, .9, -2, sr); add()->peak(1900, 1, 3, sr); add()->lp(6200, .7, sr); add()->lp(8000, .7, sr); } // the rotary's own speaker; the spinning is in rotary.h
  for (auto& q : f) for (float& v : h) v = q.run(v);
  return finishIR(h, sr);
}

// ---------- effects ----------
struct Delay {
  std::vector<float> b; int w = 0; float d = 0, lp = 0; double sr = 48000;
  void setup(double s) { sr = s; b.assign((size_t)(s * 1.1) + 4, 0.f); w = 0; d = 0; lp = 0; }
  inline float run(float x, float ms, float fb) { float t = (float)(ms * 0.001 * sr); d = d == 0 ? t : d + (t - d) * 0.0002f;
    float r = w - d; int N = (int)b.size(); if (r < 0) r += N; int i = (int)r; float fr = r - i, y = b[i % N] * (1 - fr) + b[(i + 1) % N] * fr;
    lp += (y - lp) * 0.45f; b[w] = x + lp * fb; if (++w >= N) w = 0; return y; }
};
struct Reverb { // 8-line feedback delay network
  static constexpr int L = 8; std::vector<float> b[L]; int w[L] = {0}; float lp[L] = {0}, g[L]; float last = -1; double sr = 48000;
  void setup(double s) { sr = s; const double ms[L] = {29.7, 37.1, 41.1, 43.7, 53.3, 61.9, 68.3, 79.1}; for (int i = 0; i < L; i++) { b[i].assign((size_t)(ms[i] * s / 1000), 0.f); w[i] = 0; lp[i] = 0; } last = -1; }
  inline void run(float x, float size, float& l, float& r) {
    if (size != last) { last = size; float t60 = 0.5f + size * 0.35f; for (int i = 0; i < L; i++) g[i] = std::pow(10.f, -3.f * b[i].size() / (float)(t60 * sr)); }
    float y[L], s = 0; for (int i = 0; i < L; i++) { lp[i] += (b[i][w[i]] - lp[i]) * 0.42f; y[i] = lp[i] * g[i]; s += y[i]; }
    s *= 2.f / L; for (int i = 0; i < L; i++) { b[i][w[i]] = x * ((i & 1) ? -.35f : .35f) + y[i] - s; if (++w[i] >= (int)b[i].size()) w[i] = 0; }
    l = y[0] + y[2] - y[4] + y[6]; r = y[1] - y[3] + y[5] + y[7]; }
};

// Hand an object to the audio thread without locks; the old one comes back to be freed on the UI thread.
template <class T> struct Slot {
  T* live = nullptr; std::atomic<T*> next{nullptr}, old{nullptr};
  void offer(std::unique_ptr<T> p) { collect(); delete next.exchange(p.release()); }
  void collect() { delete old.exchange(nullptr); }
  bool waiting() const { return next.load(std::memory_order_acquire) && !old.load(std::memory_order_acquire); }
  void take() { if (!waiting()) return; T* p = next.exchange(nullptr); if (p) { old.store(live); live = p; } }  // [audio], once faded out
  void force() { collect(); take(); collect(); }                                                                // only while audio is stopped
  ~Slot() { delete live; delete next.load(); delete old.load(); }
};

} // namespace ws
#include "drums.h"
namespace ws {
// One writer (audio), one reader (disk thread)
struct Fifo { std::vector<float> b; std::atomic<size_t> w{0}, r{0};
  void setup(size_t n) { b.assign(n, 0.f); w = r = 0; }
  bool push(const float* x, size_t n) { size_t W = w.load(std::memory_order_relaxed), R = r.load(std::memory_order_acquire), N = b.size(); if (N - (W - R) < n) return false;
    for (size_t i = 0; i < n; i++) b[(W + i) % N] = x[i]; w.store(W + n, std::memory_order_release); return true; }
  size_t pop(float* x, size_t n) { size_t R = r.load(std::memory_order_relaxed), W = w.load(std::memory_order_acquire); n = std::min(n, W - R); for (size_t i = 0; i < n; i++) x[i] = b[(R + i) % b.size()]; r.store(R + n, std::memory_order_release); return n; } };

} // namespace ws
#include "circuits.h"
#include "pedals.h"
#include "looper.h"
#include "rotary.h"
namespace ws {
static_assert(P_COUNT == P_PEDS + PD_COUNT * PD_SLOTS);
struct ParamTable { ParamInfo t[P_COUNT]; ParamTable() { for (int i = 0; i < P_PEDS; i++) t[i] = kRigParams[i]; for (int i = P_PEDS; i < P_COUNT; i++) t[i] = kPeds[(i - P_PEDS) / PD_SLOTS].k[(i - P_PEDS) % PD_SLOTS]; } const ParamInfo& operator[](int i) const { return t[i]; } const ParamInfo* begin() const { return t; } const ParamInfo* end() const { return t + P_COUNT; } };
inline const ParamTable kParams; // unused pedal slots have an empty id

class Rig {
public:
  Board board; Looper loop; Rotary rotary; Drums drums; std::atomic<bool> loopWaits{false};
  std::atomic<float> p[P_COUNT];
  Slot<Amp> amp; Slot<Cab> cab; Fifo recDry, recWet;
  std::atomic<bool> tuner{false}, recording{false}; std::atomic<int> recDropped{0};
  std::atomic<float> inPeak{0}, outPeak{0};
  const float* voice = nullptr; bool onlyVoice = false; // [audio] a finished vocal to mix in, set before process(); onlyVoice: the mic is in the guitar's jack, so the guitar side stays quiet
  static constexpr int TN = 8192; float tbuf[TN] = {0}; std::atomic<uint32_t> tpos{0};
  double sr = 48000; int maxBlock = 0;

  Rig() { for (int i = 0; i < P_COUNT; i++) p[i] = kParams[i].def; }
  void prepare(double s, int block) { // audio stopped
    sr = s; maxBlock = block; x_.assign(block, 0.f); a_.assign(block, 0.f); l_.assign(block, 0.f); r_.assign(block, 0.f); lr_.assign(block * 2, 0.f); dry_.assign(block, 0.f); tmp_.assign(block, 0.f); g_.assign(block, 0.f); board.setup(s); loop.setup(s); rotary.setup(s); drums.setup(s); da_.assign(block, 0.f); db_.assign(block, 0.f); held_ = false;
    dc_.hp(28, .7, s); dc_.clear(); delay_.setup(s); fade_ = 0; env_ = 0; gate_ = 0; lim_ = 1; tone_[0] = -99; for (auto& q : eq_) q.clear();
    for (int i = 0; i < P_COUNT; i++) s_[i] = p[i]; inG_ = db2lin(p[P_INPUT]); lvG_ = 0; recDry.setup((size_t)(s * 4)); recWet.setup((size_t)(s * 8));
  }
  // [audio]
  void process(const float* in, float* L, float* R, int n) {
    FlushTiny ft; // decaying notes must not cost more CPU
    for (int at = 0; at < n; at += maxBlock) { block(in + at, L + at, R + at, std::min(maxBlock, n - at)); if (voice) voice += maxBlock; }
    voice = nullptr; }
private:
  float ampG_ = 1; bool held_ = false; std::vector<float> da_, db_, x_, a_, l_, r_, lr_, dry_, tmp_, g_; Biquad dc_, eq_[4]; float tone_[4] = {-99, 0, 0, 0}; Delay delay_;
  float s_[P_COUNT], inG_ = 1, lvG_ = 0, fade_ = 0, env_ = 0, gate_ = 0, lim_ = 1, dMix_ = 0; bool open_ = false;

  void block(const float* in, float* L, float* R, int n) {
    const float k = 1.f / n; float pk = 0;
    std::memcpy(dry_.data(), in, sizeof(float) * n);
    float ig = db2lin(p[P_INPUT]); float g = inG_, dg = (ig - inG_) * k; inG_ = ig;
    for (int i = 0; i < n; i++) { float v = std::isfinite(in[i]) ? in[i] : 0.f; g += dg; x_[i] = dc_.run(v) * g; pk = std::max(pk, std::fabs(v * g)); }
    if (pk > inPeak) inPeak = pk;
    bool tune = tuner; if (tune) { uint32_t t = tpos.load(std::memory_order_relaxed); for (int i = 0; i < n; i++) tbuf[(t + i) % TN] = x_[i]; tpos.store(t + n, std::memory_order_release); }

    // gate: listens to the clean guitar. Normally it closes after the amp, so hiss goes too; with a reverb or looper pedal on, it closes before the pedals so tails ring out
    float th = p[P_GATE]; bool gated = th > -79.5f, early = board.rings(p + P_PEDS); float open = db2lin(th), close = open * .5f, rel = (float)(1 - exp(-1 / (0.06 * sr))), att = (float)(1 - exp(-1 / (0.0008 * sr))), dec = (float)exp(-1 / (0.03 * sr));
    for (int i = 0; i < n; i++) { env_ = std::max(std::fabs(x_[i]), env_ * dec); if (env_ > open) open_ = true; else if (env_ < close) open_ = false;
      float t = (!gated || open_) ? 1.f : 0.f; gate_ += (t - gate_) * (t > gate_ ? att : rel); g_[i] = gate_; }
    // pedals, then amp
    std::memcpy(a_.data(), x_.data(), sizeof(float) * n); if (early) for (int i = 0; i < n; i++) a_[i] *= g_[i];
    board.run(a_.data(), n, p + P_PEDS, tmp_.data());
    // the power switch works like a real amp's: off is silent. "No amp" in the amp list is the way to play pedals straight into the cab
    float pw = p[P_AMP_ON] > .5f ? 1.f : 0.f, ps = (float)(1 - exp(-1 / (.012 * sr))); if ((pw > 0 || ampG_ > 1e-4f) && amp.live) amp.live->process(a_.data(), a_.data(), n, p[P_DRIVE]);
    for (int i = 0; i < n; i++) { ampG_ += (pw - ampG_) * ps; a_[i] *= ampG_; } if (pw == 0 && ampG_ < 1e-4f) ampG_ = 0;
    if (!early) for (int i = 0; i < n; i++) a_[i] *= g_[i];
    // tone
    float t[4] = {p[P_BASS], p[P_MID], p[P_TREBLE], p[P_PRESENCE]};
    if (std::memcmp(t, tone_, sizeof t)) { std::memcpy(tone_, t, sizeof t); eq_[0].shelf(130, (t[0] - 5) * 2.2, false, sr); eq_[1].peak(620, .7, (t[1] - 5) * 2, sr); eq_[2].shelf(2200, (t[2] - 5) * 2, true, sr); eq_[3].peak(4200, .9, (t[3] - 5) * 1.6, sr); }
    for (int i = 0; i < n; i++) { float v = a_[i]; for (auto& q : eq_) v = q.run(v); a_[i] = v; }
    if (p[P_CAB_ON] > .5f && cab.live) cab.live->process(a_.data(), n);
    bool spin = p[P_CAB_ON] > .5f && cab.live && cab.live->rotary; if (spin) rotary.process(a_.data(), l_.data(), r_.data(), n, p[P_ROT_FAST] > .5f, p[P_ROT_STOP] > .5f, p[P_ROT_DEPTH], p[P_ROT_BAL], p[P_ROT_SPREAD]);
    // effects
    float dm = p[P_DELAY_ON] > .5f ? p[P_DELAY_MIX] * .01f : 0, dd = (dm - dMix_) * k;
    float ms = p[P_DELAY_MS], fb = p[P_DELAY_FB] * .01f;
    for (int i = 0; i < n; i++) { dMix_ += dd; float e = delay_.run(spin ? (l_[i] + r_[i]) * .5f : a_[i], ms, fb) * dMix_; if (!spin) l_[i] = r_[i] = a_[i]; l_[i] += e; r_[i] += e; }
    dMix_ = dm;
    // level, fade (covers amp and cab swaps), and a safety limiter that never lets output pass full scale
    uint64_t want = board.want; bool swap = amp.waiting() || cab.waiting() || want != board.live; float lv = tune || onlyVoice ? 0.f : db2lin(p[P_LEVEL]), dl = (lv - lvG_) * k, fs = (float)(1 / (0.008 * sr)), lr = (float)(1 - exp(-1 / (0.08 * sr))); float op = 0;
    for (int i = 0; i < n; i++) { lvG_ += dl; fade_ = std::clamp(fade_ + (swap ? -fs : fs), 0.f, 1.f); float q = lvG_ * fade_, a = l_[i] * q, b = r_[i] * q; if (!std::isfinite(a) || !std::isfinite(b)) a = b = 0; l_[i] = a; r_[i] = b; }
Drums::Knobs dk{p[P_DR_LEVEL], p[P_DR_ROOM], p[P_DR_PUNCH], p[P_DR_TUNE], p[P_DR_RING], p[P_DR_HUMAN]}; for (int i = 0; i < DB_COUNT; i++) dk.bus[i] = p[P_DR_BUS + i]; drums.process(da_.data(), db_.data(), n, dk);
    // with the drummer playing, the looper's main switch waits for the next bar, so loops come out exactly in time
    int pr = loop.press.exchange(0), cut = 0; if (pr & (Looper::STOP | Looper::CLEAR)) held_ = false; if ((pr & Looper::MAIN) && drums.playing && p[P_DR_SYNC] > .5f) { held_ = !held_; pr &= ~Looper::MAIN; }
    if (held_ && (drums.barAt >= 0 || !drums.playing)) { held_ = false; cut = std::max(0, drums.barAt); if (!cut) pr |= Looper::MAIN; } loopWaits = held_; if (pr) loop.press |= pr;
    auto lp = [&](int at, int m) { loop.process(l_.data() + at, r_.data() + at, m, p[P_LOOP_LEVEL], p[P_LOOP_SMOOTH], p[P_LOOP_FADE], p[P_LOOP_KEEP], p[P_LOOP_HALF] > .5f, p[P_LOOP_REV] > .5f); }; // after level and fades, so amp swaps and the tuner never interrupt the loop
    if (cut) { lp(0, cut); loop.press |= Looper::MAIN; } lp(cut, n - cut);
    for (int i = 0; i < n; i++) { float v = voice ? voice[i] : 0.f; l_[i] += da_[i] + v; r_[i] += db_[i] + v; }
    for (int i = 0; i < n; i++) { float a = l_[i], b = r_[i];
      float m = std::max(std::fabs(a), std::fabs(b)), want = m > .89f ? .89f / m : 1.f; lim_ = want < lim_ ? want : lim_ + (want - lim_) * lr;
      a *= lim_; b *= lim_; L[i] = a; R[i] = b; op = std::max(op, std::max(std::fabs(a), std::fabs(b))); lr_[2 * i] = a; lr_[2 * i + 1] = b; }
    lvG_ = lv; if (op > outPeak) outPeak = op;
    if (swap && fade_ <= 0) { amp.take(); cab.take(); board.live = want; }
    if (recording) { if (!recDry.push(dry_.data(), n) || !recWet.push(lr_.data(), 2 * n)) recDropped++; }
  }
};

// ---------- tuner (UI thread) ----------
// Difference-function pitch finder on the last ~85 ms, sampled at a quarter rate. Returns Hz, or 0 for nothing clear.
inline float findPitch(const Rig& rig) {
  constexpr int D = 4, N = 1000; float x[N]; uint32_t end = rig.tpos.load(std::memory_order_acquire); if (end < (uint32_t)(N * D + D)) return 0;
  double e = 0; for (int i = 0; i < N; i++) { float s = 0; for (int k = 0; k < D; k++) s += rig.tbuf[(end - N * D + i * D + k) % Rig::TN]; x[i] = s / D; e += x[i] * x[i]; }
  if (std::sqrt(e / N) < 0.0015) return 0;
  double fs = rig.sr / D; int lo = (int)(fs / 700), hi = std::min((int)(fs / 55), N / 2 - 1), W = N - hi - 1; static thread_local float d[N]; double run = 0; d[0] = 1;
  for (int t = 1; t <= hi; t++) { double s = 0; for (int i = 0; i < W; i++) { double q = x[i] - x[i + t]; s += q * q; } run += s; d[t] = (float)(run > 0 ? s * t / run : 1); }
  int b = 0; for (int t = std::max(2, lo); t < hi; t++) if (d[t] < 0.15f) { while (t + 1 < hi && d[t + 1] < d[t]) t++; b = t; break; }
  if (!b) return 0; double a = d[b - 1], c = d[b + 1], m = d[b], off = (a - c) / (2 * (a - 2 * m + c)); if (!std::isfinite(off) || std::fabs(off) > 1) off = 0;
  return (float)(fs / (b + off));
}
} // namespace ws
