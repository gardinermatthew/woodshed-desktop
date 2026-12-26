#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>
namespace ws {
// Reads 16/24/32-bit PCM or 32-bit float WAV; returns the first channel.
inline bool readWav(const std::filesystem::path& f, std::vector<float>& out, double& sr, std::string& err) {
  std::ifstream s(f, std::ios::binary); if (!s) { err = "Couldn't open that file."; return false; }
  s.seekg(0, std::ios::end); auto sz = (long long)s.tellg(); if (sz < 44 || sz > 200ll << 20) { err = "That doesn't look like a cab IR WAV file."; return false; }
  std::vector<uint8_t> b((size_t)sz); s.seekg(0); s.read((char*)b.data(), sz);
  auto u32 = [&](size_t i) { uint32_t v; memcpy(&v, &b[i], 4); return v; }; auto u16 = [&](size_t i) { uint16_t v; memcpy(&v, &b[i], 2); return v; };
  if (memcmp(&b[0], "RIFF", 4) || memcmp(&b[8], "WAVE", 4)) { err = "That isn't a WAV file."; return false; }
  int fmt = 0, ch = 0, bits = 0; size_t at = 12, d = 0, dn = 0;
  while (at + 8 <= b.size()) { size_t n = u32(at + 4), body = at + 8; if (!memcmp(&b[at], "fmt ", 4) && body + 16 <= b.size()) { fmt = u16(body); ch = u16(body + 2); sr = u32(body + 4); bits = u16(body + 14); if (fmt == 0xFFFE && n >= 26 && body + 26 <= b.size()) fmt = u16(body + 24); }
    if (!memcmp(&b[at], "data", 4)) { d = body; dn = std::min(n, b.size() - body); break; } at = body + n + (n & 1); }
  int by = bits / 8; if (!d || ch < 1 || ch > 64 || sr < 8000 || sr > 400000 || !((fmt == 1 && (bits == 16 || bits == 24 || bits == 32)) || (fmt == 3 && bits == 32))) { err = "That WAV format isn't supported. Use 16, 24 or 32-bit."; return false; }
  size_t n = dn / (by * ch); out.resize(n);
  for (size_t i = 0; i < n; i++) { const uint8_t* q = &b[d + i * by * ch]; if (fmt == 3) memcpy(&out[i], q, 4); else if (by == 2) out[i] = (int16_t)(q[0] | q[1] << 8) / 32768.f; else if (by == 3) out[i] = ((int32_t)((uint32_t)q[0] << 8 | (uint32_t)q[1] << 16 | (uint32_t)q[2] << 24)) / 2147483648.f; else { int32_t v; memcpy(&v, q, 4); out[i] = v / 2147483648.f; } if (!std::isfinite(out[i])) out[i] = 0; }
  if (n < 16) { err = "That WAV file is empty."; return false; } return true;
}
// 24-bit WAV writer; the header is refreshed as it goes, so a crash still leaves a playable file.
class WavWriter { std::fstream f_; int ch_ = 1; uint32_t bytes_ = 0;
  void head(uint32_t sr) { auto w = [&](auto v) { f_.write((char*)&v, sizeof v); }; f_.seekp(0); f_.write("RIFF", 4); w(uint32_t(36 + bytes_)); f_.write("WAVEfmt ", 8); w(uint32_t(16)); w(uint16_t(1)); w(uint16_t(ch_)); w(sr); w(uint32_t(sr * ch_ * 3)); w(uint16_t(ch_ * 3)); w(uint16_t(24)); f_.write("data", 4); w(bytes_); }
  uint32_t sr_ = 48000;
public:
  bool open(const std::filesystem::path& p, int ch, uint32_t sr) { ch_ = ch; sr_ = sr; bytes_ = 0; f_.open(p, std::ios::binary | std::ios::out | std::ios::trunc); if (!f_) return false; head(sr); return true; }
  void write(const float* x, size_t n) { std::vector<uint8_t> b(n * 3); for (size_t i = 0; i < n; i++) { int32_t v = (int32_t)(std::clamp(x[i], -1.f, 1.f) * 8388607.f); b[3 * i] = v; b[3 * i + 1] = v >> 8; b[3 * i + 2] = v >> 16; } f_.seekp(0, std::ios::end); f_.write((char*)b.data(), b.size()); bytes_ += (uint32_t)b.size(); }
  void sync() { head(sr_); f_.flush(); } void close() { if (f_.is_open()) { head(sr_); f_.close(); } }
};
}
