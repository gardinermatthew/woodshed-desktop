// Drive pedals solved as circuits, component by component, at 4x the sample rate. [audio]
// Component values for the overdrives and the fuzz follow the circuit models in BYOD by Jatin Chowdhury (GPLv3, github.com/Chowdhury-DSP/BYOD).
#pragma once
namespace ws {
// quick exp and log, good to about 1 part in 10,000,000 and 100,000; the solvers below call them a million times a second
inline float fexp(float x) { float z = x * 1.44269504f, f = std::floor(z); z -= f; float p = 1 + z * (.693147182f + z * (.240226402f + z * (.0555041f + z * (.00961812f + z * (.00133336f + z * .000154034f))))); union { int32_t i; float v; } u{((int32_t)f + 127) << 23}; return p * u.v; }
inline float flog(float x) { union { float v; int32_t i; } u{x}; int e = (u.i >> 23) - 127; u.i = (u.i & 0x7fffff) | 0x3f800000; float m = u.v; if (m > 1.41421356f) { m *= .5f; e++; } float t = (m - 1) / (m + 1), q = t * t; return e * .693147181f + 2 * t * (1 + q * (.33333333f + q * (.2f + q * .142857f))); }
struct Pole { float z = 0, a = 0; void set(double hz, double sr) { a = (float)(1 - std::exp(-2 * kPi * std::min(hz, sr * .45) / sr)); } inline float lp(float x) { return z += (x - z) * a; } inline float hp(float x) { return x - lp(x); } };
// current through an antiparallel diode pair and its slope
struct DiodePair { float is, nv; inline void at(float v, float& i, float& g) const { float e = fexp(std::clamp(v / nv, -40.f, 40.f)), f = 1 / e; i = is * (e - f); g = is / nv * (e + f); } inline float volts(float i) const { float a = std::fabs(i) / (2 * is); return std::copysign(nv * flog(a + std::sqrt(a * a + 1)), i); }
  // finds v where G*v + i(v) = s. The answer is never past what either part alone would give, and is usually close to the last one (p)
  inline float solve(float G, float s, float p) const { float a = std::min(std::fabs(s) / G, std::fabs(volts(s))), v = std::clamp(p, s < 0 ? -a : 0.f, s < 0 ? 0.f : a); for (int k = 0; k < 6; k++) { float i, g; at(v, i, g); float n = v - (G * v + i - s) / (G + g); n = std::clamp(n, s < 0 ? -a : 0.f, s < 0 ? 0.f : a); float e = n - v; v = n; if (std::fabs(e) < 3e-4f) break; } return v; } };

// Mid-hump overdrive: op-amp with diodes in the feedback loop, then the active tone stage
struct ScreamerCircuit { double T = 1 / 192000.; float vc = 0, vf = 0, hx = 0, hy = 0; Biquad tone; float tk = -1; DiodePair d{4.352e-9f, 1.906f * .02585f};
  void setup(double fs) { T = 1 / fs; vc = vf = hx = hy = 0; tone.clear(); tk = -1; }
  void setTone(float k) { if (k == tk) return; tk = k; double a = std::clamp(1 - (double)k, .01, .99) * 20e3, b = std::clamp((double)k, .01, .99) * 20e3, Rs = 1e3, Ri = 10e3, Rf = 1e3, Rz = 220, Cs = .22e-6, Cz = .22e-6; // Ra: input side of the pot, Rb: feedback side
    double Y = 1 / a + 1 / b, g = 1 / Rs + 1 / Ri, n1 = Cz * (1 + Y * Rz), b0 = Y / Rs, b1 = (n1 + Rf * Cz / b) / Rs, a0 = g * Y, a1 = g * n1 + Cs * Y + Cz / a, a2 = Cs * n1, K = 2 / T;
    tone.set(b0 + b1 * K, 2 * b0, b0 - b1 * K, a0 + a1 * K + a2 * K * K, 2 * a0 - 2 * a2 * K * K, a0 - a1 * K + a2 * K * K); }
  inline float run(float x, float drive) { constexpr float Rg = 4.7e3f, Cg = .047e-6f, Cf = 51e-12f; float Rf = 51e3f + 500e3f * drive, t = (float)T;
    float a = t / (2 * Rg * Cg), i = ((x - vc) - 0) / (Rg * (1 + a)); vc += i * t / Cg; // current pulled through the gain leg: only what's above about 720 Hz
    float G = Cf / t + 1 / Rf, v = d.solve(G, i + vf * Cf / t, vf); vf = v;
    float y = std::clamp(x + v, -4.3f, 4.3f); y = tone.run(y); hy = y - hx + (1 - 2 * (float)kPi * 12 * t) * hy; hx = y; return hy; } };

// Low-gain overdrive: a gently shaped gain stage, then soft clipping through a resistor so the clean note stays in; optional second clipper
struct RoyalCircuit { double T = 1 / 192000.; float w[4] = {0}, b[4] = {1}, a[4] = {1}, dk = -1, vc = 0, vd = 0, vh = 0; Pole in; DiodePair soft{2.98491e-10f, 3.18773f * .02585f}, hard{2.52e-9f, 1.752f * .02585f};
  void setup(double fs) { T = 1 / fs; for (auto& q : w) q = 0; vc = vd = vh = 0; dk = -1; in.set(16, fs); in.z = 0; }
  void setDrive(float d) { if (d == dk) return; dk = d; const double R6 = 10e3, Rp = 100e3, R7 = 33e3, R8 = 27e3, C4 = 100e-12, C5 = .01e-6, C6 = .01e-6, Rd = R6 + Rp * std::pow((double)d, 1.5);
    double p2 = C5 * C6 * R7 * R8, p1 = C5 * R7 + C6 * R8, q2 = C5 * C6 * (R7 + R8), q1 = C5 + C6, c = C4 * Rd; // 1 + Zf/Zg
    double A[4] = {1, p1 + c, p2 + p1 * c, p2 * c}, B[4] = {A[0], A[1] + q1 * Rd, A[2] + q2 * Rd, A[3]}, K = 2 / T, n[4], m[4]; auto bil = [&](const double* s, double* z) { double s0 = s[0], s1 = s[1] * K, s2 = s[2] * K * K, s3 = s[3] * K * K * K; z[0] = s0 + s1 + s2 + s3; z[1] = 3 * s0 + s1 - s2 - 3 * s3; z[2] = 3 * s0 - s1 - s2 + 3 * s3; z[3] = s0 - s1 + s2 - s3; }; bil(B, n); bil(A, m);
    for (int i = 0; i < 4; i++) { b[i] = (float)(n[i] / m[0]); a[i] = (float)(m[i] / m[0]); } }
  inline float run(float x, bool two) { x = in.hp(x); float y = b[0] * x + w[0]; w[0] = b[1] * x - a[1] * y + w[1]; w[1] = b[2] * x - a[2] * y + w[2]; w[2] = b[3] * x - a[3] * y; y = 4.2f * std::tanh(y / 4.2f);
    constexpr float R9 = 10e3f, C7 = .1e-6f, R10 = 220e3f, R11 = 6.8e3f; float t = (float)T, k = t / (2 * R9 * C7), i = (y - vc) / (R9 * (1 + k)); vc += i * t / C7;
    float S = R10 + R11, id, gd, v = soft.solve(1 / S, i * R10 / S, vd); soft.at(v, id, gd); vd = v; float o = -(id * R11 + v); o = 4.3f * std::tanh(o / 4.3f);
    if (two) o = vh = hard.solve(1e-3f, o * 1e-3f, vh); return o; } };

// Four-transistor sustain fuzz: a booster, two clipping stages with diodes in their feedback, a scooped tone control, and a recovery stage
struct MuffCircuit { double T = 1 / 192000.; Pole i1, i2, l0, dc; struct Clip { Pole in; float w = 0; } s[2]; Biquad tone; float tk = -1; DiodePair d{2.52e-9f, 1.752f * .02585f};
  void setup(double fs) { T = 1 / fs; i1.set(30, fs); l0.set(720, fs); dc.set(20, fs); i1.z = l0.z = dc.z = 0; for (auto& q : s) { q.in.set(14.5, fs); q.in.z = q.w = 0; } tone.clear(); tk = -1; }
  void setTone(float k) { if (k == tk) return; tk = k; double R8 = 39e3, R5 = 22e3, RT = 100e3, C8 = 10e-9, C9 = 4e-9, K = 2 / T, p0 = 1 / R8 + 1 / RT, q0 = 1 / R5 + 1 / RT, a0 = p0 * q0 - 1 / (RT * RT), a1 = p0 * C9 + C8 * q0, a2 = C8 * C9;
    double b0 = (1 - k) * q0 / R8 + k / (R8 * RT), b1 = (1 - k) * (C9 / R8 + C9 / RT) + k * p0 * C9, b2 = k * C8 * C9; tone.set(b0 + b1 * K + b2 * K * K, 2 * b0 - 2 * b2 * K * K, b0 - b1 * K + b2 * K * K, a0 + a1 * K + a2 * K * K, 2 * a0 - 2 * a2 * K * K, a0 - a1 * K + a2 * K * K); }
  inline float clip(Clip& c, float x, float starve) { constexpr float Rin = 10e3f, Cf = 470e-12f, A = 66.7f; float t = (float)T, G = 1 / (Rin * (A + 1)) + 1 / 470e3f + Cf / t; c.w = d.solve(G, c.w * Cf / t - (c.in.hp(x) + starve) / Rin, c.w); return c.w; }
  inline float run(float x, float sustain, float starve = 0) { float y = l0.lp(i1.hp(x)) * -24; y = 4 * std::tanh(y / 4) * sustain; y = clip(s[1], clip(s[0], y, starve), 0); return dc.hp(tone.run(y)); } };
} // namespace ws
