// Talks to an ASIO driver directly (no JUCE/PortAudio layer in between).
// ASIO is a trademark and software of Steinberg Media Technologies GmbH. SDK used under GPLv3.
#pragma once
#include <windows.h>
#include <objbase.h>
#include <algorithm>
#include <cmath>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
#include "iasiodrv.h"

namespace ws {
struct DeviceInfo { std::string name; CLSID clsid; bool fallback = false, needsMic = false; };
inline std::string narrow(const wchar_t* w) { int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, 0, 0, 0, 0); std::string s(n > 0 ? n - 1 : 0, 0); if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, 0, 0); return s; }
inline std::wstring widen(const std::string& u) { int n = MultiByteToWideChar(CP_UTF8, 0, u.c_str(), -1, 0, 0); std::wstring s(n > 0 ? n - 1 : 0, 0); if (n > 1) MultiByteToWideChar(CP_UTF8, 0, u.c_str(), -1, s.data(), n); return s; }

inline std::vector<DeviceInfo> listDevices() {
  std::vector<DeviceInfo> v; HKEY k;
  if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ASIO", 0, KEY_READ | KEY_WOW64_64KEY, &k)) return v;
  wchar_t nm[256]; for (DWORD i = 0, n = 256; !RegEnumKeyExW(k, i, nm, &n, 0, 0, 0, 0); i++, n = 256) {
    HKEY s; if (RegOpenKeyExW(k, nm, 0, KEY_READ | KEY_WOW64_64KEY, &s)) continue;
    wchar_t id[128] = {0}; DWORD z = sizeof id - 2; CLSID c;
    if (!RegQueryValueExW(s, L"CLSID", 0, 0, (BYTE*)id, &z) && SUCCEEDED(CLSIDFromString(id, &c))) v.push_back({narrow(nm), c});
    RegCloseKey(s); }
  RegCloseKey(k); return v;
}

inline constexpr const char* kNoDevice = "No ASIO driver found. Install the Volt's driver from the UA Connect app, plug the Volt in, then try again.";
inline constexpr const char* kFallback = "";
inline const DeviceInfo* chooseDevice(const std::vector<DeviceInfo>& ds, const std::string& want) { // the one used last time, else a Volt, else the first
  auto has = [](std::string s, const char* t) { for (auto& c : s) c = tolower(c); return s.find(t) != std::string::npos; }; for (auto& x : ds) if (x.name == want) return &x;
  for (const char* t : {"volt", "universal audio", "uad"}) for (auto& x : ds) if (has(x.name, t)) return &x; return &ds[0]; }

class AudioHost {
public:
  std::function<void(double, int)> onPrepare; std::function<void(const float*, float*, float*, int)> onAudio; std::function<void()> onReset;
  std::atomic<int> overloads{0}; std::atomic<float> load{0};
  double sr = 0; long block = 0, inLat = 0, outLat = 0, bmin = 0, bmax = 0, bpref = 0, bgran = 0; int input = 0, voiceIn = -1 /* second input for a mic; may be the guitar's own */; const float* voice() const { return on2_ ? in2_.data() : voiceIn == input ? in_.data() : nullptr; } std::string name; std::vector<std::string> inputs;
  HWND wnd = 0; bool running() const { return on_; }

  // Call from the window's thread; most drivers require that.
  bool open(const DeviceInfo& d, int wantIn, long wantBlock, std::string& err) {
    close(); me_ = this; name = d.name; inputs.clear();
    HRESULT hr = CoCreateInstance(d.clsid, 0, CLSCTX_INPROC_SERVER, d.clsid, (void**)&drv_);
    if (FAILED(hr) || !drv_) { drv_ = nullptr; err = "Couldn't load the driver \"" + d.name + "\". Try reinstalling it."; return false; }
    char msg[256] = {0};
    if (!drv_->init(wnd)) { drv_->getErrorMessage(msg); err = "The driver \"" + d.name + "\" didn't start" + (msg[0] ? std::string(": ") + msg : std::string()) + ". Check that the interface is plugged in and no other music app is using it."; close(); return false; }
    long ni = 0, no = 0; if (drv_->getChannels(&ni, &no) || ni < 1 || no < 1) { err = "The driver didn't report any inputs and outputs. Is the interface plugged in?"; close(); return false; }
    // Captures are made at 48 kHz, so ask for that; live with the current rate only if the driver insists.
    if (drv_->canSampleRate(48000) == ASE_OK) drv_->setSampleRate(48000);
    ASIOSampleRate r = 0; if (drv_->getSampleRate(&r) || r < 8000) { err = "The driver has no usable sample rate."; close(); return false; } sr = r;
    if (drv_->getBufferSize(&bmin, &bmax, &bpref, &bgran)) { err = "The driver didn't report its buffer size."; close(); return false; }
    block = fit(wantBlock > 0 ? wantBlock : bpref);
    for (long i = 0; i < ni; i++) { ASIOChannelInfo c{}; c.channel = i; c.isInput = ASIOTrue; drv_->getChannelInfo(&c); c.name[31] = 0; inputs.push_back(c.name[0] ? c.name : "Input " + std::to_string(i + 1)); }
    input = std::clamp(wantIn, 0, (int)ni - 1); outs_ = std::min(2L, no);
    memset(bi_, 0, sizeof bi_); bi_[0].isInput = ASIOTrue; bi_[0].channelNum = input; for (int i = 0; i < outs_; i++) { bi_[1 + i].isInput = ASIOFalse; bi_[1 + i].channelNum = i; }
    if (voiceIn < 0 || voiceIn >= ni) voiceIn = input; on2_ = voiceIn >= 0 && voiceIn != input; int nb = 1 + outs_ + on2_; if (on2_) { bi_[1 + outs_].isInput = ASIOTrue; bi_[1 + outs_].channelNum = voiceIn; }
    cb_.bufferSwitch = [](long i, ASIOBool) { if (me_) me_->tick(i); };
    cb_.sampleRateDidChange = [](ASIOSampleRate q) { if (me_ && std::fabs(q - me_->sr) > 1 && me_->onReset) me_->onReset(); };
    cb_.asioMessage = message; cb_.bufferSwitchTimeInfo = [](ASIOTime* t, long i, ASIOBool) -> ASIOTime* { if (me_) me_->tick(i); return t; };
    ASIOError e = drv_->createBuffers(bi_, nb, block, &cb_);
    if (e && block != bpref) { block = bpref; e = drv_->createBuffers(bi_, nb, block, &cb_); } // some drivers only take the size set in their own panel
    if (e) { err = "The driver refused a buffer of " + std::to_string(block) + " samples. Set the size in the driver's own panel and try again."; close(); return false; } bufs_ = true;
    for (int i = 0; i < nb; i++) { ASIOChannelInfo c{}; c.channel = bi_[i].channelNum; c.isInput = bi_[i].isInput; drv_->getChannelInfo(&c); type_[i] = c.type; if (!bytes(c.type)) { err = "This driver uses a sample format Woodshed doesn't know yet."; close(); return false; }
      if (i) for (int h = 0; h < 2; h++) memset(bi_[i].buffers[h], 0, bytes(c.type) * block); }
    drv_->getLatencies(&inLat, &outLat); ready_ = drv_->outputReady() == ASE_OK;
    in_.assign(block, 0.f); in2_.assign(block, 0.f); l_.assign(block, 0.f); r_.assign(block, 0.f); overloads = 0; load = 0; QueryPerformanceFrequency(&qf_); onPrepare(sr, (int)block);
    go_ = true; if (drv_->start()) { go_ = false; err = "The driver wouldn't start streaming. Another app may be holding it."; close(); return false; }
    on_ = true; return true;
  }
  void close() {
    go_ = false; if (drv_) { if (on_) drv_->stop(); if (bufs_) drv_->disposeBuffers(); drv_->Release(); } drv_ = nullptr; on_ = bufs_ = false; load = 0; if (me_ == this) me_ = nullptr;
  }
  void panel() { if (drv_) drv_->controlPanel(); }
  std::vector<long> sizes() const { std::vector<long> v; for (long s : {16L, 32L, 48L, 64L, 96L, 128L, 192L, 256L, 384L, 512L, 1024L}) if (s >= bmin && s <= bmax && fit(s) == s) v.push_back(s);
    if (block && std::find(v.begin(), v.end(), block) == v.end()) { v.push_back(block); std::sort(v.begin(), v.end()); } return v; }
  ~AudioHost() { close(); }
private:
  static inline AudioHost* me_ = nullptr; IASIO* drv_ = nullptr; bool on_ = false, bufs_ = false, ready_ = false; std::atomic<bool> go_{false}; ASIOBufferInfo bi_[4]; bool on2_ = false; ASIOCallbacks cb_; ASIOSampleType type_[4]; int outs_ = 2; std::vector<float> in_, in2_, l_, r_; LARGE_INTEGER qf_;
  long fit(long s) const { s = std::clamp(s, bmin, bmax); if (bmin == bmax) return bpref; if (bgran == -1) { long q = bmin; while (q * 2 <= s) q *= 2; return q; } if (bgran > 0) return bmin + (s - bmin) / bgran * bgran; return s == bmin || s == bmax ? s : bpref; }
  static int bytes(ASIOSampleType t) { switch (t) { case ASIOSTInt16LSB: return 2; case ASIOSTInt24LSB: return 3; case ASIOSTInt32LSB: case ASIOSTInt32LSB24: case ASIOSTInt32LSB16: case ASIOSTInt32LSB18: case ASIOSTInt32LSB20: case ASIOSTFloat32LSB: return 4; case ASIOSTFloat64LSB: return 8; } return 0; }
  static double full(ASIOSampleType t) { switch (t) { case ASIOSTInt32LSB16: return 32767.; case ASIOSTInt32LSB18: return 131071.; case ASIOSTInt32LSB20: return 524287.; case ASIOSTInt32LSB24: return 8388607.; } return 2147483647.; }
  static long message(long sel, long val, void*, double*) {
    switch (sel) {
      case kAsioSelectorSupported: return val == kAsioEngineVersion || val == kAsioResetRequest || val == kAsioBufferSizeChange || val == kAsioResyncRequest || val == kAsioLatenciesChanged || val == kAsioOverload;
      case kAsioEngineVersion: return 2;
      case kAsioResetRequest: case kAsioBufferSizeChange: if (me_ && me_->onReset) me_->onReset(); return 1; // reopened later on the window's thread
      case kAsioResyncRequest: case kAsioOverload: if (me_) me_->overloads++; return 1;
      case kAsioLatenciesChanged: return 1;
    } return 0; }
  static void read(ASIOSampleType t, const void* s, std::vector<float>& in_, int n) {
    switch (t) {
      case ASIOSTInt16LSB: for (int i = 0; i < n; i++) in_[i] = ((const int16_t*)s)[i] * (1 / 32768.f); break;
      case ASIOSTInt24LSB: { auto q = (const uint8_t*)s; for (int i = 0; i < n; i++, q += 3) in_[i] = (int32_t)((uint32_t)q[0] << 8 | (uint32_t)q[1] << 16 | (uint32_t)q[2] << 24) * (1 / 2147483648.f); break; }
      case ASIOSTFloat32LSB: memcpy(in_.data(), s, 4 * n); break;
      case ASIOSTFloat64LSB: for (int i = 0; i < n; i++) in_[i] = (float)((const double*)s)[i]; break;
      default: { float g = (float)(1 / full(t)); for (int i = 0; i < n; i++) in_[i] = ((const int32_t*)s)[i] * g; } } }
  void tick(long h) { // the driver's real-time thread
    if (!go_) return; LARGE_INTEGER a, b; QueryPerformanceCounter(&a); int n = (int)block; read(type_[0], bi_[0].buffers[h], in_, n); if (on2_) read(type_[1 + outs_], bi_[1 + outs_].buffers[h], in2_, n);
    onAudio(in_.data(), l_.data(), r_.data(), n);
    if (outs_ == 1) for (int i = 0; i < n; i++) l_[i] = .5f * (l_[i] + r_[i]);
    for (int c = 0; c < outs_; c++) { const float* x = c ? r_.data() : l_.data(); void* d = bi_[1 + c].buffers[h];
      switch (type_[1 + c]) {
        case ASIOSTInt16LSB: for (int i = 0; i < n; i++) ((int16_t*)d)[i] = (int16_t)(x[i] * 32767.f); break;
        case ASIOSTInt24LSB: { auto q = (uint8_t*)d; for (int i = 0; i < n; i++, q += 3) { int32_t v = (int32_t)(x[i] * 8388607.f); q[0] = v; q[1] = v >> 8; q[2] = v >> 16; } break; }
        case ASIOSTFloat32LSB: memcpy(d, x, 4 * n); break;
        case ASIOSTFloat64LSB: for (int i = 0; i < n; i++) ((double*)d)[i] = x[i]; break;
        default: { double g = full(type_[1 + c]); for (int i = 0; i < n; i++) ((int32_t*)d)[i] = (int32_t)(x[i] * g); } } }
    if (ready_) drv_->outputReady();
    QueryPerformanceCounter(&b); float u = (float)((b.QuadPart - a.QuadPart) / (double)qf_.QuadPart * sr / n); float o = load; load = u > o ? u : o + (u - o) * .02f; if (u > 1) overloads++;
  }
};
} // namespace ws
