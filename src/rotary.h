// Rotary speaker cab: a spinning horn for the highs, a spinning drum for the lows, heard by two mics. [audio]
#pragma once
namespace ws {
class Rotary { double sr_ = 48000; std::vector<float> h_, d_; int w_ = 0; static constexpr int M = 2047; Biquad lo1_, lo2_, hi1_, hi2_; Pole dir_[2], ref_[2]; float ph_ = 0, pd_ = .3f, vh_ = .8f, vd_ = .66f;
  float tap(const std::vector<float>& b, float d) const { int i = (int)d; float f = d - i; float a = b[(w_ - i) & M]; return a + (b[(w_ - i - 1) & M] - a) * f; }
public:
  void setup(double s) { sr_ = s; h_.assign(M + 1, 0.f); d_.assign(M + 1, 0.f); w_ = 0; lo1_.lp(800, .707, s); lo2_.lp(800, .707, s); hi1_.hp(800, .707, s); hi2_.hp(800, .707, s); for (auto* q : {&lo1_, &lo2_, &hi1_, &hi2_}) q->clear(); for (auto& q : dir_) { q.set(2600, s); q.z = 0; } for (auto& q : ref_) { q.set(3200, s); q.z = 0; } }
  float hornHz() const { return vh_; }
  void process(const float* x, float* l, float* r, int n, bool fast, bool stop, float depth, float balance, float spread) {
    float th = stop ? 0 : fast ? 6.7f : .8f, td = stop ? 0 : fast ? 5.8f : .66f, ah = (float)(1 - std::exp(-n / ((th > vh_ ? .45 : .75) * sr_))), ad = (float)(1 - std::exp(-n / ((td > vd_ ? 1.6 : 1.9) * sr_))); // the light horn changes speed quickly, the heavy drum lags behind
    vh_ += (th - vh_) * ah; vd_ += (td - vd_) * ad; float ih = vh_ / (float)sr_, id = vd_ / (float)sr_, dp = depth / 10, hg = std::min(1.f, balance / 5) * 1.15f, dg = std::min(1.f, (10 - balance) / 5), off = .04f + spread / 10 * .21f, ms = (float)(sr_ / 1000);
    for (int i = 0; i < n; i++) { w_ = (w_ + 1) & M; h_[w_] = hi2_.run(hi1_.run(x[i])); d_[w_] = lo2_.run(lo1_.run(x[i])); ph_ += ih; ph_ -= (int)ph_; pd_ -= id; if (pd_ < 0) pd_ += 1; float o[2];
      for (int m = 0; m < 2; m++) { float s = m ? off : -off, a = std::cos(2 * (float)kPi * (ph_ + s)), b = std::cos(2 * (float)kPi * (pd_ - s)); // 1 = facing this mic
        float horn = tap(h_, (1.6f - a * .52f * dp) * ms), dull = dir_[m].lp(horn), face = .5f + .5f * a, bright = 1 - dp * .85f * (1 - face), amp = 1 - dp * .62f * (1 - face);
        float back = ref_[m].lp(tap(h_, (5.3f + m * 1.9f + a * .4f * dp) * ms)), drum = tap(d_, (2.2f - b * .22f * dp) * ms) * (1 - dp * .42f * (.5f - .5f * b)); // the horn's far side reaches you off the cabinet, later and duller
        o[m] = ((dull + (horn - dull) * bright) * amp + back * .28f) * hg + drum * dg; }
      l[i] = o[0] * 1.12f; r[i] = o[1] * 1.12f; } }
};
} // namespace ws
