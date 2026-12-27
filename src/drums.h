// The drummer. Plays bars of hits against its own sample clock, using recorded kits with several strengths and takes of every drum.
// It joins after the looper, so drums are in your recordings but never inside your loops.
#pragma once
#include <array>
namespace ws {
enum DrumVoice { DV_KICK, DV_SNARE, DV_RIM, DV_HAT, DV_LOOSE, DV_OPEN, DV_PEDAL, DV_RIDE, DV_BELL, DV_CRASH, DV_TOMH, DV_TOMM, DV_TOML, DV_TAMB, DV_SHAKER, DV_COWBELL, DV_CLAP, DV_CONGAH, DV_CONGAL, DV_BONGOH, DV_BONGOL, DV_TRIANGLE, DV_CLICK, DV_CLACK, DV_COUNT };
enum DrumBus { DB_KICK, DB_SNARE, DB_HATS, DB_CYM, DB_TOMS, DB_PERC, DB_CLICK, DB_COUNT };
inline int drumBus(int v) { return v == DV_KICK ? DB_KICK : v <= DV_RIM ? DB_SNARE : v <= DV_PEDAL ? DB_HATS : v <= DV_CRASH ? DB_CYM : v <= DV_TOML ? DB_TOMS : v < DV_CLICK ? DB_PERC : DB_CLICK; }

struct DrumKit { // decoded once, then only read
  std::vector<int16_t> x; float gain = 1; struct Hit { int at, len; }; std::vector<std::vector<Hit>> v[DV_COUNT]; // voice > strength > takes
  bool index(const int32_t* q, size_t n) { if (n < 2 || q[0] < 1 || n < 2 + (size_t)q[0] * 5) return false; gain = q[1] / 1e6f / 32768.f; int frames = (int)(x.size() / 2);
    for (int i = 0; i < q[0]; i++) { const int32_t* h = q + 2 + i * 5; if (h[0] < 0 || h[0] >= DV_COUNT || h[1] < 0 || h[1] >= 16 || h[3] < 0 || h[4] < 1 || h[3] + h[4] + 2 > frames) return false; auto& L = v[h[0]]; if ((int)L.size() <= h[1]) L.resize(h[1] + 1); L[h[1]].push_back({h[3], h[4]}); }
    for (auto& L : v) for (auto& t : L) if (t.empty()) return false; return true; } };

struct DrumProg { // what to play: bars, and the order to play them in
  static constexpr int PPQ = 96; struct Hit { int tick; uint8_t voice; float vel; }; struct Bar { int ticks = 384; std::vector<Hit> hits; };
  std::vector<Bar> bars; std::vector<int> order; int loop = 0 /* where to go after the last bar, or -1 to stop */, start = 0; bool now = false /* true: swap in place. false: wait for the next bar */; };

class Drums {
public:
  struct Knobs { float level = 6, room = 3, punch = 3, tune = 5, ring = 10, human = 4, bus[DB_COUNT] = {7, 7, 7, 7, 7, 7, 7}; };
  std::atomic<bool> play{false}, playing{false}; std::atomic<int> bpm{96}, index{-1}, beatPos{0}, lit{0}; std::atomic<uint32_t> bars{0}; std::atomic<int> tap{0}; // tap: 1 + voice + 256 * strength (0..100), to try a drum by hand
  Slot<DrumKit> kit, perc; std::atomic<DrumProg*> inbox{nullptr}; std::array<std::atomic<DrumProg*>, 8> trash{};
  int barAt = -1; // [audio] where a new bar starts in this block, or -1
  // [audio] where the bar was at a moment on the system's clock, so the screens can line their own sounds up with the drums
  struct Clock { int64_t ns; double q, len, spq; uint32_t bar; }; int64_t blockAt = 0; int into = 0;
  bool clock(Clock& c) const { for (int i = 0; i < 20; i++) { uint32_t a = ver_.load(std::memory_order_acquire); if (!a || a & 1) continue; c = {cn_.load(std::memory_order_relaxed), cq_.load(std::memory_order_relaxed), cl_q_.load(std::memory_order_relaxed), cs_.load(std::memory_order_relaxed), cb_.load(std::memory_order_relaxed)}; std::atomic_thread_fence(std::memory_order_acquire); if (ver_.load(std::memory_order_relaxed) == a) return true; } return false; }
  void offer(std::unique_ptr<DrumProg> p) { collect(); delete inbox.exchange(p.release()); }
  void collect() { for (auto& t : trash) delete t.exchange(nullptr); kit.collect(); perc.collect(); }
  ~Drums() { collect(); delete inbox.load(); delete cur_; delete pend_; }
  void setup(double s) { sr_ = s; for (auto& v : vo_) v.on = false; on_ = edge_ = false; rv_.setup(s); lo_.lp(9000, .7, s); lo_.clear(); hi_.hp(220, .7, s); hi_.clear(); for (auto& e : env_) e = 0; for (auto& c : cl_) c.clear(); dcay_ = 0; }
  void rest() { play = false; playing = false; on_ = false; index = -1; } // audio stopped
  // [audio] writes the drums to l and r
  void process(float* l, float* r, int n, const Knobs& k) {
    barAt = edge_ ? 0 : -1; edge_ = false; DrumProg* in = nullptr; int room = 0; for (auto& t : trash) if (!t.load(std::memory_order_relaxed)) room++; if (room >= 3 && (in = inbox.exchange(nullptr))) { dump(pend_); pend_ = in; }
    if (kit.waiting() || perc.waiting()) { swap_ -= n / (.006 * sr_); if (swap_ <= 0) { for (auto& v : vo_) v.on = false; if (kit.waiting()) kit.take(); if (perc.waiting()) perc.take(); swap_ = 0; } } else swap_ = std::min(1., swap_ + n / (.006 * sr_));
    bool want = play.load(); if (want && !on_) { if (pend_) { dump(cur_); cur_ = pend_; pend_ = nullptr; } if (cur_ && !cur_->order.empty()) { on_ = true; beatLen(); begin(std::clamp(cur_->start, 0, (int)cur_->order.size() - 1)); barAt = 0; } else play = false; }
    if (!want && on_) { on_ = false; index = -1; }
    if (on_) { if (pend_ && pend_->now) { int i = std::min(i_, (int)pend_->order.size() - 1); dump(cur_); cur_ = pend_; pend_ = nullptr; if (i < 0) { on_ = false; play = false; } else { i_ = i; int64_t at = pos_; load(); if (at >= len_) at = at % len_; pos_ = at; while (h_ < hits() && when(h_) < pos_) h_++; } }
      int b = bpm; if (b != lastBpm_ && on_) { double f = (double)pos_ / len_; beatLen(); len_ = barLen(); pos_ = (int64_t)std::llround(f * len_); if (pos_ >= len_) pos_ = len_ - 1; h_ = 0; while (h_ < hits() && when(h_) < pos_) h_++; } }
    if (on_) { uint32_t v = ver_.load(std::memory_order_relaxed); ver_.store(v + 1, std::memory_order_relaxed); std::atomic_thread_fence(std::memory_order_release); cn_.store(blockAt + (int64_t)(into * 1e9 / sr_), std::memory_order_relaxed); cq_.store((double)pos_ / spb_, std::memory_order_relaxed); cl_q_.store((double)len_ / spb_, std::memory_order_relaxed); cs_.store(spb_ / sr_, std::memory_order_relaxed); cb_.store(bars, std::memory_order_relaxed); ver_.store(v + 2, std::memory_order_release); } into += n;
    int d = 0; if (int t = tap.exchange(0)) hit((t - 1) & 255, ((t - 1) >> 8) / 100.f, 0, 0);
    while (on_ && d < n) { int64_t left = len_ - pos_; int m = (int)std::min<int64_t>(left, n - d);
      while (h_ < hits() && when(h_) < pos_ + m) { const auto& q = bar().hits[h_]; hit(q.voice, q.vel, d + (int)std::max<int64_t>(0, when(h_) - pos_), k.human); h_++; }
      pos_ += m; d += m; if (pos_ >= len_) { if (!next()) break; if (d < n) barAt = d; else edge_ = true; } }
    if (on_) { beatPos = (int)(pos_ * DrumProg::PPQ / spb_); index = i_; }
    playing = on_;
    render(l, r, n, k); }
private:
  std::atomic<uint32_t> ver_{0}, cb_{0}; std::atomic<int64_t> cn_{0}; std::atomic<double> cq_{0}, cl_q_{4}, cs_{.5};
  struct Voice { bool on = false; const DrumKit* k; int v, at, len, wait; double p; float g, pan; float fade, df; uint32_t age; }; Voice vo_[48];
  double sr_ = 48000, swap_ = 1; bool on_ = false, edge_ = false; DrumProg *cur_ = nullptr, *pend_ = nullptr; int i_ = 0, h_ = 0, lastBpm_ = 0; int64_t pos_ = 0, len_ = 1, spb_ = 24000; uint32_t r_ = 0x9E3779B9, age_ = 0; int last_[DV_COUNT] = {}; Reverb rv_; Biquad lo_, hi_, cl_[2]; float env_[2] = {0, 0}, dcay_ = 0, lv_ = 0, bg_[DB_COUNT] = {};
  float rnd() { r_ ^= r_ << 13; r_ ^= r_ >> 17; r_ ^= r_ << 5; return (r_ >> 8) * (1.f / 16777216.f); }
  void dump(DrumProg* p) { if (!p) return; for (auto& t : trash) if (!t.load(std::memory_order_relaxed)) { t.store(p, std::memory_order_release); return; } }
  void beatLen() { lastBpm_ = bpm; spb_ = std::llround(sr_ * 60 / lastBpm_ / 8) * 8; } // whole samples per eighth, so bars and loops line up forever
  const DrumProg::Bar& bar() const { return cur_->bars[cur_->order[i_]]; } int hits() const { return (int)bar().hits.size(); } int64_t barLen() const { return std::max<int64_t>(64, bar().ticks * spb_ / DrumProg::PPQ); } int64_t when(int h) const { return bar().hits[h].tick * spb_ / DrumProg::PPQ; }
  void load() { pos_ = 0; h_ = 0; len_ = barLen(); } void begin(int i) { i_ = i; load(); bars++; }
  bool next() { if (pend_) { dump(cur_); cur_ = pend_; pend_ = nullptr; if (cur_->order.empty()) { on_ = false; play = false; index = -1; return false; } if (cur_->start >= 0) { begin(std::min(cur_->start, (int)cur_->order.size() - 1)); return true; } } // a start of -1 carries on from the same place
    int i = i_ + 1; if (i >= (int)cur_->order.size()) { i = cur_->loop; if (i < 0 || i >= (int)cur_->order.size()) { on_ = false; play = false; index = -1; return false; } } begin(i); return true; }
  void hit(int v, float vel, int wait, float human) {
    if (v < 0 || v >= DV_COUNT) return; const DrumKit* k = kit.live && !kit.live->v[v].empty() ? kit.live : perc.live; if (!k || k->v[v].empty()) return;
    float h = human / 10; if (h > 0) { vel *= 1 + (rnd() + rnd() - 1) * .22f * h; wait += (int)(rnd() * h * .011f * sr_); } vel = std::clamp(vel, .02f, 1.f); // a person is never exactly on the line, or exactly as loud twice
    const auto& L = k->v[v]; int ly = std::min((int)L.size() - 1, (int)(std::pow(vel, .85f) * L.size())); const auto& T = L[ly]; int c = (int)(rnd() * T.size()); if (c >= (int)T.size()) c = 0; if (T.size() > 1 && c == last_[v]) c = (c + 1) % T.size(); last_[v] = c;
    if (v == DV_HAT || v == DV_PEDAL || v == DV_LOOSE || v == DV_OPEN) for (auto& o : vo_) if (o.on && (o.v == DV_OPEN || o.v == DV_LOOSE)) { o.df = -1 / (.03f * (float)sr_); if (o.wait > 0) o.on = false; }
    int same = 0; Voice *old = nullptr, *free = nullptr; for (auto& o : vo_) { if (!o.on) { free = &o; continue; } if (o.v == v && o.df >= 0) { same++; if (!old || o.age < old->age) old = &o; } } if (same >= 4 && old) old->df = -1 / (.04f * (float)sr_);
    if (!free) { free = &vo_[0]; for (auto& o : vo_) if (o.age < free->age) free = &o; }
    float q = std::pow(vel, 1.55f); *free = {true, k, v, T[c].at, T[c].len, wait, 0, q * k->gain, 0, 1, 0, ++age_}; lit.fetch_or(1 << v); }
  static float soft(float x) { float a = std::fabs(x); return a < .5f ? x : std::copysign(.5f + .32f * std::tanh((a - .5f) / .32f), x); } // drums round off by themselves, so a hard snare never ducks the guitar
  void render(float* l, float* r, int n, const Knobs& k) {
    float lv = k.level * k.level / 36 * (float)swap_, dl = (lv - lv_) / n; const float bs = (float)(48000 / sr_), tn = std::pow(2.f, (k.tune - 5) * .1f), rs = k.room * k.room * .0052f, dr = 1 + k.punch * k.punch * .07f, mk = 1 / std::pow(dr, .62f); bool any = false; for (auto& v : vo_) any |= v.on; if (!any && dcay_ < 1e-6f) { lv_ = lv; std::fill(l, l + n, 0.f); std::fill(r, r + n, 0.f); return; }
    float bus[DB_COUNT], db[DB_COUNT]; for (int b = 0; b < DB_COUNT; b++) { bus[b] = bg_[b]; float t = k.bus[b] * k.bus[b] / 49 * (b == DB_HATS || b == DB_CYM ? 1.26f : 1.f); db[b] = (t - bg_[b]) / n; bg_[b] = t; }
    float pk = 0; for (int at = 0; at < n; at += 64) { int m = std::min(64, n - at); float L[64] = {0}, R[64] = {0}, W[64] = {0}, CL[64] = {0}, CR[64] = {0};
      for (auto& v : vo_) { if (!v.on) continue; int b = drumBus(v.v); bool dry = b == DB_CLICK; float g = v.g, send = b == DB_KICK ? .35f : b == DB_CYM ? .7f : 1.f; double inc = bs * (b == DB_CLICK ? 1 : tn); const int16_t* x = &v.k->x[(size_t)v.at * 2]; float dk = k.ring < 9.95f && !dry && b != DB_PERC ? (float)(1 / ((.05 + .9 * std::pow(k.ring / 10, 2)) * sr_)) : 0;
        for (int i = 0; i < m; i++) { if (v.wait > 0) { v.wait--; continue; } int j = (int)v.p; if (j + 1 >= v.len) { v.on = false; break; } float f = (float)(v.p - j), e = bus[b] + db[b] * (at + i);
          auto tap = [&](int c) { float a = x[2 * std::max(0, j - 1) + c], y = x[2 * j + c], z = x[2 * j + 2 + c], w = x[2 * std::min(v.len - 1, j + 2) + c]; return y + .5f * f * (z - a + f * (2 * a - 5 * y + 4 * z - w + f * (3 * (y - z) + w - a))); };
          float q = g * v.fade * e, a = tap(0) * q, c = tap(1) * q; (dry ? CL : L)[i] += a; (dry ? CR : R)[i] += c; if (!dry) W[i] += (a + c) * send; v.p += inc; v.fade += v.df; if (dk && v.p > 1400) v.fade -= v.fade * dk * 3; if (v.fade <= 1e-4f) { v.on = false; break; } } }
      for (int i = 0; i < m; i++) { lv_ += dl; float a = L[i], c = R[i]; if (k.punch > .05f) { float e = std::max(std::fabs(a), std::fabs(c)); env_[0] += (e - env_[0]) * (e > env_[0] ? .004f : .00018f); float cg = 1 / (1 + env_[0] * k.punch * .5f); a = std::tanh(a * dr * cg) * mk; c = std::tanh(c * dr * cg) * mk; } // squeeze, then a little grit
        float x, y; rv_.run(hi_.run(lo_.run(W[i])) * .5f, .55f + k.room * .13f, x, y); a += x * rs * 4 + CL[i]; c += y * rs * 4 + CR[i]; pk = std::max(pk, std::fabs(x)); l[at + i] = soft(a * lv_); r[at + i] = soft(c * lv_); } }
    dcay_ = any ? 1 : pk; lv_ = lv; }
};
} // namespace ws
