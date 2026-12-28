// Woodshed Vocal: the preamp, compressor and EQ in channel.h as an Audio Unit, for Logic Pro, GarageBand and other Mac music programs.
#include "../channel.h"
#include <AudioUnitSDK/AudioUnitSDK.h>
#import <AudioToolbox/AudioToolbox.h>
#import <AudioUnit/AUCocoaUIView.h>
#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
using json = nlohmann::json; using namespace ws;

class WoodshedVocal; @class WoodshedVocalView7C31;
static constexpr AudioUnitPropertyID kSelf = 64207; // how the window finds its channel: both live in the same process
static NSString* ns(const std::string& s) { return [[NSString alloc] initWithBytes:s.data() length:s.size() encoding:NSUTF8StringEncoding] ?: @""; }
static NSBundle* bundle() { return [NSBundle bundleForClass:NSClassFromString(@"WoodshedVocalView7C31")]; }
@interface WoodshedVocalView7C31 : NSView <WKNavigationDelegate, WKScriptMessageHandler>
@property WoodshedVocal* unit; @property WKWebView* web; @property NSTimer* clock;
- (instancetype)initWithUnit:(WoodshedVocal*)u; - (void)post:(const json&)j;
@end

class WoodshedVocal final : public ausdk::AUEffectBase {
  Channel ch_; float seen_[C_COUNT] = {};
  void tell(int id, AudioUnitEventType t) { AudioUnitEvent e{}; e.mEventType = t; e.mArgument.mParameter = {GetComponentInstance(), (AudioUnitParameterID)id, kAudioUnitScope_Global, 0}; AUEventListenerNotify(nullptr, nullptr, &e); }
  void put(int i, float v) { v = std::clamp(v, kChan[i].lo, kChan[i].hi); ch_.p[i] = v; Globals()->SetParameter((AudioUnitParameterID)i, v); }
  void load(int n) { auto& p = chanPresets()[(size_t)n]; for (int i = 0; i < C_COUNT; i++) put(i, kChan[i].def); for (auto& v : p.v) put(v.first, v.second); }
public:
  WoodshedVocalView7C31* __weak view = nil;
  explicit WoodshedVocal(AudioComponentInstance ci) : AUEffectBase(ci, true) { CreateElements(); for (int i = 0; i < C_COUNT; i++) Globals()->SetParameter((AudioUnitParameterID)i, kChan[i].def); }
  ~WoodshedVocal() override { WoodshedVocalView7C31* v = view; if (v) v.unit = nullptr; }
  void fromPage(const std::string& t) { try { json j = json::parse(t); std::string c = j.value("cmd", ""); if (c == "hello") { [view post:chanInfo()]; std::fill(seen_, seen_ + C_COUNT, NAN); return; } if (c == "preset") { int n = j.at("i"); if (n < 0 || n >= (int)chanPresets().size()) return; load(n); for (int i = 0; i < C_COUNT; i++) tell(i, kAudioUnitEvent_ParameterValueChange); return; }
      std::string id = j.value("id", ""); for (int i = 0; i < C_COUNT; i++) if (id == kChan[i].id) { if (c == "begin") tell(i, kAudioUnitEvent_BeginParameterChangeGesture); else if (c == "end") tell(i, kAudioUnitEvent_EndParameterChangeGesture); else if (c == "set") { float v = j.at("v"); if (!std::isfinite(v)) return; put(i, v); seen_[i] = ch_.p[i]; tell(i, kAudioUnitEvent_ParameterValueChange); } } } catch (...) {} }
  void tick() { json p = json::object(); for (int i = 0; i < C_COUNT; i++) { float v = ch_.p[i]; if (v != seen_[i]) { p[kChan[i].id] = v; seen_[i] = v; } } if (!p.empty()) [view post:{{"ev", "state"}, {"p", p}}]; [view post:{{"ev", "meter"}, {"vu", ch_.vuOut.load()}, {"gr", ch_.gr.load()}, {"peak", ch_.peak.load()}}]; } // automation moves the knobs on screen

  bool SupportsTail() AUSDK_RTSAFE override { return true; } Float64 GetTailTime() AUSDK_RTSAFE override { return .1; } Float64 GetLatency() AUSDK_RTSAFE override { double r = GetSampleRate(); return r > 0 && r < 120000 ? 40 / r : 0; } bool CanScheduleParameters() const AUSDK_RTSAFE override { return false; }
  UInt32 SupportedNumChannels(const AUChannelInfo** o) override { static const AUChannelInfo c[] = {{1, 1}, {1, 2}, {2, 2}}; if (o) *o = c; return 3; }
  OSStatus Initialize() override { OSStatus e = AUEffectBase::Initialize(); if (e) return e; UInt32 a = Input(0).GetStreamFormat().mChannelsPerFrame, b = Output(0).GetStreamFormat().mChannelsPerFrame; if (!((a == 1 && b <= 2 && b) || (a == 2 && b == 2))) return kAudioUnitErr_FormatNotSupported; ch_.prepare(GetSampleRate()); return noErr; }
  OSStatus Reset(AudioUnitScope s, AudioUnitElement e) override { ch_.wipe(); return AUEffectBase::Reset(s, e); }
  OSStatus ProcessBufferLists(AudioUnitRenderActionFlags& f, const AudioBufferList& in, AudioBufferList& out, UInt32 n) AUSDK_RTSAFE override {
    UInt32 a = in.mNumberBuffers, b = out.mNumberBuffers; if (!a || !b) return kAudioUnitErr_FormatNotSupported; UInt32 c = std::min<UInt32>({a, b, 2}); const float* i[2] = {}; float* o[2] = {}; for (UInt32 k = 0; k < c; k++) { i[k] = (const float*)in.mBuffers[k].mData; o[k] = (float*)out.mBuffers[k].mData; }
    ch_.process(i, o, (int)c, (int)n); if (b > c) memcpy(out.mBuffers[1].mData, o[0], n * 4); f &= ~kAudioUnitRenderAction_OutputIsSilence; return noErr; }
  OSStatus GetParameter(AudioUnitParameterID i, AudioUnitScope s, AudioUnitElement e, AudioUnitParameterValue& v) AUSDK_RTSAFE override { if (s != kAudioUnitScope_Global || e) return kAudioUnitErr_InvalidScope; if (i >= C_COUNT) return kAudioUnitErr_InvalidParameter; v = ch_.p[i]; return noErr; }
  OSStatus SetParameter(AudioUnitParameterID i, AudioUnitScope s, AudioUnitElement e, AudioUnitParameterValue v, UInt32) AUSDK_RTSAFE override { if (s != kAudioUnitScope_Global || e) return kAudioUnitErr_InvalidScope; if (i >= C_COUNT) return kAudioUnitErr_InvalidParameter; if (std::isfinite(v)) ch_.p[i] = std::clamp(v, kChan[i].lo, kChan[i].hi); return noErr; }
  OSStatus GetParameterInfo(AudioUnitScope s, AudioUnitParameterID i, AudioUnitParameterInfo& o) override { if (s != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope; if (i >= C_COUNT) return kAudioUnitErr_InvalidParameter; auto& q = kChan[i]; o.flags = kAudioUnitParameterFlag_IsReadable | kAudioUnitParameterFlag_IsWritable; if (q.log) o.flags |= kAudioUnitParameterFlag_DisplayLogarithmic; CFStringRef c = CFStringCreateWithCString(nullptr, q.name, kCFStringEncodingUTF8); FillInParameterName(o, c, true); o.minValue = q.lo; o.maxValue = q.hi; o.defaultValue = q.def;
    static const AudioUnitParameterUnit u[] = {kAudioUnitParameterUnit_Boolean, kAudioUnitParameterUnit_Indexed, kAudioUnitParameterUnit_Decibels, kAudioUnitParameterUnit_Hertz, kAudioUnitParameterUnit_Milliseconds, kAudioUnitParameterUnit_Ratio}; o.unit = u[q.kind]; return noErr; }
  OSStatus GetParameterValueStrings(AudioUnitScope s, AudioUnitParameterID i, CFArrayRef* o) override { if (s != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope; if (i >= C_COUNT || kChan[i].kind != K_LIST) return kAudioUnitErr_InvalidPropertyValue; if (o) *o = (CFArrayRef)CFBridgingRetain([ns(kChan[i].list) componentsSeparatedByString:@","]); return noErr; }
  OSStatus SaveState(CFPropertyListRef* o) override { for (int i = 0; i < C_COUNT; i++) Globals()->SetParameter((AudioUnitParameterID)i, ch_.p[i]); return AUEffectBase::SaveState(o); }
  OSStatus RestoreState(CFPropertyListRef p) override { OSStatus e = AUEffectBase::RestoreState(p); if (e) return e; for (int i = 0; i < C_COUNT; i++) { float v = Globals()->GetParameter((AudioUnitParameterID)i); put(i, std::isfinite(v) ? v : kChan[i].def); } return noErr; }
  OSStatus GetPresets(CFArrayRef* o) const override { if (!o) return noErr; static const std::vector<AUPreset> list = [] { std::vector<AUPreset> v; for (auto& p : chanPresets()) v.push_back({(SInt32)v.size(), CFStringCreateWithCString(nullptr, p.name, kCFStringEncodingUTF8)}); return v; }(); CFMutableArrayRef a = CFArrayCreateMutable(nullptr, 0, nullptr); for (auto& p : list) CFArrayAppendValue(a, &p); *o = a; return noErr; }
  OSStatus NewFactoryPresetSet(const AUPreset& q) override { if (q.presetNumber < 0 || q.presetNumber >= (SInt32)chanPresets().size()) return kAudioUnitErr_InvalidPropertyValue; load(q.presetNumber); SetAFactoryPresetAsCurrent(q); return noErr; }
  OSStatus GetPropertyInfo(AudioUnitPropertyID i, AudioUnitScope s, AudioUnitElement e, UInt32& z, bool& w) override { if (s == kAudioUnitScope_Global) { if (i == kAudioUnitProperty_CocoaUI) { z = sizeof(AudioUnitCocoaViewInfo); w = false; return noErr; } if (i == kSelf) { z = sizeof(void*); w = false; return noErr; } } return AUEffectBase::GetPropertyInfo(i, s, e, z, w); }
  OSStatus GetProperty(AudioUnitPropertyID i, AudioUnitScope s, AudioUnitElement e, void* o) override { if (s == kAudioUnitScope_Global) { if (i == kAudioUnitProperty_CocoaUI) { AudioUnitCocoaViewInfo v{}; v.mCocoaAUViewBundleLocation = (__bridge_retained CFURLRef)bundle().bundleURL; v.mCocoaAUViewClass[0] = CFSTR("WoodshedVocalFactory7C31"); memcpy(o, &v, sizeof v); return noErr; } if (i == kSelf) { *(void**)o = this; return noErr; } } return AUEffectBase::GetProperty(i, s, e, o); }
};
AUSDK_COMPONENT_ENTRY(ausdk::AUBaseFactory, WoodshedVocal)

@interface WoodshedVocalRelay7C31 : NSObject <WKScriptMessageHandler> // the web view holds on to its listener, so give it something that doesn't hold on to us
@property (weak) WoodshedVocalView7C31* to;
@end
@implementation WoodshedVocalRelay7C31
- (void)userContentController:(WKUserContentController*)c didReceiveScriptMessage:(WKScriptMessage*)m { [self.to userContentController:c didReceiveScriptMessage:m]; }
@end
@implementation WoodshedVocalView7C31
- (instancetype)initWithUnit:(WoodshedVocal*)r { self = [super initWithFrame:NSMakeRect(0, 0, 1080, 560)]; _unit = r; r->view = self; self.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable; WKWebViewConfiguration* c = [WKWebViewConfiguration new]; c.websiteDataStore = WKWebsiteDataStore.nonPersistentDataStore;
  WoodshedVocalRelay7C31* y = [WoodshedVocalRelay7C31 new]; y.to = self; [c.userContentController addScriptMessageHandler:y name:@"ws"]; auto add = [&](NSString* s) { [c.userContentController addUserScript:[[WKUserScript alloc] initWithSource:s injectionTime:WKUserScriptInjectionTimeAtDocumentStart forMainFrameOnly:YES]]; };
  auto file = [](NSString* n) { return [NSString stringWithContentsOfFile:[bundle().resourcePath stringByAppendingPathComponent:n] encoding:NSUTF8StringEncoding error:nil] ?: @""; }; (void)add;
  _web = [[WKWebView alloc] initWithFrame:self.bounds configuration:c]; _web.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable; _web.navigationDelegate = self; [self addSubview:_web]; [_web loadHTMLString:file(@"channel.html") baseURL:nil];
  WoodshedVocalView7C31* __weak me = self; _clock = [NSTimer timerWithTimeInterval:.05 repeats:YES block:^(NSTimer* t) { WoodshedVocalView7C31* v = me; if (!v) { [t invalidate]; return; } if (v.unit && v.window) v.unit->tick(); }]; [NSRunLoop.mainRunLoop addTimer:_clock forMode:NSRunLoopCommonModes]; return self; }
- (void)dealloc { [_clock invalidate]; }
- (void)post:(const json&)j { [_web evaluateJavaScript:ns("window.__wsIn&&window.__wsIn(" + json(j.dump(-1, ' ', false, json::error_handler_t::replace)).dump(-1, ' ', true, nlohmann::json::error_handler_t::replace) + ")") completionHandler:nil]; }
- (void)userContentController:(WKUserContentController*)c didReceiveScriptMessage:(WKScriptMessage*)m { if (_unit && m.frameInfo.isMainFrame && [m.body isKindOfClass:NSString.class]) _unit->fromPage(((NSString*)m.body).UTF8String ?: ""); }
- (void)webView:(WKWebView*)w decidePolicyForNavigationAction:(WKNavigationAction*)a decisionHandler:(void (^)(WKNavigationActionPolicy))ok { ok([a.request.URL.scheme isEqualToString:@"about"] ? WKNavigationActionPolicyAllow : WKNavigationActionPolicyCancel); } // this page never goes anywhere
@end
@interface WoodshedVocalFactory7C31 : NSObject <AUCocoaUIBase>
@end
@implementation WoodshedVocalFactory7C31
- (unsigned)interfaceVersion { return 0; }
- (NSString*)description { return @"Woodshed Vocal"; }
- (NSView*)uiViewForAudioUnit:(AudioUnit)au withSize:(NSSize)size { void* p = nullptr; UInt32 z = sizeof p; if (AudioUnitGetProperty(au, kSelf, kAudioUnitScope_Global, 0, &p, &z) || !p) return nil; return [[WoodshedVocalView7C31 alloc] initWithUnit:(WoodshedVocal*)p]; }
@end
