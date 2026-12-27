// Talks to Core Audio directly (one IOProc, no engine or units in between). The Mac's answer to asio_host.h.
#pragma once
#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#include <CoreFoundation/CoreFoundation.h>
#include <mach/mach_time.h>
#include <algorithm>
#include <chrono>
#include <atomic>
#include <cmath>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>

namespace ws {
// A choice in the Interface list: one box for both directions, or an input from one box and an output from another.
struct DeviceInfo { std::string name; AudioDeviceID in = 0, out = 0; bool fallback = false, needsMic = true, outside = false; };
inline constexpr const char* kNoDevice = "This Mac has no sound output right now. Plug in your audio interface or headphones, then try again.";
inline constexpr const char* kFallback = "No audio interface found, so only the drums will play. Plug yours in, or pick a microphone under Settings.";

namespace ca {
constexpr AudioObjectPropertyScope kIn = kAudioObjectPropertyScopeInput, kOut = kAudioObjectPropertyScopeOutput, kAny = kAudioObjectPropertyScopeGlobal;
inline AudioObjectPropertyAddress at(AudioObjectPropertySelector s, AudioObjectPropertyScope o = kAny) { return {s, o, 0 /* main element */}; }
template <class T> bool get(AudioObjectID d, AudioObjectPropertySelector s, AudioObjectPropertyScope o, T& v) { auto a = at(s, o); UInt32 z = sizeof v; return AudioObjectGetPropertyData(d, &a, 0, nullptr, &z, &v) == noErr && z == sizeof v; }
template <class T> bool set(AudioObjectID d, AudioObjectPropertySelector s, AudioObjectPropertyScope o, const T& v) { auto a = at(s, o); return AudioObjectSetPropertyData(d, &a, 0, nullptr, sizeof v, &v) == noErr; }
template <class T> std::vector<T> list(AudioObjectID d, AudioObjectPropertySelector s, AudioObjectPropertyScope o = kAny) { auto a = at(s, o); UInt32 z = 0; std::vector<T> v; if (AudioObjectGetPropertyDataSize(d, &a, 0, nullptr, &z) || !z) return v; v.resize(z / sizeof(T)); if (AudioObjectGetPropertyData(d, &a, 0, nullptr, &z, v.data())) v.clear(); else v.resize(z / sizeof(T)); return v; }
inline std::string text(AudioObjectID d, AudioObjectPropertySelector s, AudioObjectPropertyScope o = kAny, UInt32 el = 0) { AudioObjectPropertyAddress a{s, o, el}; CFStringRef c = nullptr; UInt32 z = sizeof c; if (AudioObjectGetPropertyData(d, &a, 0, nullptr, &z, &c) || !c) return ""; char b[512] = {0}; CFStringGetCString(c, b, sizeof b, kCFStringEncodingUTF8); CFRelease(c); return b; }
inline int channels(AudioObjectID d, AudioObjectPropertyScope o) { auto a = at(kAudioDevicePropertyStreamConfiguration, o); UInt32 z = 0; if (AudioObjectGetPropertyDataSize(d, &a, 0, nullptr, &z) || z < sizeof(UInt32)) return 0; std::vector<uint64_t> m(z / 8 + 2); auto* l = (AudioBufferList*)m.data(); if (AudioObjectGetPropertyData(d, &a, 0, nullptr, &z, l)) return 0; int n = 0; for (UInt32 i = 0; i < l->mNumberBuffers; i++) n += (int)l->mBuffers[i].mNumberChannels; return n; }
inline UInt32 number(AudioObjectID d, AudioObjectPropertySelector s, AudioObjectPropertyScope o) { UInt32 v = 0; get(d, s, o, v); return v; }
template <class F> bool wait(F f, int ms) { for (int t = 0; t < ms; t += 10) { if (f()) return true; CFRunLoopRunInMode(CFSTR("WoodshedAudioWait"), .001, false); std::this_thread::sleep_for(std::chrono::milliseconds(9)); } return f(); }
}

inline std::vector<DeviceInfo> listDevices() {
  using namespace ca; struct D { AudioDeviceID id; std::string name; int in, out; UInt32 how; }; std::vector<D> all; std::vector<DeviceInfo> v;
  for (AudioDeviceID d : list<AudioDeviceID>(kAudioObjectSystemObject, kAudioHardwarePropertyDevices)) { if (number(d, kAudioDevicePropertyIsHidden, kAny)) continue; D q{d, text(d, kAudioObjectPropertyName), channels(d, kIn), channels(d, kOut), number(d, kAudioDevicePropertyTransportType, kAny)};
    if (q.name.empty() || q.name.rfind("Woodshed ", 0) == 0 || (!q.in && !q.out)) continue; for (auto& o : all) if (o.name == q.name && o.in && q.in && o.out && q.out) q.name += " (2)"; all.push_back(q); }
  auto radio = [](const D& d) { return d.how == kAudioDeviceTransportTypeBluetooth || d.how == kAudioDeviceTransportTypeBluetoothLE; }; // far too late to play through, and its mic is phone quality
  AudioDeviceID def = 0; get(kAudioObjectSystemObject, kAudioHardwarePropertyDefaultOutputDevice, kAny, def); const D* o = nullptr; for (auto& d : all) if (d.id == def && d.out) o = &d; if (!o) for (auto& d : all) if (d.out && !o) o = &d;
  for (auto& d : all) if (d.in && d.out && !radio(d)) v.push_back({d.name, d.id, d.id, false, true, d.how != kAudioDeviceTransportTypeBuiltIn && d.how != kAudioDeviceTransportTypeVirtual && d.how != kAudioDeviceTransportTypeAggregate && d.how != kAudioDeviceTransportTypeContinuityCaptureWired && d.how != kAudioDeviceTransportTypeContinuityCaptureWireless});
  if (o) { for (auto& d : all) if (d.in && d.id != o->id && !radio(d)) v.push_back({d.name + " in, " + o->name + " out", d.id, o->id}); v.push_back({"No guitar, " + o->name, 0, o->id, true, false}); }
  return v; }

// The one used last time, else a real interface (a Volt first), else just the speakers. Never a laptop's own mic by itself: through a loud amp it would howl.
inline const DeviceInfo* chooseDevice(const std::vector<DeviceInfo>& ds, const std::string& want) {
  auto has = [](std::string s, const char* t) { for (auto& c : s) c = (char)tolower(c); return s.find(t) != std::string::npos; }; for (auto& x : ds) if (x.name == want) return &x;
  for (const char* t : {"volt", "universal audio", "apollo", ""}) for (auto& x : ds) if (x.outside && has(x.name, t)) return &x; for (auto& x : ds) if (x.fallback) return &x; return &ds[0]; }

class AudioHost {
public:
  std::function<void(double, int)> onPrepare; std::function<void(const float*, float*, float*, int)> onAudio; std::function<void()> onReset;
  std::atomic<int> overloads{0}; std::atomic<float> load{0};
  double sr = 0; long block = 0, inLat = 0, outLat = 0, bmin = 0, bmax = 0, bpref = 0; int input = 0, voiceIn = -1 /* second input for a mic; may be the guitar's own */; const float* voice() const { return voiceIn < 0 ? nullptr : v_.data(); } std::string name; std::vector<std::string> inputs; bool fallback = false;
  bool running() const { return on_; }
  bool alive() const { using namespace ca; for (AudioDeviceID d : {in_dev_, out_dev_}) if (d) { UInt32 a = 0; if (!get(d, kAudioDevicePropertyDeviceIsAlive, kAny, a) || !a) return false; } return true; }

  bool open(const DeviceInfo& d, int wantIn, long wantBlock, std::string& err) {
    using namespace ca; close(); name = d.name; fallback = d.fallback; inputs.clear(); in_dev_ = d.in; out_dev_ = d.out; auto fail = [&](std::string t) { err = std::move(t); close(); return false; };
    for (AudioDeviceID x : {d.in, d.out}) if (x) rate(x); // the built-in amps were made at 48 kHz, so ask for that; live with the current rate if it isn't offered
    dev_ = d.out; if (d.in && d.in != d.out) { if (!join(d)) return fail("Couldn't use \"" + d.name + "\" together. Try a single interface for both."); rate(dev_); }
    double r = 0; if (!get(dev_, kAudioDevicePropertyNominalSampleRate, kAny, r) || r < 8000) return fail("\"" + d.name + "\" has no usable sample rate. Check it in Audio MIDI Setup."); sr = r;
    AudioValueRange q{}; if (get(dev_, kAudioDevicePropertyBufferFrameSizeRange, kAny, q)) { bmin = (long)q.mMinimum; bmax = (long)q.mMaximum; } else { bmin = 64; bmax = 1024; }
    UInt32 want = (UInt32)std::clamp(wantBlock > 0 ? wantBlock : 128L, std::max(bmin, 16L), std::max(bmin, std::min(bmax, 4096L))); set(dev_, kAudioDevicePropertyBufferFrameSize, kAny, want);
    UInt32 got = 0; wait([&] { return get(dev_, kAudioDevicePropertyBufferFrameSize, kAny, got) && got == want; }, 400); if (!got) return fail("\"" + d.name + "\" didn't report its buffer size."); block = got;
    int ni = d.in ? channels(d.in, kIn) : 0; if (d.in && ni < 1) return fail("\"" + d.name + "\" has no input right now. Is it plugged in?");
    for (int i = 0; i < ni; i++) { std::string t = text(d.in, kAudioObjectPropertyElementName, kIn, (UInt32)i + 1); inputs.push_back(t.empty() ? "Input " + std::to_string(i + 1) : t); } if (!ni) inputs.push_back("None");
    input = ni ? std::clamp(wantIn, 0, ni - 1) : 0; in_ch_ = ni ? input : -1; if (!ni) voiceIn = -1; else if (voiceIn < 0 || voiceIn >= ni) voiceIn = input;
    UInt32 st[2] = {1, 2}; get(d.out, kAudioDevicePropertyPreferredChannelsForStereo, kOut, st); int no = channels(d.out, kOut), skip = dev_ != d.out ? channels(d.in, kOut) : 0; if (no < 1) return fail("\"" + d.name + "\" has no output right now. Is it plugged in?");
    out_l_ = skip + std::clamp((int)st[0] - 1, 0, no - 1); out_r_ = no > 1 ? skip + std::clamp((int)st[1] - 1, 0, no - 1) : -1; if (out_r_ == out_l_) out_r_ = -1;
    auto lat = [&](AudioDeviceID x, AudioObjectPropertyScope s) { long n = number(x, kAudioDevicePropertyLatency, s) + number(x, kAudioDevicePropertySafetyOffset, s) + block; auto str = list<AudioStreamID>(x, kAudioDevicePropertyStreams, s); if (str.size()) n += number(str[0], kAudioStreamPropertyLatency, kAny); return n; }; inLat = ni ? lat(d.in, kIn) : 0; outLat = lat(d.out, kOut);
    x_.assign(kMax, 0.f); v_.assign(kMax, 0.f); l_.assign(kMax, 0.f); r_.assign(kMax, 0.f); overloads = 0; load = 0; mach_timebase_info_data_t tb; mach_timebase_info(&tb); tick_ = tb.numer / (double)tb.denom * 1e-9; onPrepare(sr, (int)block);
    if (AudioDeviceCreateIOProcID(dev_, proc, this, &id_) || !id_) return fail("\"" + d.name + "\" wouldn't take audio from Woodshed.");
    for (auto s : kWatch) { auto a = at(s); AudioObjectAddPropertyListener(dev_, &a, changed, this); } watching_ = true;
    go_ = true; if (AudioDeviceStart(dev_, id_)) { go_ = false; return fail("\"" + d.name + "\" wouldn't start. Another app may be holding it, or it was just unplugged."); }
    on_ = true; return true; }
  void close() {
    using namespace ca; go_ = false; if (id_) { AudioDeviceStop(dev_, id_); for (int i = 0; busy_ && i < 500; i++) std::this_thread::sleep_for(std::chrono::milliseconds(1)); AudioDeviceDestroyIOProcID(dev_, id_); id_ = nullptr; }
    if (watching_) { for (auto s : kWatch) { auto a = at(s); AudioObjectRemovePropertyListener(dev_, &a, changed, this); } watching_ = false; }
    if (made_) { AudioHardwareDestroyAggregateDevice(made_); made_ = 0; } dev_ = in_dev_ = out_dev_ = 0; on_ = false; load = 0; }
  std::function<void()> onPanel; void panel() { if (onPanel) onPanel(); } // Mac interfaces have no panel of their own: Audio MIDI Setup opens instead
  std::vector<long> sizes() const { std::vector<long> v; for (long s : {16L, 32L, 48L, 64L, 96L, 128L, 192L, 256L, 384L, 512L, 1024L}) if (s >= bmin && s <= bmax) v.push_back(s); if (block && std::find(v.begin(), v.end(), block) == v.end()) { v.push_back(block); std::sort(v.begin(), v.end()); } return v; }
  ~AudioHost() { close(); }
private:
  static constexpr int kMax = 4096; static constexpr AudioObjectPropertySelector kWatch[] = {kAudioDevicePropertyNominalSampleRate, kAudioDeviceProcessorOverload};
  AudioDeviceID dev_ = 0, made_ = 0, in_dev_ = 0, out_dev_ = 0; AudioDeviceIOProcID id_ = nullptr; bool on_ = false, watching_ = false; std::atomic<bool> go_{false}, busy_{false}; int in_ch_ = -1, out_l_ = 0, out_r_ = 1; double tick_ = 1e-9; std::vector<float> x_, v_, l_, r_;
  static void rate(AudioDeviceID d) { using namespace ca; double r = 0; get(d, kAudioDevicePropertyNominalSampleRate, kAny, r); if (r == 48000) return; bool can = false; for (auto& q : list<AudioValueRange>(d, kAudioDevicePropertyAvailableNominalSampleRates)) can |= q.mMinimum <= 48000 && q.mMaximum >= 48000; if (!can) return;
    set(d, kAudioDevicePropertyNominalSampleRate, kAny, 48000.0); wait([&] { return get(d, kAudioDevicePropertyNominalSampleRate, kAny, r) && r == 48000; }, 2000); }
  // Two boxes run on two clocks. A private aggregate device makes them one, with the output gently stretched to follow the input.
  bool join(const DeviceInfo& d) { using namespace ca; std::string a = text(d.in, kAudioDevicePropertyDeviceUID), b = text(d.out, kAudioDevicePropertyDeviceUID); if (a.empty() || b.empty()) return false;
    auto str = [](const std::string& s) { return CFStringCreateWithCString(nullptr, s.c_str(), kCFStringEncodingUTF8); }; auto num = [](int n) { return CFNumberCreate(nullptr, kCFNumberIntType, &n); };
    auto dict = [] { return CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks); }; auto put = [](CFMutableDictionaryRef m, const char* k, CFTypeRef v) { CFStringRef s = CFStringCreateWithCString(nullptr, k, kCFStringEncodingUTF8); CFDictionarySetValue(m, s, v); CFRelease(s); CFRelease(v); };
    CFMutableArrayRef subs = CFArrayCreateMutable(nullptr, 0, &kCFTypeArrayCallBacks); for (int i = 0; i < 2; i++) { auto s = dict(); put(s, kAudioSubDeviceUIDKey, str(i ? b : a)); put(s, kAudioSubDeviceDriftCompensationKey, num(i)); CFArrayAppendValue(subs, s); CFRelease(s); }
    auto m = dict(); put(m, kAudioAggregateDeviceNameKey, str("Woodshed pair")); put(m, kAudioAggregateDeviceUIDKey, str("app.playwoodshed.pair." + std::to_string(mach_absolute_time()))); put(m, kAudioAggregateDeviceIsPrivateKey, num(1)); put(m, kAudioAggregateDeviceMasterSubDeviceKey, str(a)); put(m, kAudioAggregateDeviceSubDeviceListKey, subs);
    OSStatus e = AudioHardwareCreateAggregateDevice(m, &made_); CFRelease(m); if (e || !made_) { made_ = 0; return false; } dev_ = made_; int wi = channels(d.in, kIn), wo = channels(d.in, kOut) + channels(d.out, kOut); return wait([&] { return channels(dev_, kIn) >= wi && channels(dev_, kOut) >= wo; }, 2000); }
  static OSStatus changed(AudioObjectID, UInt32 n, const AudioObjectPropertyAddress* a, void* me) { auto* h = (AudioHost*)me; if (!h->go_) return noErr;
    for (UInt32 i = 0; i < n; i++) { if (a[i].mSelector == kAudioDeviceProcessorOverload) h->overloads++; double r = 0; if (a[i].mSelector == kAudioDevicePropertyNominalSampleRate && ca::get(h->dev_, kAudioDevicePropertyNominalSampleRate, ca::kAny, r) && std::fabs(r - h->sr) > 1 && h->onReset) h->onReset(); } return noErr; }
  struct Chan { float* p = nullptr; int step = 1, n = 0; };
  static Chan find(const AudioBufferList* l, int c) { if (c >= 0) for (UInt32 i = 0; i < l->mNumberBuffers; i++) { auto& b = l->mBuffers[i]; int k = (int)b.mNumberChannels; if (c < k) return b.mData ? Chan{(float*)b.mData + c, k, (int)(b.mDataByteSize / 4 / k)} : Chan{}; c -= k; } return {}; }
  static OSStatus proc(AudioObjectID, const AudioTimeStamp*, const AudioBufferList* in, const AudioTimeStamp*, AudioBufferList* out, const AudioTimeStamp*, void* me) { ((AudioHost*)me)->tick(in, out); return noErr; }
  void tick(const AudioBufferList* in, AudioBufferList* out) { // Core Audio's real-time thread
    busy_ = true; struct Done { std::atomic<bool>& b; ~Done() { b = false; } } done{busy_}; for (UInt32 i = 0; i < out->mNumberBuffers; i++) if (out->mBuffers[i].mData) memset(out->mBuffers[i].mData, 0, out->mBuffers[i].mDataByteSize); if (!go_) return;
    uint64_t t = mach_absolute_time(); Chan a = find(in, in_ch_), m = find(in, voiceIn), l = find(out, out_l_), r = find(out, out_r_); int n = l.n; if (!l.p || n < 1) return;
    for (int at = 0; at < n; at += kMax) { int k = std::min(kMax, n - at); for (int i = 0; i < k; i++) { x_[i] = a.p && at + i < a.n ? a.p[(at + i) * a.step] : 0.f; v_[i] = m.p && at + i < m.n ? m.p[(at + i) * m.step] : 0.f; } onAudio(x_.data(), l_.data(), r_.data(), k);
      if (r.p) for (int i = 0; i < k; i++) { l.p[(at + i) * l.step] = l_[i]; if (at + i < r.n) r.p[(at + i) * r.step] = r_[i]; } else for (int i = 0; i < k; i++) l.p[(at + i) * l.step] = .5f * (l_[i] + r_[i]); }
    float u = (float)((mach_absolute_time() - t) * tick_ * sr / n), o = load; load = u > o ? u : o + (u - o) * .02f; }
};
} // namespace ws
