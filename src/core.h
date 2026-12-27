// Woodshed Desktop - the settings, and the messages between the page and the audio engine. Shared by the Windows and Mac apps:
// include the system's audio host first (it defines AudioHost, DeviceInfo, listDevices, chooseDevice), then fill in plat::.
#pragma once
#include "channel.h"
#include "dsp.h"
#include "wavfile.h"
#pragma push_macro("YES")
#pragma push_macro("NO")
#undef YES // Apple's headers claim these words, and NAM has its own use for them
#undef NO
#include "NAM/activations.h"
#include "NAM/get_dsp.h"
#pragma pop_macro("NO")
#pragma pop_macro("YES")
#include "json.hpp"
#include <chrono>
#include <ctime>
#include <deque>
#include <iostream>
#include <map>
#include <mutex>
#include <thread>
using json = nlohmann::json; namespace fs = std::filesystem; using namespace ws;

enum { T_METER = 1, T_REOPEN, T_SAVE };
struct Plat { // what each app provides. Everything is called on the window's thread, except run()
  virtual ~Plat() = default;
  virtual void post(const std::string& json) = 0; // to the page
  virtual void run(std::function<void()> f) = 0; // later, on the window's thread
  virtual void after(int id, int ms) = 0; // calls timer(id) once; asking again starts the wait over
  virtual std::pair<const uint8_t*, size_t> builtin(const std::string& name) = 0; // a file packed into the app
  virtual bool mic(std::string&) { return true; } // may we listen to the input?
  virtual std::string pick(bool amp) = 0; virtual void reveal(const fs::path& folder) = 0; virtual void browse(const std::string& url) = 0;
  virtual void fullscreen() {} virtual void theme(bool, long) {} virtual void extOpen(const std::string&) {} virtual void extClose() {} virtual void extSend(const std::string&) {}
};
static void nap(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static int64_t steadyNs() { return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static std::string u8(const fs::path& p) { auto s = p.u8string(); return std::string(s.begin(), s.end()); }
static fs::path fromU8(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
struct Sel { std::string kind, path; }; // kind: a built-in id, or "file"
static const std::pair<const char*, const char*> kHeads[] = {{"clean", "Clean"}, {"edge", "Edge"}, {"crunch", "Crunch"}, {"lead", "Lead"}, {"clean0", "Old Clean"}, {"crunch0", "Old Crunch"}, {"lead0", "Old Lead"}, {"none", "No amp"}}; // the first four are captures of real amps, in the order of enum Real
static const std::pair<const char*, const char*> kCabs[] = {{"cab112", "1x12 open back"}, {"cab212", "2x12"}, {"cab412", "4x12 closed back"}, {"rotary", "Rotary speaker"}};
static const std::pair<const char*, const char*> kKits[] = {{"studio", "Studio"}, {"vintage", "Vintage big kick"}, {"heavy", "Heavy rock"}, {"club", "Jazz club"}, {"brushes", "Brushes"}, {"junk", "Junkyard"}, {"lofi", "Lo-fi tape"}, {"cajon", "Cajon and hands"}, {"box", "80s beat box"}, {"dance", "90s dance machine"}};
// an https page on YouTube or Instagram. signIn also allows the pages those sites send you to when you log in
static bool videoSite(const std::string& u, bool signIn) { if (u.rfind("https://", 0) != 0) return false; auto e = u.find_first_of("/?#", 8); std::string h = u.substr(8, e == std::string::npos ? e : e - 8); if (h.find_first_of("@:\\") != std::string::npos) return false; for (auto& c : h) if (c >= 'A' && c <= 'Z') c += 32;
  auto on = [&](const char* d) { std::string x(d); return h == x || (h.size() > x.size() && h.compare(h.size() - x.size() - 1, std::string::npos, "." + x) == 0); }; return on("youtube.com") || on("instagram.com") || (signIn && (on("facebook.com") || on("accounts.google.com") || on("consent.google.com"))); }

extern "C" int stb_vorbis_decode_memory(const unsigned char* mem, int len, int* channels, int* rate, short** out);
struct Core { // one rig: its sound, its settings and its page. The apps have one; a plugin has one per track
Plat& plat; explicit Core(Plat& p) : plat(p) {} Core(const Core&) = delete; ~Core() { g_live.reset(); while (g_loaders) nap(2); }
std::shared_ptr<int> g_live = std::make_shared<int>(0); std::atomic<int> g_loaders{0}; // files load off to the side: a closed rig waits for them, and ignores what they bring
template <class T, class F> void hand(T* t, F f) { plat.run([t, f, live = std::weak_ptr<int>(g_live)] { std::unique_ptr<T> q(t); if (!live.expired()) f(std::move(q)); }); g_loaders--; }
bool g_headless = false, g_plugin = false; /* a plugin keeps its settings in the song, and only borrows the app's presets and files */ Rig g_rig; AudioHost g_asio; fs::path g_data, g_music;

// ---------- what the player has chosen (saved to rig.json) ----------
struct Settings { std::string driver; int input = 0, voiceIn = -1; long buffer = 0; Sel amp{"crunch", ""}, cab{"cab412", ""}; std::vector<std::string> amps, cabs; json presets = json::object(); std::string preset, kit = "studio"; json drums = nullptr; } S;
std::string g_err, g_modelNote; bool g_loading = false; int g_loadId = 0;

void emit(const json& j) { std::string s = j.dump(-1, ' ', false, json::error_handler_t::replace); if (g_headless) { std::cout << s << "\n" << std::flush; } else plat.post(s); }
void say(const std::string& t, bool bad = false) { emit({{"ev", "msg"}, {"text", t}, {"bad", bad}}); }
json boardIds() { json a = json::array(); uint64_t b = g_rig.board.want; for (int i = 0; i < 15; i++) { int d = (int)(b >> (4 * i) & 15); if (d == PD_END) break; a.push_back(d == PD_ROW ? "row" : kPeds[d].id); } return a; }
void setBoard(const json& a) { // each pedal at most once, and the row break exactly once
  if (!a.is_array()) return; std::vector<int> o; for (auto& e : a) { if (!e.is_string()) continue; std::string s = e; int d = s == "row" || s == "amp" /* before 0.6 */ ? PD_ROW : -1; for (int i = 0; i < PD_COUNT; i++) if (s == kPeds[i].id) d = i; if (d >= 0 && std::find(o.begin(), o.end(), d) == o.end()) o.push_back(d); }
  if (std::find(o.begin(), o.end(), (int)PD_ROW) == o.end()) o.push_back(PD_ROW); g_rig.board.want = Board::pack(o); }
// Before 0.7 reverb was a setting. Turn it into the reverb pedal so older presets keep their space.
void migrate(json& q, json board) { json& p = q["params"]; if (!p.is_object() || p.contains("lantern.on")) return; bool on = p.value("reverbOn", 0.0) > .5; p["lantern.on"] = on ? 1 : 0; if (!on) return;
  p["lantern.mix"] = std::min(10.0, p.value("reverbMix", 18.0) * .14); p["lantern.decay"] = p.value("reverbSize", 4.0); p["lantern.type"] = 2; p["lantern.voice"] = 1; json b = q.contains("board") ? q["board"] : board; if (std::find(b.begin(), b.end(), "lantern") == b.end()) b.push_back("lantern"); q[q.contains("board") ? "board" : "addBoard"] = b; }
// ---------- vocals: a mic through the Woodshed Vocal strip, mixed in after the looper ----------
Channel g_voice; std::atomic<bool> g_singing{false}; std::atomic<float> g_voiceLevel{0}; std::vector<float> vbuf_; float vk_ = 0;
void sing(const float*, int n) { // [audio]
  const float* m = g_asio.voice(); float want = g_singing && m ? db2lin(g_voiceLevel) : 0.f; g_rig.onlyVoice = g_singing && g_asio.voiceIn == g_asio.input && m; if ((want == 0 && vk_ < 1e-5f) || !m || n > (int)vbuf_.size()) { if (want == 0) vk_ = 0; return; } if (vk_ == 0) g_voice.wipe();
  for (int i = 0; i < n; i++) vbuf_[i] = std::isfinite(m[i]) ? m[i] : 0.f; const float* in[1] = {vbuf_.data()}; float* out[1] = {vbuf_.data()}; g_voice.process(in, out, 1, n); float k = 1 - expf((float)(-1 / (.01 * g_asio.sr))); for (int i = 0; i < n; i++) { vk_ += (want - vk_) * k; float v = vbuf_[i] * vk_; vbuf_[i] = std::isfinite(v) ? v : 0.f; } g_rig.voice = vbuf_.data(); }
int voiceInput() const { return g_asio.running() ? g_asio.voiceIn : S.voiceIn; } // left alone (-1), it's the jack the guitar isn't in
json voiceState() { json p; for (int i = 0; i < C_COUNT; i++) p[kChan[i].id] = std::round(g_voice.p[i].load() * 1000) / 1000; return {{"on", g_singing.load()}, {"input", voiceInput()}, {"level", g_voiceLevel.load()}, {"p", p}}; }
void voiceSet(const std::string& id, double v) { if (std::isfinite(v)) for (int i = 0; i < C_COUNT; i++) if (id == kChan[i].id) g_voice.p[i] = std::clamp((float)v, kChan[i].lo, kChan[i].hi); }

json snapshot() { json p; for (int i = 0; i < P_COUNT; i++) if (kParams[i].id[0]) p[kParams[i].id] = std::round(g_rig.p[i].load() * 100) / 100; return {{"params", p}, {"board", boardIds()}, {"amp", {{"kind", S.amp.kind}, {"path", S.amp.path}}}, {"cab", {{"kind", S.cab.kind}, {"path", S.cab.path}}}}; }
void save() { if (g_plugin) return;
  json j = snapshot(); j["driver"] = S.driver; j["input"] = S.input; j["buffer"] = S.buffer; j["amps"] = S.amps; j["cabs"] = S.cabs; j["presets"] = S.presets; j["preset"] = S.preset; j["kit"] = S.kit; j["drums"] = S.drums; j["voice"] = voiceState(); j["voice"].erase("on"); j["voice"]["input"] = S.voiceIn; // always starts switched off: an open mic by loud speakers howls
 
  auto tmp = g_data / "rig.tmp"; { std::ofstream f(tmp, std::ios::binary | std::ios::trunc); f << j.dump(1, ' ', false, json::error_handler_t::replace); if (!f.good()) return; } std::error_code e; fs::rename(tmp, g_data / "rig.json", e); }
void saveSoon() { plat.after(T_SAVE, 600); }
void setParam(const std::string& id, double v) { if (!std::isfinite(v) || id.empty()) return; for (int i = 0; i < P_COUNT; i++) if (id == kParams[i].id) g_rig.p[i] = std::clamp((float)v, kParams[i].lo, kParams[i].hi); }

json state() {
  json j = snapshot(); j["ev"] = "state"; if (!g_plugin) j["voice"] = voiceState(); j["on"] = g_asio.running(); j["err"] = g_err; j["driver"] = g_asio.running() ? g_asio.name : S.driver; j["input"] = S.input; j["loading"] = g_loading; j["note"] = g_modelNote; j["tuner"] = g_rig.tuner.load(); j["recording"] = g_rig.recording.load(); j["preset"] = S.preset;
  j["drivers"] = json::array(); for (auto& d : listDevices()) j["drivers"].push_back(d.name); j["inputs"] = g_asio.inputs; j["presets"] = json::array(); for (auto& [k, v] : S.presets.items()) j["presets"].push_back(k);
  auto lib = [](auto& builtin, auto& files) { json a = json::array(); for (auto& [id, n] : builtin) a.push_back({{"kind", id}, {"name", n}}); for (auto& f : files) a.push_back({{"kind", "file"}, {"path", f}, {"name", u8(fromU8(f).stem())}}); return a; };
  j["amps"] = lib(kHeads, S.amps); j["cabs"] = lib(kCabs, S.cabs); j["ranges"] = json::object(); for (auto& q : kParams) if (q.id[0]) j["ranges"][q.id] = {q.lo, q.hi, q.def};
  if (g_asio.running()) { j["sr"] = g_asio.sr; j["buffer"] = g_asio.block; j["sizes"] = g_asio.sizes(); j["inMs"] = g_asio.inLat * 1000.0 / g_asio.sr; j["outMs"] = g_asio.outLat * 1000.0 / g_asio.sr; } else { j["buffer"] = S.buffer; j["sizes"] = json::array(); }
  return j; }
void pushState() { emit(state()); }

// ---------- amps and cabs ----------
struct Loaded { int id; Sel sel; std::unique_ptr<Amp> amp; std::string err; double sr; int block; };
std::map<int, json> g_real; // parsed captures of the built-in amps
void fitAmp(Amp& a) { // [ui] audio isn't using this amp yet
  if (a.model && a.real >= 0) { size_t c = Amp::copies(g_rig.sr, 48000) - 1; if (a.more.size() > c) a.more.resize(c); while (a.more.size() < c) a.more.push_back(nam::get_dsp(g_real[a.real])); }
  a.fit(g_rig.sr, g_rig.maxBlock); }
std::unique_ptr<Amp> headAmp(const std::string& id) { auto a = std::make_unique<Amp>(); int k = R_CRUNCH; for (int i = 0; i < (int)std::size(kHeads); i++) if (id == kHeads[i].first) k = i;
  if (k < R_COUNT) try { if (!g_real.count(k)) { auto [d, n] = plat.builtin("AMP_" + std::string(kHeads[k].first)); if (d) g_real[k] = json::parse(d, d + n); } a->model = nam::get_dsp(g_real.at(k)); a->real = k; } catch (...) { a->model.reset(); g_real.erase(k); }
  if (!a->model) { static const int old[] = {V_CLEAN, V_CLEAN, V_CRUNCH, V_LEAD, V_CLEAN, V_CRUNCH, V_LEAD, V_CLEAN}; a->head.setup(old[k], g_rig.sr); a->thru = id == "none"; }
  fitAmp(*a); return a; }
void giveAmp(std::unique_ptr<Amp> a) { g_rig.amp.offer(std::move(a)); if (!g_asio.running()) g_rig.amp.force(); }
void chooseAmp(Sel sel) {
  int id = ++g_loadId; g_modelNote.clear();
  if (sel.kind != "file") { S.amp = sel; g_loading = false; giveAmp(headAmp(sel.kind)); return; }
  g_loading = true; double sr = g_rig.sr; int bl = g_rig.maxBlock; // big captures take a moment, so load off to the side while the old amp keeps playing
  g_loaders++; std::thread([=, this] { auto* L = new Loaded{id, sel, nullptr, "", sr, bl};
    try { auto a = std::make_unique<Amp>(); a->model = nam::get_dsp(fromU8(sel.path));
      if (!a->model || a->model->NumInputChannels() != 1 || a->model->NumOutputChannels() != 1) throw std::runtime_error("not a mono amp capture");
      a->norm = a->model->HasLoudness() ? db2lin(std::clamp((float)(-22 - a->model->GetLoudness()), -30.f, 30.f)) : 1.f; a->fit(sr, bl); L->amp = std::move(a); }
    catch (const std::exception& e) { L->err = e.what(); } catch (...) { L->err = "unknown problem"; }
    hand(L, [this](std::unique_ptr<Loaded> q) { ampLoaded(std::move(q)); }); }).detach(); }
void ampLoaded(std::unique_ptr<Loaded> L) {
  if (L->id != g_loadId) return; g_loading = false;
  if (L->err.size()) { std::erase(S.amps, L->sel.path); say("Couldn't load " + u8(fromU8(L->sel.path).filename()) + ". It doesn't look like a working .nam capture.", true); if (S.amp.path == L->sel.path) { chooseAmp({"crunch", ""}); } pushState(); return; }
  if (L->sr != g_rig.sr || L->block != g_rig.maxBlock) fitAmp(*L->amp);
  double want = L->amp->model->GetExpectedSampleRate(); if (want > 0 && std::fabs(want - g_rig.sr) > 1) g_modelNote = "This capture was made at " + std::to_string((int)want) + " Hz but the interface is running at " + std::to_string((int)g_rig.sr) + " Hz, so it won't sound right. Set the interface to match.";
  S.amp = L->sel; if (std::find(S.amps.begin(), S.amps.end(), L->sel.path) == S.amps.end()) S.amps.push_back(L->sel.path);
  giveAmp(std::move(L->amp)); saveSoon(); pushState(); }
bool chooseCab(Sel sel) {
  std::vector<float> h; if (sel.kind == "file") { double sr = 0; std::string e; if (!readWav(fromU8(sel.path), h, sr, e)) { std::erase(S.cabs, sel.path); say(e, true); if (S.cab.path == sel.path) chooseCab({"cab412", ""}); return false; }
    if (h.size() > (size_t)sr) h.resize((size_t)sr); h = finishIR(resampleIR(h, sr, g_rig.sr), g_rig.sr); if (std::find(S.cabs.begin(), S.cabs.end(), sel.path) == S.cabs.end()) S.cabs.push_back(sel.path); }
  else { int w = 2; for (int i = 0; i < 4; i++) if (sel.kind == kCabs[i].first) w = i; auto [d, n] = plat.builtin("CAB_" + std::string(kCabs[w].first)); if (d && w < 3) { h.resize(n / 4); std::memcpy(h.data(), d, h.size() * 4); h = finishIR(resampleIR(h, 96000, g_rig.sr), g_rig.sr); } else h = builtinCab(w, g_rig.sr); }
  auto c = std::make_unique<Cab>(); c->setup(h); c->rotary = sel.kind == "rotary"; g_rig.cab.offer(std::move(c)); if (!g_asio.running()) g_rig.cab.force(); S.cab = sel; return true; }

// ---------- drums ----------
struct KitLoaded { int id; bool perc; std::unique_ptr<DrumKit> kit; }; int g_kitId = 0; bool g_kitBusy = false;
void loadKit(const std::string& name) { // unpacking takes a moment, so do it off to the side while the old kit keeps playing
  bool perc = name == "perc"; int id = perc ? 0 : ++g_kitId; if (!perc) g_kitBusy = true; auto a = plat.builtin("KIT_" + name), b = plat.builtin("KITX_" + name);
  g_loaders++; std::thread([=, this] { auto* L = new KitLoaded{id, perc, nullptr}; if (a.first && b.first) { int ch = 0, sr = 0; short* o = nullptr; int n = stb_vorbis_decode_memory(a.first, (int)a.second, &ch, &sr, &o); if (n > 0 && ch == 2) { auto k = std::make_unique<DrumKit>(); k->x.assign(o, o + (size_t)n * 2); if (k->index((const int32_t*)b.first, b.second / 4)) L->kit = std::move(k); } free(o); }
    hand(L, [this](std::unique_ptr<KitLoaded> q) { kitLoaded(std::move(q)); }); }).detach(); }
json drumState() { json k = json::array(); for (auto& [id, n] : kKits) k.push_back({{"id", id}, {"name", n}}); return {{"ev", "drums"}, {"kits", k}, {"kit", S.kit}, {"busy", g_kitBusy}, {"data", S.drums}}; }
void kitLoaded(std::unique_ptr<KitLoaded> L) { if (!L->perc && L->id != g_kitId) return; if (!L->perc) g_kitBusy = false; if (!L->kit) say("That drum kit couldn't be loaded.", true); else { auto& s = L->perc ? g_rig.drums.perc : g_rig.drums.kit; s.offer(std::move(L->kit)); if (!g_asio.running()) s.force(); } emit(drumState()); }
std::unique_ptr<DrumProg> readProg(const json& j) { // {bars:[{t:ticks,h:[[tick,voice,strength],...]}],order:[...],loop,start,now}
  auto p = std::make_unique<DrumProg>(); for (auto& b : j.at("bars")) { DrumProg::Bar q; q.ticks = std::clamp(b.at("t").get<int>(), 24, 1536); for (auto& h : b.at("h")) { DrumProg::Hit x{h.at(0).get<int>(), (uint8_t)std::clamp(h.at(1).get<int>(), 0, DV_COUNT - 1), std::clamp(h.at(2).get<float>(), 0.f, 1.f)}; if (x.tick >= 0 && x.tick < q.ticks) q.hits.push_back(x); }
    std::stable_sort(q.hits.begin(), q.hits.end(), [](auto& a, auto& c) { return a.tick < c.tick; }); if (q.hits.size() > 512) q.hits.resize(512); p->bars.push_back(std::move(q)); if (p->bars.size() > 4000) throw std::runtime_error("too long"); }
  for (auto& o : j.at("order")) { int i = o; if (i < 0 || i >= (int)p->bars.size()) throw std::runtime_error("bad bar"); p->order.push_back(i); if (p->order.size() > 20000) throw std::runtime_error("too long"); } if (p->order.empty()) throw std::runtime_error("nothing to play");
  p->loop = j.value("loop", 0); p->start = j.value("start", 0); p->now = j.value("now", false); return p; }

// ---------- recording ----------
std::thread g_recThread; std::atomic<bool> g_recRun{false}; fs::path g_lastTake;
void recStop(bool tell = true) {
  if (!g_recRun) return; g_rig.recording = false; nap(60); g_recRun = false; if (g_recThread.joinable()) g_recThread.join();
  if (tell) { int d = g_rig.recDropped; say(d ? "Saved, but the disk fell behind and the take has a gap." : "Saved to " + u8(g_lastTake), d > 0); } }
void recStart() {
  if (!g_asio.running()) { say("Turn the rig on first.", true); return; } if (g_recRun) return;
  std::error_code e; fs::create_directories(g_music, e); time_t t = time(0); char n[64]; strftime(n, sizeof n, "Take %Y-%m-%d %H-%M-%S", localtime(&t)); g_lastTake = g_music / (std::string(n) + ".wav"); auto di = g_music / (std::string(n) + " (dry).wav");
  auto w = std::make_shared<WavWriter>(), d = std::make_shared<WavWriter>(); if (!w->open(g_lastTake, 2, (uint32_t)g_asio.sr) || !d->open(di, 1, (uint32_t)g_asio.sr)) { say("Couldn't create a recording in " + u8(g_music), true); return; }
  g_rig.recDry.r = g_rig.recDry.w.load(); g_rig.recWet.r = g_rig.recWet.w.load(); g_rig.recDropped = 0; g_recRun = true; g_rig.recording = true;
  g_recThread = std::thread([this, w, d] { std::vector<float> b(16384); int k = 0; auto drain = [&] { size_t n; while ((n = g_rig.recWet.pop(b.data(), b.size()))) w->write(b.data(), n); while ((n = g_rig.recDry.pop(b.data(), b.size()))) d->write(b.data(), n); };
    while (g_recRun) { drain(); if (++k % 25 == 0) { w->sync(); d->sync(); } nap(40); } drain(); w->close(); d->close(); }); }

// ---------- power ----------
void refit() { // audio is stopped: rebuild everything for the new rate and block size
  if (g_rig.amp.next.load()) g_rig.amp.force(); if (g_rig.amp.live) { if (g_rig.amp.live->model) fitAmp(*g_rig.amp.live); else g_rig.amp.force(), g_rig.amp.offer(headAmp(S.amp.kind)), g_rig.amp.force(); } g_rig.cab.collect(); chooseCab(S.cab); g_rig.cab.force(); }
void powerOff() { recStop(); g_asio.close(); g_rig.amp.force(); g_rig.cab.force(); g_rig.drums.kit.force(); g_rig.drums.perc.force(); g_rig.drums.rest(); }
bool powerOn() {
  powerOff(); g_err.clear(); auto ds = listDevices(); if (ds.empty()) { g_err = kNoDevice; return false; }
  const DeviceInfo* d = chooseDevice(ds, S.driver); if (d->needsMic && !plat.mic(g_err)) return false; // Mac: asks the player, and turns the rig on once they allow it
  g_asio.voiceIn = S.voiceIn >= 0 ? S.voiceIn : S.input == 0 ? 1 : 0; bool ok = g_asio.open(*d, S.input, S.buffer > 0 ? S.buffer : 128, g_err);
  if (ok && !d->fallback) { S.driver = d->name; S.input = g_asio.input; saveSoon(); }
  if (ok && d->fallback && S.driver != d->name) say(kFallback); return ok; }


// ---------- commands from the Rig tab ----------
void apply(json q) { // a preset; ones saved before pedals existed load with every pedal off
  for (const char* k : {"loop.level", "loop.smooth", "loop.fade", "loop.keep", "loop.half", "loop.rev"}) q["params"].erase(k); for (int i = P_DR_LEVEL; i <= P_DR_SYNC; i++) q["params"].erase(kParams[i].id); // the loop you're playing over stays as it is
  migrate(q, boardIds()); if (q.contains("addBoard")) setBoard(q["addBoard"]);
  if (q.contains("board")) setBoard(q["board"]); else for (int d = 0; d < PD_COUNT; d++) for (int k = 0; k < PD_SLOTS; k++) if (std::string(kPeds[d].k[k].id).find(".on") != std::string::npos) g_rig.p[P_PEDS + d * PD_SLOTS + k] = 0;
  for (auto& [k, v] : q.at("params").items()) if (v.is_number()) setParam(k, v); auto sel = [](const json& a) { return Sel{a.value("kind", ""), a.value("path", "")}; };
  Sel a = sel(q.at("amp")), c = sel(q.at("cab")); if (a.kind != S.amp.kind || a.path != S.amp.path) chooseAmp(a); if (c.kind != S.cab.kind || c.path != S.cab.path) chooseCab(c); }
void command(const std::string& text) {
  try { json j = json::parse(text); std::string c = j.value("cmd", "");
    if (c == "set") { setParam(j.at("id"), j.at("v").get<double>()); saveSoon(); return; }
    if (c == "loop") { std::string d = j.value("do", ""); int b = d == "main" ? Looper::MAIN : d == "stop" ? Looper::STOP : d == "undo" ? Looper::UNDO : d == "clear" ? Looper::CLEAR : 0; if (!g_asio.running()) say("Turn the rig on first.", true); else if (b) g_rig.loop.press |= b; return; }
    if (c == "board") { setBoard(j.at("order")); saveSoon(); return; }
    if (c == "drums.prog") { if (j.contains("bpm")) g_rig.drums.bpm = std::clamp(j["bpm"].get<int>(), 30, 300); g_rig.drums.offer(readProg(j)); if (j.value("play", false)) { if (!g_asio.running()) { powerOn(); pushState(); } if (g_asio.running()) g_rig.drums.play = true; } return; }
    if (c == "voice.hello") { emit(chanInfo()); pushState(); return; }
    if (c == "voice.set") { voiceSet(j.at("id"), j.at("v")); saveSoon(); return; }
    if (c == "voice.level") { g_voiceLevel = std::clamp(j.value("v", 0.f), -40.f, 12.f); saveSoon(); return; }
    if (c == "clock") { emit({{"ev", "clock"}, {"id", j.value("id", 0)}, {"t", steadyNs() / 1e6}}); return; } // lets a page compare its clock with ours
    if (c == "drums.stop") { g_rig.drums.play = false; return; }
    if (c == "drums.bpm") { g_rig.drums.bpm = std::clamp(j.at("v").get<int>(), 30, 300); return; }
    if (c == "drums.hit") { if (!g_asio.running()) { powerOn(); pushState(); } g_rig.drums.tap = 1 + std::clamp(j.at("voice").get<int>(), 0, DV_COUNT - 1) + 256 * std::clamp((int)(j.value("vel", .8) * 100), 1, 100); return; }
    if (c == "drums.save") { S.drums = j.at("data"); saveSoon(); return; }
    if (c == "drums.kit") { std::string k = j.at("id"); for (auto& q : kKits) if (k == q.first) { S.kit = k; loadKit(k); saveSoon(); emit(drumState()); } return; }
    if (c == "hello") { pushState(); emit(drumState()); return; }
    if (c == "ext.open") { if (std::string u = j.at("url"); videoSite(u, false)) { if (g_headless) emit({{"ev", "ext"}, {"m", {{"opened", u}}}}); else plat.extOpen(u); }; return; } if (c == "ext.close") { if (!g_headless) plat.extClose(); return; }
    if (c == "ext.send") { if (!g_headless) plat.extSend(j.at("m").dump()); return; }
    if (c == "fullscreen") { if (!g_headless) plat.fullscreen(); return; }
    if (c == "theme") { std::string h = j.value("bar", ""); long v = h.size() == 7 && h[0] == '#' ? std::stol(h.substr(1), nullptr, 16) : -1; if (!g_headless) plat.theme(j.value("dark", true), v); return; } // the title bar matches the sidebar
    if (c == "power") { if (j.value("on", false)) powerOn(); else { g_err.clear(); powerOff(); } }
    else if (c == "device") { if (j.contains("driver")) { S.driver = j["driver"]; S.input = 0; S.buffer = 0; S.voiceIn = -1; } if (j.contains("input")) S.input = j["input"]; if (j.contains("buffer")) S.buffer = j["buffer"]; if (g_asio.running() || !g_err.empty()) powerOn(); saveSoon(); }
    else if (c == "panel") { if (g_asio.running()) g_asio.panel(); return; }
    else if (c == "voice.on") { g_singing = j.value("on", false); if (g_singing && !g_asio.running()) powerOn(); }
    else if (c == "voice.input") { S.voiceIn = j.at("i"); saveSoon(); if (g_asio.running()) powerOn(); }
    else if (c == "voice.preset") { int n = j.at("i"); if (n < 0 || n >= (int)chanPresets().size()) return; for (int i = 0; i < C_COUNT; i++) g_voice.p[i] = kChan[i].def; for (auto& v : chanPresets()[n].v) g_voice.p[v.first] = v.second; saveSoon(); }
    else if (c == "tuner") g_rig.tuner = j.value("on", false);
    else if (c == "rec") { if (j.value("on", false)) recStart(); else recStop(); }
    else if (c == "folder") { std::error_code e; fs::create_directories(g_music, e); if (!g_headless) plat.reveal(g_music); return; }
    else if (c == "tones") { if (!g_headless) plat.browse("https://www.tone3000.com/"); return; }
    else if (c == "amp" || c == "cab") { bool amp = c == "amp"; Sel s{j.value("kind", ""), j.value("path", "")}; auto& lib = amp ? S.amps : S.cabs;
      if (s.kind == "pick") { s.path = plat.pick(amp); s.kind = "file"; if (s.path.empty()) { pushState(); return; } }
      else if (s.kind == "file" && std::find(lib.begin(), lib.end(), s.path) == lib.end()) return; // the page can only use files the player picked
      if (amp) chooseAmp(s); else chooseCab(s); saveSoon(); }
    else if (c == "forget") { std::string p = j.at("path"); if (S.amp.path == p) chooseAmp({"crunch", ""}); if (S.cab.path == p) chooseCab({"cab412", ""}); std::erase(S.amps, p); std::erase(S.cabs, p); saveSoon(); }
    else if (c == "preset.save") { std::string n = j.at("name"); if (n.empty() || n.size() > 80) return; S.presets[n] = snapshot(); S.preset = n; saveSoon(); }
    else if (c == "preset.load") { std::string n = j.at("name"); if (S.presets.contains(n)) { apply(S.presets[n]); S.preset = n; saveSoon(); } }
    else if (c == "preset.delete") { std::string n = j.at("name"); S.presets.erase(n); if (S.preset == n) S.preset.clear(); saveSoon(); }
    else return;
    pushState();
  } catch (const std::exception&) { /* ignore anything malformed */ } }

void meter() { g_rig.amp.collect(); g_rig.cab.collect(); g_rig.drums.collect(); if (!g_asio.running()) return;
  auto db = [](std::atomic<float>& a) { float v = a.exchange(0); return v > 1e-5f ? std::round(200 * std::log10(v)) / 10 : -100.f; };
  json j = {{"ev", "meter"}, {"in", db(g_rig.inPeak)}, {"out", db(g_rig.outPeak)}, {"load", std::round(g_asio.load * 1000) / 10}, {"drops", g_asio.overloads.load()}}; auto& L = g_rig.loop; j["loop"] = {{"st", L.state.load()}, {"pos", L.pos.load()}, {"len", L.len.load()}, {"layers", L.layers.load()}, {"undo", L.undo.load()}, {"max", Looper::SECONDS}, {"wait", g_rig.loopWaits.load()}}; auto& D = g_rig.drums; if (g_singing) j["voice"] = {{"vu", std::round(g_voice.vuOut * 10) / 10}, {"gr", std::round(g_voice.gr * 10) / 10}, {"peak", std::round(g_voice.peak * db2lin(g_voiceLevel) * 100) / 100}}; j["drums"] = {{"on", D.playing.load()}, {"i", D.index.load()}, {"at", D.beatPos.load()}, {"n", D.bars.load()}, {"hit", D.lit.exchange(0)}, {"bpm", D.bpm.load()}}; if (Drums::Clock c; D.playing && D.clock(c)) { j["drums"]["ck"] = {{"t", c.ns / 1e6}, {"q", c.q}, {"len", c.len}, {"spq", c.spq}, {"lat", g_asio.outLat / g_asio.sr}}; j["drums"]["n"] = c.bar; } if (g_rig.tuner) j["hz"] = findPitch(g_rig); emit(j); }

void restore() {
  try { std::ifstream f(g_data / "rig.json", std::ios::binary); if (f) { json j = json::parse(f); if (g_plugin) j["params"] = json::object(); migrate(j, boardIds()); if (j.contains("addBoard")) setBoard(j["addBoard"]); S.driver = j.value("driver", ""); S.input = j.value("input", 0); S.buffer = j.value("buffer", 0); S.amps = j.value("amps", S.amps); S.cabs = j.value("cabs", S.cabs); S.presets = j.value("presets", json::object()); S.preset = j.value("preset", ""); S.kit = j.value("kit", "studio"); if (j.contains("voice") && !g_plugin) try { auto& q = j["voice"]; S.voiceIn = q.value("input", -1); g_voiceLevel = std::clamp(q.value("level", 0.f), -40.f, 12.f); for (auto& [k, v] : q.at("p").items()) if (v.is_number()) voiceSet(k, v); } catch (...) {} if (g_plugin) { S.preset.clear(); throw 0; } if (j.contains("drums")) S.drums = j["drums"];
      for (auto& [k, v] : j.at("params").items()) if (v.is_number()) setParam(k, v); if (j.contains("board")) setBoard(j["board"]); S.amp = {j["amp"].value("kind", "crunch"), j["amp"].value("path", "")}; S.cab = {j["cab"].value("kind", "cab412"), j["cab"].value("path", "")}; } } catch (...) {}
  Sel a = S.amp; giveAmp(headAmp(a.kind)); if (a.kind == "file") chooseAmp(a); chooseCab(S.cab); { bool ok = false; for (auto& k : kKits) ok |= S.kit == k.first; if (!ok) S.kit = "studio"; } if (!g_plugin) { loadKit("perc"); loadKit(S.kit); } }

void reopen() { if (!g_asio.running()) return; long pref = g_asio.bpref; S.buffer = g_asio.block; powerOn(); // the player changed the size in the driver's own panel: follow it
  if (g_asio.running() && g_asio.bpref != pref && g_asio.block != g_asio.bpref) { S.buffer = g_asio.bpref; powerOn(); saveSoon(); } pushState(); }
void setup() { // before restore()
  g_asio.onAudio = [this](const float* i, float* l, float* r, int n) { sing(i, n); g_rig.drums.blockAt = steadyNs(); g_rig.drums.into = 0; g_rig.process(i, l, r, n); }; g_asio.onPrepare = [this](double s, int b) { g_rig.prepare(s, b); refit(); vbuf_.assign(std::max(b, 4096), 0.f); vk_ = 0; g_voice.prepare(s); }; g_asio.onReset = [this] { plat.run([this] { plat.after(T_REOPEN, 300); }); };
  std::error_code e; fs::create_directories(g_data, e); nam::activations::Activation::enable_fast_tanh(); g_rig.prepare(48000, 256); restore(); }
void timer(int id) { if (id == T_METER) meter(); else if (id == T_SAVE) save(); else if (id == T_REOPEN) reopen(); }
void quit() { if (!g_headless) plat.extClose(); powerOff(); save(); }
};
