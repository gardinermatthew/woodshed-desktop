// The looper. Sits after everything else, so it captures the finished sound in stereo and nothing you change later touches the loop.
#pragma once
namespace ws {
class Looper {
public:
  enum State { EMPTY, REC, PLAY, DUB, STOPPED }; enum Press { MAIN = 1, STOP = 2, UNDO = 4, CLEAR = 8 };
  static constexpr int SECONDS = 120, CH = 256;
  std::atomic<int> press{0}, state{EMPTY}, layers{0}, undo{0}; std::atomic<float> pos{0}, len{0}; // seconds; undo: 1 = can undo, 2 = can redo
  void setup(double s) { // audio stopped. A loop survives a buffer change, but not a new sample rate
    if (s != sr_) { sr_ = s; cap_ = (int)(s * SECONDS) / CH * CH; for (auto& b : x_) b.assign((size_t)cap_ * 2, 0.f); cur_.assign(cap_ / CH, 0); saved_.assign(cap_ / CH, 0); wipe(); } else if (st_ == REC) wipe(); press = 0; }
  // [audio] l and r hold the live guitar; the loop is added to them
  void process(float* l, float* r, int n, float level, float smooth, float fade, float keep, bool half, bool rev) {
    for (int k = press.exchange(0); k;) { int b = k & -k; k ^= b; act(b, smooth); }
    float lv = level * level / 25, dl = (lv - lv_) / n, fs = (float)(1 / ((.01 + 10 * std::pow(fade / 10, 2)) * sr_)), ds = (float)(1 / (.012 * sr_)), dks = (float)(1 / (.006 * sr_)), want = (half ? .5f : 1.f) * (rev ? -1.f : 1.f), sl = (float)(1 / (.12 * sr_)), kp = keep / 10;
    for (int i = 0; i < n; i++) { lv_ += dl; float a = l[i], b = r[i];
      if (st_ == REC) { x_[0][2 * n_] = a; x_[0][2 * n_ + 1] = b; if (++n_ >= cap_) close(smooth, PLAY); continue; }
      if (st_ == EMPTY) continue;
      if (xi_ < xn_) { float t = (xi_ + .5f) / xn_ * (float)kPi / 2, fi = std::sin(t), fo = std::cos(t); float* q = cell(xi_); q[0] = q[0] * fi + a * fo; q[1] = q[1] * fi + b * fo; xi_++; } // the tail after you close the loop melts over its beginning, so there's no seam
      if (sp_ != want) { sp_ = want > sp_ ? std::min(want, sp_ + sl) : std::max(want, sp_ - sl); if (sp_ == want && !half) { p_ = std::floor(p_); } }
      bool stopping = st_ == STOPPED; g_ = std::clamp(g_ + (stopping ? -fs : fs), 0.f, 1.f); if (stopping && g_ <= 0) { od_ = 0; if (!wipe_ && !flip_) continue; }
      dk_ = std::clamp(dk_ + (wipe_ || flip_ ? -dks : dks), 0.f, 1.f); if (dk_ <= 0) { if (wipe_) { wipe(); continue; } if (flip_) { for (size_t c = 0; c < cur_.size(); c++) cur_[c] ^= saved_[c]; int u = undo; layers = layers + (u == 1 ? -1 : 1); undo = u == 1 ? 2 : 1; flip_ = false; } }
      int j = (int)p_; float f = (float)(p_ - j); int j2 = j + 1 >= n_ ? 0 : j + 1; const float *u = cell(j), *w = cell(j2); float g = lv_ * g_ * g_ * dk_; float ol = (u[0] + (w[0] - u[0]) * f) * g, orr = (u[1] + (w[1] - u[1]) * f) * g;
      od_ = std::clamp(od_ + (st_ == DUB ? ds : -ds), 0.f, 1.f);
      if (od_ > 0 && std::fabs(sp_) == 1) { int c = j / CH; if (!saved_[c]) { int o = cur_[c]; std::memcpy(&x_[o ^ 1][(size_t)c * CH * 2], &x_[o][(size_t)c * CH * 2], sizeof(float) * CH * 2); cur_[c] ^= 1; saved_[c] = 1; } // keep the old version of each little piece for undo
        float* q = cell(j); float k = 1 - (1 - kp) * od_; q[0] = q[0] * k + a * od_; q[1] = q[1] * k + b * od_; }
      p_ += sp_; if (p_ >= n_) p_ -= n_; if (p_ < 0) p_ += n_; if (p_ >= n_ || p_ < 0) p_ = 0;
      l[i] = a + ol; r[i] = b + orr; }
    lv_ = lv; state.store(st_); pos.store((float)(st_ == REC ? n_ / sr_ : p_ / sr_)); len.store((float)(n_ / sr_)); }
private:
  double sr_ = 0; std::vector<float> x_[2]; std::vector<uint8_t> cur_, saved_; int cap_ = 0, n_ = 0, st_ = EMPTY, xi_ = 0, xn_ = 0; double p_ = 0; float sp_ = 1, g_ = 1, dk_ = 1, od_ = 0, lv_ = 0; bool flip_ = false, wipe_ = false;
  float* cell(int i) { return &x_[cur_[i / CH]][(size_t)i * 2]; }
  void wipe() { st_ = EMPTY; n_ = 0; p_ = 0; xi_ = xn_ = 0; od_ = 0; g_ = dk_ = 1; flip_ = wipe_ = false; std::fill(cur_.begin(), cur_.end(), 0); std::fill(saved_.begin(), saved_.end(), 0); state = EMPTY; layers = 0; undo = 0; pos = 0; len = 0; }
  void close(float smooth, int next) { if (n_ < sr_ * .1) { wipe(); return; } st_ = next; p_ = 0; sp_ = 1; od_ = 0; dk_ = 1; g_ = next == PLAY ? 1.f : 0.f; xi_ = 0; xn_ = std::min(n_ / 2, (int)(sr_ * .01 * std::pow(300., smooth / 10))); layers = 1; undo = 0; }
  void act(int b, float smooth) {
    if (wipe_) return; if (b == CLEAR) { if (st_ == REC) wipe(); else if (st_ != EMPTY) wipe_ = true; return; }
    if (b == STOP) { if (st_ == REC) close(smooth, STOPPED); else if (st_ == PLAY || st_ == DUB) st_ = STOPPED; return; }
    if (b == UNDO) { if (st_ == DUB) st_ = PLAY; if (undo && !flip_) { od_ = 0; flip_ = true; } return; }
    switch (st_) { case EMPTY: st_ = REC; n_ = 0; break; case REC: close(smooth, PLAY); break;
      case PLAY: if (std::fabs(sp_) != 1) break; st_ = DUB; std::fill(saved_.begin(), saved_.end(), 0); layers++; undo = 1; break; // a new layer
      case DUB: st_ = PLAY; break; case STOPPED: if (g_ <= 0) p_ = 0; st_ = PLAY; break; } }
};
} // namespace ws
