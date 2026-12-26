// Woodshed Rig: the pedals, amp and cab as an Audio Unit, for Logic Pro, GarageBand and other Mac music programs.
// Same engine and same Rig screen as the app. Each track gets its own Core.
#include "plugin_host.h"
#include "../core.h"
#include <AudioUnitSDK/AudioUnitSDK.h>
#import <AudioToolbox/AudioToolbox.h>
#import <AudioUnit/AUCocoaUIView.h>
#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>

class WoodshedRig; @class WoodshedRigView5F2C;
static constexpr AudioUnitPropertyID kSelf = 64206; // how the window finds its rig: both live in the same process
static NSString* ns(const std::string& s) { return [[NSString alloc] initWithBytes:s.data() length:s.size() encoding:NSUTF8StringEncoding] ?: @""; }
static std::string str(NSString* s) { const char* c = s.UTF8String; return c ? c : ""; }
static NSBundle* bundle() { return [NSBundle bundleForClass:NSClassFromString(@"WoodshedRigView5F2C")]; }

@interface WoodshedRigView5F2C : NSView <WKNavigationDelegate, WKScriptMessageHandler>
@property WoodshedRig* rig; @property WKWebView* web; @property NSTimer* clock;
- (instancetype)initWithRig:(WoodshedRig*)r; - (void)post:(const std::string&)json;
@end

static bool listed(int i) { const std::string s = kParams[i].id; return !s.empty() && s.rfind("drums.", 0) && s.rfind("loop.", 0) && s.rfind("reverb", 0); }
static std::string label(const std::string& id) { // "daydream.on2" > "Daydream Loop"
  static const std::map<std::string, std::string> whole = {{"input", "Trim"}, {"delayOn", "Delay On"}, {"delayMs", "Delay Time"}, {"delayFb", "Delay Repeats"}, {"delayMix", "Delay Mix"}, {"cabOn", "Cab On"}, {"ampOn", "Amp On"}, {"level", "Level"}}, ped = {{"lone", "Lone Star"}, {"double", "Double Pour"}, {"nightmare", "Night Terror"}}, part = {{"on2", "Switch 2"}, {"wet", "Ambience Mode"}, {"loop", "Loop Mode"}, {"one", "1 Down"}, {"two", "2 Down"}, {"dir", "Sweep"}, {"modify", "Shape"}, {"grit", "Glue"}, {"speed", "Speed"}};
  auto cap = [](std::string s) { std::string o; for (char c : s) { if (isupper((unsigned char)c)) o += ' '; o += c; } if (o.size()) o[0] = (char)toupper(o[0]); return o; };
  if (auto w = whole.find(id); w != whole.end()) return w->second; auto d = id.find('.'); if (d == std::string::npos) return cap(id); auto a = id.substr(0, d), b = id.substr(d + 1); auto p = ped.find(a); auto q = part.find(b); return (p != ped.end() ? p->second : cap(a)) + " " + (q != part.end() ? q->second : cap(b)); }

class WoodshedRig final : public ausdk::AUEffectBase, public Plat {
  std::shared_ptr<std::recursive_mutex> m_ = std::make_shared<std::recursive_mutex>(); std::vector<float> in_, l_, r_; std::map<int, double> held_; float seen_[P_COUNT] = {}; int beat_ = 0;
  auto lock() { return std::unique_lock<std::recursive_mutex>(*m_); }
  void tell(int id, AudioUnitEventType t) { AudioUnitEvent e{}; e.mEventType = t; e.mArgument.mParameter = {GetComponentInstance(), (AudioUnitParameterID)id, kAudioUnitScope_Global, 0}; AUEventListenerNotify(nullptr, nullptr, &e); }
  static double now() { return NSProcessInfo.processInfo.systemUptime; }
public:
  Core core{*this}; WoodshedRigView5F2C* __weak view = nil;
  explicit WoodshedRig(AudioComponentInstance ci) : AUEffectBase(ci, true) { CreateElements(); core.g_plugin = true; auto* q = NSFileManager.defaultManager; core.g_data = fromU8(str([q URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask].firstObject.path)) / "Woodshed"; core.setup();
    for (int i = 0; i < P_COUNT; i++) if (listed(i)) Globals()->SetParameter((AudioUnitParameterID)i, kParams[i].def); }
  ~WoodshedRig() override { WoodshedRigView5F2C* v = view; if (v) v.rig = nullptr; auto k = lock(); core.g_live.reset(); }

  // --- what the engine asks of us
  void post(const std::string& s) override { WoodshedRigView5F2C* v = view; if (!v) return; if (NSThread.isMainThread) [v post:s]; else { std::string c = s; dispatch_async(dispatch_get_main_queue(), ^{ [v post:c]; }); } }
  void run(std::function<void()> f) override { auto m = m_; dispatch_async(dispatch_get_main_queue(), ^{ std::unique_lock<std::recursive_mutex> k(*m); f(); }); }
  void after(int, int) override {} // nothing to save by ourselves: the song does it
  std::pair<const uint8_t*, size_t> builtin(const std::string& name) override { static std::map<std::string, NSData*> kept; static std::mutex mx; std::lock_guard<std::mutex> g(mx); std::string n = name; for (auto& c : n) c = (char)tolower(c); auto i = n.find('_'); if (i == std::string::npos) return {nullptr, 0}; n = "data/" + n.substr(i + 1) + (n.substr(0, i) == "amp" ? ".nam" : ".f32");
    auto& d = kept[n]; if (!d) d = [NSData dataWithContentsOfFile:[bundle().resourcePath stringByAppendingPathComponent:ns(n)]]; if (!d) return {nullptr, 0}; return {(const uint8_t*)d.bytes, d.length}; }
  std::string pick(bool amp) override { NSOpenPanel* p = [NSOpenPanel openPanel]; p.message = amp ? @"Choose an amp capture (.nam)" : @"Choose a cab IR (.wav)";
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    p.allowedFileTypes = amp ? @[ @"nam" ] : @[ @"wav" ];
#pragma clang diagnostic pop
    return [p runModal] == NSModalResponseOK && p.URL ? str(p.URL.path) : ""; }
  void reveal(const fs::path&) override {}
  void browse(const std::string& u) override { [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:ns(u)]]; }

  // --- the window
  void fromPage(const std::string& t) { auto k = lock(); try { json j = json::parse(t); if (j.value("cmd", "") == "set") { std::string id = j.at("id"); for (int i = 0; i < P_COUNT; i++) if (id == kParams[i].id && listed(i)) { if (!held_.count(i)) tell(i, kAudioUnitEvent_BeginParameterChangeGesture); held_[i] = now(); core.command(t); seen_[i] = core.g_rig.p[i]; tell(i, kAudioUnitEvent_ParameterValueChange); return; } } } catch (...) { return; }
    float was[P_COUNT]; for (int i = 0; i < P_COUNT; i++) was[i] = core.g_rig.p[i]; core.command(t); for (int i = 0; i < P_COUNT; i++) { seen_[i] = core.g_rig.p[i]; if (listed(i) && seen_[i] != was[i]) tell(i, kAudioUnitEvent_ParameterValueChange); } }
  void tick() { auto k = lock(); double t = now(); for (auto i = held_.begin(); i != held_.end();) if (t - i->second > .4) { tell(i->first, kAudioUnitEvent_EndParameterChangeGesture); i = held_.erase(i); } else ++i;
    core.meter(); if (++beat_ % 2) return; bool moved = false; for (int i = 0; i < P_COUNT; i++) { float v = core.g_rig.p[i]; moved |= v != seen_[i]; seen_[i] = v; } if (moved) core.pushState(); } // automation moves the knobs on screen

  // --- the music program's side
  OSStatus Version() override { return 0x000B00; } bool SupportsTail() AUSDK_RTSAFE override { return true; } Float64 GetTailTime() AUSDK_RTSAFE override { return 8; } bool CanScheduleParameters() const AUSDK_RTSAFE override { return false; }
  UInt32 SupportedNumChannels(const AUChannelInfo** o) override { static const AUChannelInfo c[] = {{1, 1}, {1, 2}, {2, 2}}; if (o) *o = c; return 3; }
  OSStatus Initialize() override { OSStatus e = AUEffectBase::Initialize(); if (e) return e; UInt32 a = GetInput(0)->GetStreamFormat().mChannelsPerFrame, b = GetOutput(0)->GetStreamFormat().mChannelsPerFrame; if (!((a == 1 && b <= 2) || (a == 2 && b == 2))) return kAudioUnitErr_FormatNotSupported;
    auto k = lock(); int n = (int)std::max<UInt32>(GetMaxFramesPerSlice(), 64); in_.assign(n, 0.f); l_.assign(n, 0.f); r_.assign(n, 0.f); core.g_asio.on = false; core.g_asio.sr = GetSampleRate(); core.g_asio.block = n; core.g_rig.prepare(GetSampleRate(), n); core.refit(); core.g_asio.on = true; return noErr; }
  void Cleanup() override { { auto k = lock(); core.g_asio.on = false; } AUEffectBase::Cleanup(); }
  OSStatus ProcessBufferLists(AudioUnitRenderActionFlags& f, const AudioBufferList& in, AudioBufferList& out, UInt32 n) AUSDK_RTSAFE override {
    if (n > in_.size() || !in.mNumberBuffers || !out.mNumberBuffers) return kAudioUnitErr_TooManyFramesToProcess; auto* a = (const float*)in.mBuffers[0].mData; auto* b = in.mNumberBuffers > 1 ? (const float*)in.mBuffers[1].mData : nullptr;
    for (UInt32 i = 0; i < n; i++) in_[i] = b ? .5f * (a[i] + b[i]) : a[i]; core.g_rig.process(in_.data(), l_.data(), r_.data(), (int)n); // a guitar is mono: a stereo track is folded together on the way in
    if (out.mNumberBuffers > 1) { memcpy(out.mBuffers[0].mData, l_.data(), n * 4); memcpy(out.mBuffers[1].mData, r_.data(), n * 4); } else { auto* o = (float*)out.mBuffers[0].mData; for (UInt32 i = 0; i < n; i++) o[i] = .5f * (l_[i] + r_[i]); }
    f &= ~kAudioUnitRenderAction_OutputIsSilence; return noErr; }
  OSStatus GetParameter(AudioUnitParameterID i, AudioUnitScope s, AudioUnitElement e, AudioUnitParameterValue& v) AUSDK_RTSAFE override { if (s != kAudioUnitScope_Global || e) return kAudioUnitErr_InvalidScope; if (i >= P_COUNT || !ok_[i]) return kAudioUnitErr_InvalidParameter; v = core.g_rig.p[i]; return noErr; }
  OSStatus SetParameter(AudioUnitParameterID i, AudioUnitScope s, AudioUnitElement e, AudioUnitParameterValue v, UInt32) AUSDK_RTSAFE override { if (s != kAudioUnitScope_Global || e) return kAudioUnitErr_InvalidScope; if (i >= P_COUNT || !ok_[i]) return kAudioUnitErr_InvalidParameter; if (std::isfinite(v)) core.g_rig.p[i] = std::clamp(v, kParams[i].lo, kParams[i].hi); return noErr; }
  OSStatus GetParameterInfo(AudioUnitScope s, AudioUnitParameterID i, AudioUnitParameterInfo& o) override { if (s != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope; if (i >= P_COUNT || !ok_[i]) return kAudioUnitErr_InvalidParameter; auto& q = kParams[i]; std::string id = q.id, n = label(id);
    o.flags = kAudioUnitParameterFlag_IsReadable | kAudioUnitParameterFlag_IsWritable; CFStringRef c = CFStringCreateWithCString(nullptr, n.c_str(), kCFStringEncodingUTF8); FillInParameterName(o, c, true); o.minValue = q.lo; o.maxValue = q.hi; o.defaultValue = q.def;
    auto ends = [&](const char* t) { size_t z = strlen(t); return id.size() >= z && !id.compare(id.size() - z, z, t); }; bool sw = q.lo == 0 && q.hi == 1; o.unit = sw ? kAudioUnitParameterUnit_Boolean : q.lo == 0 && q.hi == 2 ? kAudioUnitParameterUnit_Indexed : id == "input" || id == "gate" || id == "level" ? kAudioUnitParameterUnit_Decibels : ends("Ms") ? kAudioUnitParameterUnit_Milliseconds : ends("Fb") || ends("Mix") ? kAudioUnitParameterUnit_Percent : kAudioUnitParameterUnit_Generic; return noErr; }
  OSStatus SaveState(CFPropertyListRef* o) override { OSStatus e = AUEffectBase::SaveState(o); if (e || !*o) return e; auto k = lock(); json j = core.snapshot(); for (int i = 0; i < P_COUNT; i++) if (ok_[i]) j["params"][kParams[i].id] = core.g_rig.p[i].load(); j["preset"] = core.S.preset;
    CFStringRef c = CFStringCreateWithCString(nullptr, j.dump(-1, ' ', true, json::error_handler_t::replace).c_str(), kCFStringEncodingUTF8); CFDictionarySetValue((CFMutableDictionaryRef)*o, CFSTR("woodshed"), c); CFRelease(c); return noErr; }
  OSStatus RestoreState(CFPropertyListRef p) override { OSStatus e = AUEffectBase::RestoreState(p); if (e) return e; auto k = lock(); CFTypeRef c = CFDictionaryGetValue((CFDictionaryRef)p, CFSTR("woodshed")); if (!c || CFGetTypeID(c) != CFStringGetTypeID()) return noErr;
    try { json j = json::parse(str((__bridge NSString*)c)); for (const char* w : {"amp", "cab"}) if (j.at(w).value("kind", "") == "file") { std::string f = j[w].value("path", ""); std::error_code x; if (!fs::exists(fromU8(f), x)) { core.say("This song uses " + u8(fromU8(f).filename()) + ", which isn't on this Mac. A built-in one is standing in.", true); j[w] = {{"kind", w[0] == 'a' ? "crunch" : "cab412"}, {"path", ""}}; } }
      core.apply(j); core.S.preset = j.value("preset", ""); } catch (...) { return kAudioUnitErr_InvalidPropertyValue; } core.pushState(); return noErr; }
  OSStatus GetPropertyInfo(AudioUnitPropertyID i, AudioUnitScope s, AudioUnitElement e, UInt32& z, bool& w) override { if (s == kAudioUnitScope_Global) { if (i == kAudioUnitProperty_CocoaUI) { z = sizeof(AudioUnitCocoaViewInfo); w = false; return noErr; } if (i == kSelf) { z = sizeof(void*); w = false; return noErr; } } return AUEffectBase::GetPropertyInfo(i, s, e, z, w); }
  OSStatus GetProperty(AudioUnitPropertyID i, AudioUnitScope s, AudioUnitElement e, void* o) override { if (s == kAudioUnitScope_Global) { if (i == kAudioUnitProperty_CocoaUI) { AudioUnitCocoaViewInfo v{}; v.mCocoaAUViewBundleLocation = (__bridge_retained CFURLRef)bundle().bundleURL; v.mCocoaAUViewClass[0] = CFSTR("WoodshedRigFactory5F2C"); memcpy(o, &v, sizeof v); return noErr; } if (i == kSelf) { *(void**)o = this; return noErr; } } return AUEffectBase::GetProperty(i, s, e, o); }
private:
  struct Ok { bool b[P_COUNT]; Ok() { for (int i = 0; i < P_COUNT; i++) b[i] = listed(i); } bool operator[](size_t i) const { return b[i]; } }; inline static const Ok ok_{};
};
AUSDK_COMPONENT_ENTRY(ausdk::AUBaseFactory, WoodshedRig)

static NSString* const kShim = @"(()=>{if(window.__wsIn)return;const on=[];window.__wsMac=window.__wsPlugin=true;const h=window.webkit.messageHandlers.ws;const c=window.chrome||(window.chrome={});c.webview={postMessage:s=>h.postMessage(String(s)),addEventListener:(t,f)=>{if(t==='message')on.push(f)}};window.__wsIn=s=>{for(const f of on)try{f({data:s})}catch(e){console.error(e)}};})()";
@interface WoodshedRigRelay5F2C : NSObject <WKScriptMessageHandler> // the web view holds on to its listener, so give it something that doesn't hold on to us
@property (weak) WoodshedRigView5F2C* to;
@end
@implementation WoodshedRigRelay5F2C
- (void)userContentController:(WKUserContentController*)c didReceiveScriptMessage:(WKScriptMessage*)m { [self.to userContentController:c didReceiveScriptMessage:m]; }
@end
@implementation WoodshedRigView5F2C
- (instancetype)initWithRig:(WoodshedRig*)r { self = [super initWithFrame:NSMakeRect(0, 0, 1080, 760)]; _rig = r; r->view = self; self.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable; WKWebViewConfiguration* c = [WKWebViewConfiguration new]; c.websiteDataStore = WKWebsiteDataStore.nonPersistentDataStore;
  WoodshedRigRelay5F2C* y = [WoodshedRigRelay5F2C new]; y.to = self; [c.userContentController addScriptMessageHandler:y name:@"ws"]; auto add = [&](NSString* s) { [c.userContentController addUserScript:[[WKUserScript alloc] initWithSource:s injectionTime:WKUserScriptInjectionTimeAtDocumentStart forMainFrameOnly:YES]]; };
  auto file = [](NSString* n) { return [NSString stringWithContentsOfFile:[bundle().resourcePath stringByAppendingPathComponent:n] encoding:NSUTF8StringEncoding error:nil] ?: @""; }; add(kShim); for (int i = 0; i < 4; i++) add(file([NSString stringWithFormat:@"art%d.js", i])); add(file(@"rig.js"));
  _web = [[WKWebView alloc] initWithFrame:self.bounds configuration:c]; _web.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable; _web.navigationDelegate = self; [self addSubview:_web]; [_web loadHTMLString:file(@"plugin.html") baseURL:nil];
  WoodshedRigView5F2C* __weak me = self; _clock = [NSTimer timerWithTimeInterval:.05 repeats:YES block:^(NSTimer* t) { WoodshedRigView5F2C* v = me; if (!v) { [t invalidate]; return; } if (v.rig && v.window) v.rig->tick(); }]; [NSRunLoop.mainRunLoop addTimer:_clock forMode:NSRunLoopCommonModes]; return self; }
- (void)dealloc { [_clock invalidate]; }
- (void)post:(const std::string&)j { [_web evaluateJavaScript:ns("window.__wsIn&&window.__wsIn(" + nlohmann::json(j).dump(-1, ' ', true, nlohmann::json::error_handler_t::replace) + ")") completionHandler:nil]; }
- (void)userContentController:(WKUserContentController*)c didReceiveScriptMessage:(WKScriptMessage*)m { if (_rig && m.frameInfo.isMainFrame && [m.body isKindOfClass:NSString.class]) _rig->fromPage(str(m.body)); }
- (void)webView:(WKWebView*)w decidePolicyForNavigationAction:(WKNavigationAction*)a decisionHandler:(void (^)(WKNavigationActionPolicy))ok { ok([a.request.URL.scheme isEqualToString:@"about"] ? WKNavigationActionPolicyAllow : WKNavigationActionPolicyCancel); } // this page never goes anywhere
@end
@interface WoodshedRigFactory5F2C : NSObject <AUCocoaUIBase>
@end
@implementation WoodshedRigFactory5F2C
- (unsigned)interfaceVersion { return 0; }
- (NSString*)description { return @"Woodshed Rig"; }
- (NSView*)uiViewForAudioUnit:(AudioUnit)au withSize:(NSSize)size { void* p = nullptr; UInt32 z = sizeof p; if (AudioUnitGetProperty(au, kSelf, kAudioUnitScope_Global, 0, &p, &z) || !p) return nil; return [[WoodshedRigView5F2C alloc] initWithRig:(WoodshedRig*)p]; }
@end
