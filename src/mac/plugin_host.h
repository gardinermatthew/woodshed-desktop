// Inside a plugin the music program owns the sound device, so there's nothing to open: it just calls us.
#pragma once
#include <atomic>
#include <functional>
#include <string>
#include <vector>
namespace ws {
struct DeviceInfo { std::string name; bool fallback = false, needsMic = false; };
inline constexpr const char *kNoDevice = "", *kFallback = "";
inline std::vector<DeviceInfo> listDevices() { return {}; }
inline const DeviceInfo* chooseDevice(const std::vector<DeviceInfo>& d, const std::string&) { return &d[0]; }
class AudioHost { public:
  std::function<void(double, int)> onPrepare; std::function<void(const float*, float*, float*, int)> onAudio; std::function<void()> onReset;
  std::atomic<int> overloads{0}; std::atomic<float> load{0}; double sr = 48000; long block = 0, inLat = 0, outLat = 0, bpref = 0; int input = 0, voiceIn = -1; const float* voice() const { return nullptr; } std::string name = "In your song"; std::vector<std::string> inputs; std::atomic<bool> on{false};
  bool running() const { return on; } bool open(const DeviceInfo&, int, long, std::string&) { return on; } void close() {} void panel() {} std::vector<long> sizes() const { return {}; } };
}
