// Woodshed Desktop for Mac - the window, the page and the menus. The shared part is core.h.
#include "core_audio_host.h"
#include "../core.h"
#import <AVFoundation/AVFoundation.h>
#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
#include <sys/xattr.h>

static NSString* const kHome = @"https://playwoodshed.app/"; // only this site may talk to the engine
static NSString* ns(const std::string& s) { NSString* n = [[NSString alloc] initWithBytes:s.data() length:s.size() encoding:NSUTF8StringEncoding]; return n ?: @""; }
static std::string str(NSString* s) { const char* c = s.UTF8String; return c ? c : ""; }
static bool ours(NSURL* u) { return u && [u.scheme isEqualToString:@"https"] && [u.host isEqualToString:@"playwoodshed.app"] && !u.port; }
static void outside(NSURL* u) { NSString* s = u.scheme.lowercaseString; if ([s isEqualToString:@"https"] || [s isEqualToString:@"http"] || [s isEqualToString:@"mailto"]) [NSWorkspace.sharedWorkspace openURL:u]; }

// The screens were written for WebView2's message channel; this gives them the same one on top of WebKit's.
static NSString* const kShim = @"(()=>{if(window.top!==window||window.__wsIn)return;const on=[];window.__wsMac=true;const h=window.webkit.messageHandlers.ws;"
  "const c=window.chrome||(window.chrome={});c.webview={postMessage:s=>h.postMessage(String(s)),addEventListener:(t,f)=>{if(t==='message')on.push(f)}};"
  "Object.defineProperty(window,'__wsIn',{value:s=>{for(const f of on)try{f({data:s})}catch(e){console.error(e)}}});})()";

@interface Page : NSObject <WKNavigationDelegate, WKUIDelegate, WKScriptMessageHandler, WKDownloadDelegate>
@property WKWebView* view; @property BOOL video; @property (copy) void (^onMessage)(NSString*); @property (copy) void (^onLoaded)(void);
- (instancetype)initVideo:(BOOL)video scripts:(NSArray<NSString*>*)js everyFrame:(NSString*)every;
- (void)post:(const std::string&)json; - (BOOL)allowed:(NSURL*)u;
@end
@implementation Page
- (instancetype)initVideo:(BOOL)video scripts:(NSArray<NSString*>*)js everyFrame:(NSString*)every {
  self = [super init]; _video = video; WKWebViewConfiguration* c = [WKWebViewConfiguration new]; c.mediaTypesRequiringUserActionForPlayback = WKAudiovisualMediaTypeNone; if (@available(macOS 12.3, *)) c.preferences.elementFullscreenEnabled = YES;
  WKUserContentController* u = c.userContentController; [u addScriptMessageHandler:self name:@"ws"]; auto add = [&](NSString* s, BOOL main) { [u addUserScript:[[WKUserScript alloc] initWithSource:s injectionTime:WKUserScriptInjectionTimeAtDocumentStart forMainFrameOnly:main]]; };
  add(kShim, YES); for (NSString* s in js) add(s, YES); if (every) add(every, NO);
  _view = [[WKWebView alloc] initWithFrame:NSMakeRect(0, 0, 800, 600) configuration:c]; _view.navigationDelegate = self; _view.UIDelegate = self; _view.allowsBackForwardNavigationGestures = video; if (@available(macOS 12.0, *)) _view.underPageBackgroundColor = [NSColor colorWithSRGBRed:12 / 255. green:14 / 255. blue:13 / 255. alpha:1]; return self; }
- (BOOL)allowed:(NSURL*)u { return _video ? videoSite(str(u.absoluteString), false) : ours(u); }
- (void)post:(const std::string&)json { if ([self allowed:_view.URL]) [_view evaluateJavaScript:ns("window.__wsIn&&window.__wsIn(" + nlohmann::json(json).dump(-1, ' ', true, nlohmann::json::error_handler_t::replace) + ")") completionHandler:nil]; }
- (void)userContentController:(WKUserContentController*)c didReceiveScriptMessage:(WKScriptMessage*)m { if (m.frameInfo.isMainFrame && [self allowed:m.frameInfo.request.URL] && [self allowed:_view.URL] && [m.body isKindOfClass:NSString.class] && _onMessage) _onMessage(m.body); }
- (void)webView:(WKWebView*)w decidePolicyForNavigationAction:(WKNavigationAction*)a decisionHandler:(void (^)(WKNavigationActionPolicy))ok {
  if (a.shouldPerformDownload) { if (@available(macOS 11.3, *)) { ok(WKNavigationActionPolicyDownload); return; } } // Settings > Back up
  if (a.targetFrame && !a.targetFrame.isMainFrame) { ok(WKNavigationActionPolicyAllow); return; }
  NSURL* u = a.request.URL; NSString* s = u.scheme.lowercaseString; if (a.targetFrame && ([self allowed:u] || (_video && videoSite(str(u.absoluteString), true)) || [s isEqualToString:@"blob"] || [s isEqualToString:@"data"] || [s isEqualToString:@"about"])) { ok(WKNavigationActionPolicyAllow); return; }
  ok(WKNavigationActionPolicyCancel); outside(u); }
- (WKWebView*)webView:(WKWebView*)w createWebViewWithConfiguration:(WKWebViewConfiguration*)c forNavigationAction:(WKNavigationAction*)a windowFeatures:(WKWindowFeatures*)f { outside(a.request.URL); return nil; }
- (void)webView:(WKWebView*)w navigationAction:(WKNavigationAction*)a didBecomeDownload:(WKDownload*)d API_AVAILABLE(macos(11.3)) { d.delegate = self; }
- (void)webView:(WKWebView*)w navigationResponse:(WKNavigationResponse*)a didBecomeDownload:(WKDownload*)d API_AVAILABLE(macos(11.3)) { d.delegate = self; }
- (void)download:(WKDownload*)d decideDestinationUsingResponse:(NSURLResponse*)r suggestedFilename:(NSString*)name completionHandler:(void (^)(NSURL*))done API_AVAILABLE(macos(11.3)) {
  NSSavePanel* p = [NSSavePanel savePanel]; p.nameFieldStringValue = name ?: @"woodshed-backup.json"; p.directoryURL = [NSFileManager.defaultManager URLsForDirectory:NSDownloadsDirectory inDomains:NSUserDomainMask].firstObject;
  [p beginSheetModalForWindow:_view.window completionHandler:^(NSModalResponse x) { if (x != NSModalResponseOK) { done(nil); return; } [NSFileManager.defaultManager removeItemAtURL:p.URL error:nil]; done(p.URL); /* the panel already asked about replacing */ }]; }
- (void)webView:(WKWebView*)w didFinishNavigation:(WKNavigation*)n { if (_onLoaded) _onLoaded(); }
- (void)webView:(WKWebView*)w didFailProvisionalNavigation:(WKNavigation*)n withError:(NSError*)e { if (_video || e.code == NSURLErrorCancelled || [e.domain isEqualToString:@"WebKitErrorDomain"]) return;
  [w loadHTMLString:@"<meta name=color-scheme content=dark><body style='background:#0c0e0d;color:#e9e4d8;font:17px -apple-system;display:grid;place-content:center;height:95vh;text-align:center'><p>Woodshed couldn’t be reached. Check the internet connection.</p><p><a style='color:#e0a04a' href='https://playwoodshed.app/'>Try again</a></p>" baseURL:nil]; }
- (void)webViewWebContentProcessDidTerminate:(WKWebView*)w { [w reload]; }
- (void)webView:(WKWebView*)w requestMediaCapturePermissionForOrigin:(WKSecurityOrigin*)o initiatedByFrame:(WKFrameInfo*)f type:(WKMediaCaptureType)t decisionHandler:(void (^)(WKPermissionDecision))ok API_AVAILABLE(macos(12.0)) { ok(!_video && f.isMainFrame && [o.host isEqualToString:@"playwoodshed.app"] && t == WKMediaCaptureTypeMicrophone ? WKPermissionDecisionGrant : WKPermissionDecisionDeny); }
- (void)webView:(WKWebView*)w runOpenPanelWithParameters:(WKOpenPanelParameters*)q initiatedByFrame:(WKFrameInfo*)f completionHandler:(void (^)(NSArray<NSURL*>*))done { NSOpenPanel* p = [NSOpenPanel openPanel]; p.allowsMultipleSelection = q.allowsMultipleSelection; p.canChooseDirectories = q.allowsDirectories; [p beginSheetModalForWindow:w.window completionHandler:^(NSModalResponse r) { done(r == NSModalResponseOK ? p.URLs : nil); }]; }
- (NSAlert*)box:(NSString*)t { NSAlert* a = [NSAlert new]; a.messageText = @"Woodshed"; a.informativeText = t; [a addButtonWithTitle:@"OK"]; return a; }
- (void)webView:(WKWebView*)w runJavaScriptAlertPanelWithMessage:(NSString*)t initiatedByFrame:(WKFrameInfo*)f completionHandler:(void (^)(void))done { [[self box:t] beginSheetModalForWindow:w.window completionHandler:^(NSModalResponse) { done(); }]; }
- (void)webView:(WKWebView*)w runJavaScriptConfirmPanelWithMessage:(NSString*)t initiatedByFrame:(WKFrameInfo*)f completionHandler:(void (^)(BOOL))done { NSAlert* a = [self box:t]; [a addButtonWithTitle:@"Cancel"]; [a beginSheetModalForWindow:w.window completionHandler:^(NSModalResponse r) { done(r == NSAlertFirstButtonReturn); }]; }
- (void)webView:(WKWebView*)w runJavaScriptTextInputPanelWithPrompt:(NSString*)t defaultText:(NSString*)d initiatedByFrame:(WKFrameInfo*)f completionHandler:(void (^)(NSString*))done { NSAlert* a = [self box:t]; [a addButtonWithTitle:@"Cancel"]; NSTextField* x = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 260, 24)]; x.stringValue = d ?: @""; a.accessoryView = x; a.window.initialFirstResponder = x; [a beginSheetModalForWindow:w.window completionHandler:^(NSModalResponse r) { done(r == NSAlertFirstButtonReturn ? x.stringValue : nil); }]; }
@end

static NSWindow *g_wnd, *g_extWnd; static Page *g_page, *g_ext; static NSString* g_extUrl;
static NSString* resource(NSString* n) { return [NSString stringWithContentsOfFile:[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:n] encoding:NSUTF8StringEncoding error:nil] ?: @""; }
static NSWindow* window(NSString* title, NSRect r, Page* p, id<NSWindowDelegate> d) { NSWindow* w = [[NSWindow alloc] initWithContentRect:r styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
  w.title = title; w.releasedWhenClosed = NO; w.titlebarAppearsTransparent = YES; w.backgroundColor = [NSColor colorWithSRGBRed:12 / 255. green:14 / 255. blue:13 / 255. alpha:1]; w.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua]; w.contentView = p.view; w.delegate = d; w.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary; [w makeFirstResponder:p.view]; return w; }

static void onTimer(int id); static void onMic(bool yes); static void onVideo(const json& m); static bool g_quiet = false; // run by the tests, without a window
static struct Mac : Plat {
void post(const std::string& s) override { [g_page post:s]; }
void run(std::function<void()> f) override { dispatch_async(dispatch_get_main_queue(), ^{ f(); }); }
void after(int id, int ms) override { static int turn[8]; int t = ++turn[id]; dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)ms * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{ if (t == turn[id]) onTimer(id); }); }
std::pair<const uint8_t*, size_t> builtin(const std::string& name) override { // AMP_CLEAN, CAB_CAB112, KIT_STUDIO, KITX_STUDIO
  static std::map<std::string, NSData*> kept; std::string n = name; for (auto& c : n) c = (char)tolower(c); auto i = n.find('_'); if (i == std::string::npos) return {nullptr, 0}; std::string k = n.substr(0, i), f = n.substr(i + 1); f = k == "amp" ? f + ".nam" : k == "cab" ? f + ".f32" : k == "kit" ? "kits/" + f + ".ogg" : "kits/" + f + ".idx";
  auto& d = kept[f]; if (!d) d = [NSData dataWithContentsOfFile:[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:ns("data/" + f)]]; if (!d) return {nullptr, 0}; return {(const uint8_t*)d.bytes, d.length}; }
bool mic(std::string& err) override { if (g_quiet) return true; switch ([AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio]) {
    case AVAuthorizationStatusAuthorized: return true;
    case AVAuthorizationStatusNotDetermined: err = "Your Mac is asking whether Woodshed may use the microphone. That's how it hears your guitar, so choose Allow."; [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL yes) { run([yes] { onMic(yes); }); }]; return false;
    default: err = "Your Mac isn't letting Woodshed hear your guitar. Open System Settings, Privacy & Security, Microphone, turn Woodshed on, then open Woodshed again."; return false; } }
std::string pick(bool amp) override { NSOpenPanel* p = [NSOpenPanel openPanel]; p.message = amp ? @"Choose an amp capture (.nam)" : @"Choose a cab IR (.wav)";
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
  p.allowedFileTypes = amp ? @[ @"nam" ] : @[ @"wav" ];
#pragma clang diagnostic pop
  return [p runModal] == NSModalResponseOK && p.URL ? str(p.URL.path) : ""; }
void reveal(const fs::path& f) override { [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:ns(u8(f)) isDirectory:YES]]; }
void browse(const std::string& u) override { outside([NSURL URLWithString:ns(u)]); }
void fullscreen() override { [g_wnd toggleFullScreen:nil]; }
void theme(bool dark, long v) override { g_wnd.appearance = [NSAppearance appearanceNamed:dark ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua]; if (v >= 0) g_wnd.backgroundColor = [NSColor colorWithSRGBRed:(v >> 16) / 255. green:(v >> 8 & 255) / 255. blue:(v & 255) / 255. alpha:1]; }
void extOpen(const std::string& url) override {
  NSURL* u = [NSURL URLWithString:ns(url)]; if (!u) return; if (g_extWnd) { [g_extWnd makeKeyAndOrderFront:nil]; if (![g_extUrl isEqualToString:ns(url)]) { g_extUrl = ns(url); [g_ext.view loadRequest:[NSURLRequest requestWithURL:u]]; } return; }
  bool wide = url.find("youtube.com") != std::string::npos; NSRect s = (g_wnd.screen ?: NSScreen.mainScreen).visibleFrame, m = g_wnd.frame; CGFloat W = std::min<CGFloat>(wide ? 900 : 560, s.size.width), H = std::min<CGFloat>(wide ? 640 : 860, s.size.height - 30);
  g_ext = [[Page alloc] initVideo:YES scripts:@[ resource(@"bridge.js") ] everyFrame:nil]; g_ext.onMessage = ^(NSString* t) { try { json j = json::parse(str(t)); if (j.is_object()) onVideo(j); } catch (...) {} };
  g_extWnd = window(@"Woodshed video", NSMakeRect(std::clamp<CGFloat>(NSMaxX(m) - W - 20, s.origin.x, NSMaxX(s) - W), std::clamp<CGFloat>(NSMaxY(m) - H - 60, s.origin.y, std::max(s.origin.y, NSMaxY(s) - H - 30)), W, H), g_ext, (id<NSWindowDelegate>)NSApp.delegate); g_extUrl = ns(url); [g_extWnd makeKeyAndOrderFront:nil]; [g_ext.view loadRequest:[NSURLRequest requestWithURL:u]]; }
void extClose() override { [g_extWnd close]; }
void extSend(const std::string& m) override { [g_ext post:m]; }
} g_plat;
static Core g{g_plat};

static void onTimer(int id) { g.timer(id); } static void onMic(bool yes) { if (yes) g.powerOn(); else g_plat.mic(g.g_err); g.pushState(); } static void onVideo(const json& m) { g.emit({{"ev", "ext"}, {"m", m}}); }

// An interface was plugged in or pulled out
static void devicesChanged() { static int turn = 0; int t = ++turn; dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 600 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{ if (t != turn) return;
    if (g.g_asio.running() && !g.g_asio.alive()) { std::string n = g.g_asio.name; g.powerOff(); g.g_err = "\"" + n + "\" was unplugged."; } else if (g.g_asio.running() && g.g_asio.fallback && g.S.driver != g.g_asio.name) { auto ds = listDevices(); if (ds.size() && !chooseDevice(ds, g.S.driver)->fallback) g.powerOn(); } g.pushState(); }); }

@interface App : NSObject <NSApplicationDelegate, NSWindowDelegate>
@property id<NSObject> awake; @property (copy) NSString* tryFile;
@end
@implementation App
- (NSMenuItem*)item:(NSString*)t to:(NSMenu*)m key:(NSString*)k mask:(NSEventModifierFlags)f act:(SEL)a tag:(NSInteger)n { NSMenuItem* i = [[NSMenuItem alloc] initWithTitle:t action:a keyEquivalent:k]; i.keyEquivalentModifierMask = f; i.tag = n; [m addItem:i]; return i; }
- (NSMenu*)menu:(NSString*)t in:(NSMenu*)bar { NSMenuItem* i = [NSMenuItem new]; NSMenu* m = [[NSMenu alloc] initWithTitle:t]; i.submenu = m; [bar addItem:i]; return m; }
- (void)menus { NSMenu* b = [NSMenu new]; const auto C = NSEventModifierFlagCommand; const auto CS = C | NSEventModifierFlagShift; NSMenu* m = [self menu:@"Woodshed" in:b];
  [self item:@"About Woodshed" to:m key:@"" mask:C act:@selector(orderFrontStandardAboutPanel:) tag:0]; [m addItem:NSMenuItem.separatorItem]; [self item:@"Add Plug-ins to Logic Pro…" to:m key:@"" mask:C act:@selector(plugin:) tag:0]; [self item:@"Remove Plug-ins from Logic Pro" to:m key:@"" mask:C act:@selector(unplug:) tag:0]; [m addItem:NSMenuItem.separatorItem]; [self item:@"Hide Woodshed" to:m key:@"h" mask:C act:@selector(hide:) tag:0]; [self item:@"Hide Others" to:m key:@"h" mask:C | NSEventModifierFlagOption act:@selector(hideOtherApplications:) tag:0]; [m addItem:NSMenuItem.separatorItem]; [self item:@"Quit Woodshed" to:m key:@"q" mask:C act:@selector(terminate:) tag:0];
  m = [self menu:@"Edit" in:b]; [self item:@"Undo" to:m key:@"z" mask:C act:@selector(undo:) tag:0]; [self item:@"Redo" to:m key:@"z" mask:CS act:@selector(redo:) tag:0]; [m addItem:NSMenuItem.separatorItem]; [self item:@"Cut" to:m key:@"x" mask:C act:@selector(cut:) tag:0]; [self item:@"Copy" to:m key:@"c" mask:C act:@selector(copy:) tag:0]; [self item:@"Paste" to:m key:@"v" mask:C act:@selector(paste:) tag:0]; [self item:@"Select All" to:m key:@"a" mask:C act:@selector(selectAll:) tag:0];
  m = [self menu:@"Play" in:b]; SEL k = @selector(play:); // tag: function key number, +100 with Shift. Same shortcuts as on Windows, since Mac laptops keep the F keys for brightness and volume
  [self item:@"Drums: Play or Stop" to:m key:@"d" mask:C act:k tag:3]; [self item:@"Drums: Fill" to:m key:@"d" mask:CS act:k tag:103]; [m addItem:NSMenuItem.separatorItem]; [self item:@"Loop: Record, Play, Add a Layer" to:m key:@"l" mask:C act:k tag:6]; [self item:@"Loop: Undo a Layer" to:m key:@"l" mask:CS act:k tag:106]; [self item:@"Loop: Stop" to:m key:@"." mask:C act:k tag:7]; [m addItem:NSMenuItem.separatorItem];
  [self item:@"Tuner" to:m key:@"t" mask:C act:k tag:8]; [self item:@"Record Your Guitar" to:m key:@"r" mask:CS act:k tag:9]; [self item:@"Rotary Speaker Slow or Fast" to:m key:@"e" mask:C act:k tag:4];
  m = [self menu:@"View" in:b]; [self item:@"Reload Page" to:m key:@"r" mask:C act:@selector(again:) tag:0]; [self item:@"Enter Full Screen" to:m key:@"f" mask:C | NSEventModifierFlagControl act:@selector(toggleFullScreen:) tag:0];
  m = [self menu:@"Window" in:b]; [self item:@"Minimize" to:m key:@"m" mask:C act:@selector(performMiniaturize:) tag:0]; [self item:@"Close Window" to:m key:@"w" mask:C act:@selector(performClose:) tag:0]; NSApp.windowsMenu = m; NSApp.mainMenu = b; }
- (NSArray<NSString*>*)plugNames { return @[ @"Woodshed Rig.component", @"Woodshed Vocal.component" ]; }
- (NSURL*)plugHome:(NSString*)n { return [[NSFileManager.defaultManager URLsForDirectory:NSLibraryDirectory inDomains:NSUserDomainMask].firstObject URLByAppendingPathComponent:[@"Audio/Plug-Ins/Components/" stringByAppendingString:n]]; }
- (BOOL)plugged:(NSString*)n { return [NSFileManager.defaultManager fileExistsAtPath:[self plugHome:n].path]; }
- (BOOL)anyPlugged { for (NSString* n in self.plugNames) if ([self plugged:n]) return YES; return NO; }
- (NSString*)putPlugin:(NSString*)n { NSFileManager* f = NSFileManager.defaultManager; NSURL *from = [NSBundle.mainBundle.resourceURL URLByAppendingPathComponent:n], *to = [self plugHome:n]; NSError* e = nil; [f createDirectoryAtURL:to.URLByDeletingLastPathComponent withIntermediateDirectories:YES attributes:nil error:nil]; if ([self plugged:n] && ![f removeItemAtURL:to error:&e]) return e.localizedDescription ?: @"Unknown problem"; if (![f copyItemAtURL:from toURL:to error:&e]) return e.localizedDescription ?: @"Unknown problem";
  // The player has already allowed Woodshed and asked for this copy, so it shouldn't carry the zip's "downloaded" mark: Logic would refuse to load it.
  removexattr(to.path.fileSystemRepresentation, "com.apple.quarantine", XATTR_NOFOLLOW); for (NSString* q in [f enumeratorAtPath:to.path]) removexattr([to.path stringByAppendingPathComponent:q].fileSystemRepresentation, "com.apple.quarantine", XATTR_NOFOLLOW); return nil; }
- (void)tellUser:(NSString*)t more:(NSString*)m { NSAlert* a = [NSAlert new]; a.messageText = t; a.informativeText = m; [a beginSheetModalForWindow:g_wnd completionHandler:nil]; }
- (void)plugin:(id)s { for (NSString* n in self.plugNames) if (NSString* e = [self putPlugin:n]) { [self tellUser:@"The plug-ins couldn’t be added" more:e]; return; }
  [self tellUser:@"Two plug-ins are ready for Logic Pro" more:@"Quit and reopen Logic if it’s running. Then click an empty Audio FX slot on a track and choose Audio Units, Woodshed.\n\nWoodshed Rig: pedals, amp and cab for guitar. Use the Rig here or in Logic, not both at once, or you’ll hear your guitar twice.\n\nWoodshed Vocal: tube preamp, compressor and EQ for voices and more.\n\nThey work in GarageBand too."]; }
- (void)unplug:(id)s { if (!self.anyPlugged) { [self tellUser:@"The plug-ins aren’t in Logic Pro" more:@"There’s nothing to remove."]; return; } for (NSString* n in self.plugNames) { NSError* e = nil; if ([self plugged:n] && ![NSFileManager.defaultManager removeItemAtURL:[self plugHome:n] error:&e]) { [self tellUser:@"A plug-in couldn’t be removed" more:e.localizedDescription ?: @""]; return; } } [self tellUser:@"The plug-ins are removed from Logic Pro" more:@"Songs that used them keep their settings and will find them again if you add them back."]; }
- (void)refreshPlugin { if (!self.anyPlugged) return; NSString* (^v)(NSURL*) = ^(NSURL* u) { return [[NSDictionary dictionaryWithContentsOfURL:[u URLByAppendingPathComponent:@"Contents/Info.plist"]] objectForKey:@"CFBundleVersion"] ?: @""; }; for (NSString* n in self.plugNames) if (![v([self plugHome:n]) isEqualToString:v([NSBundle.mainBundle.resourceURL URLByAppendingPathComponent:n])]) [self putPlugin:n]; } // a new version of the app brings the plug-ins along
- (void)play:(NSMenuItem*)i { [g_page.view evaluateJavaScript:[NSString stringWithFormat:@"dispatchEvent(new KeyboardEvent('keydown',{key:'F%ld',shiftKey:%s,bubbles:true}))", (long)(i.tag % 100), i.tag > 100 ? "true" : "false"] completionHandler:nil]; }
- (void)again:(id)s { if (ours(g_page.view.URL)) [g_page.view reload]; else [self home]; }
- (void)home { [g_page.view loadRequest:[NSURLRequest requestWithURL:[NSURL URLWithString:kHome]]]; }
- (void)applicationDidFinishLaunching:(NSNotification*)n {
  self.awake = [NSProcessInfo.processInfo beginActivityWithOptions:NSActivityUserInitiated | NSActivityLatencyCritical reason:@"Playing guitar"]; [self menus]; // no naps while you play
  NSMutableArray* js = [NSMutableArray new]; for (int i = 0; i < 4; i++) [js addObject:resource([NSString stringWithFormat:@"art%d.js", i])]; [js addObject:resource(@"vocal.js")]; g_page = [[Page alloc] initVideo:NO scripts:js everyFrame:resource(@"app.js")]; g_page.onMessage = ^(NSString* t) { g.command(str(t)); };
  NSRect s = NSScreen.mainScreen.visibleFrame; g_wnd = window(@"Woodshed", NSMakeRect(0, 0, std::min<CGFloat>(1360, s.size.width), std::min<CGFloat>(880, s.size.height - 30)), g_page, self); g_wnd.contentMinSize = NSMakeSize(960, 600); [g_wnd center]; g_wnd.frameAutosaveName = @"Woodshed"; [g_wnd makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
  [self refreshPlugin]; if (self.tryFile) [self tryOut]; [self home]; }
- (void)tryOut { NSString* f = self.tryFile; __block BOOL done = NO; g_page.onLoaded = ^{ if (done) return; done = YES; dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 4 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{ // --try script.js: run a script in the page, print what it returns, save a picture (used by the build checks)
      [g_page.view callAsyncJavaScript:[NSString stringWithContentsOfFile:f encoding:NSUTF8StringEncoding error:nil] ?: @"" arguments:nil inFrame:nil inContentWorld:WKContentWorld.pageWorld completionHandler:^(id r, NSError* e) { printf("%s\n", str([NSString stringWithFormat:@"%@", e ? e.description : r]).c_str()); fflush(stdout);
        [g_page.view takeSnapshotWithConfiguration:nil completionHandler:^(NSImage* im, NSError*) { NSBitmapImageRep* b = im.TIFFRepresentation ? [NSBitmapImageRep imageRepWithData:im.TIFFRepresentation] : nil; [[b representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[f stringByAppendingString:@".png"] atomically:YES]; [NSApp terminate:nil]; }]; }]; }); }; }
- (void)windowWillClose:(NSNotification*)n { if (n.object == g_wnd) { [NSApp terminate:nil]; return; } if (n.object != g_extWnd) return; [g_ext.view stopLoading]; [g_ext.view.configuration.userContentController removeAllUserScripts]; [g_ext.view.configuration.userContentController removeScriptMessageHandlerForName:@"ws"]; [g_ext.view loadHTMLString:@"" baseURL:nil]; g_extWnd = nil; g_ext = nil; g_extUrl = nil; g.emit({{"ev", "ext"}, {"m", {{"closed", true}}}}); }
- (void)applicationWillTerminate:(NSNotification*)n { g.quit(); }
- (BOOL)applicationShouldHandleReopen:(NSApplication*)a hasVisibleWindows:(BOOL)v { if (!v) [g_wnd makeKeyAndOrderFront:nil]; return YES; }
@end

int appMain(int argc, const char** argv) { @autoreleasepool {
  NSString* tryFile = nil; for (int i = 1; i < argc; i++) { if (!strcmp(argv[i], "--headless")) g.g_headless = g_quiet = true; /* used by the tests: same engine, driven over stdin */ if (!strcmp(argv[i], "--try") && i + 1 < argc) tryFile = ns(argv[i + 1]); }
  auto dir = [](NSSearchPathDirectory d) { return fromU8(str([NSFileManager.defaultManager URLsForDirectory:d inDomains:NSUserDomainMask].firstObject.path)); }; g.g_data = dir(NSApplicationSupportDirectory) / "Woodshed"; g.g_music = dir(NSMusicDirectory) / "Woodshed";
  if (const char* h = getenv("WOODSHED_DATA")) g.g_data = h; g.setup(); g.g_asio.onPanel = [] { [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:@"/System/Applications/Utilities/Audio MIDI Setup.app"]]; };
  auto a = ws::ca::at(kAudioHardwarePropertyDevices); AudioObjectAddPropertyListenerBlock(kAudioObjectSystemObject, &a, dispatch_get_main_queue(), ^(UInt32, const AudioObjectPropertyAddress*) { devicesChanged(); });
  NSTimer* t = [NSTimer timerWithTimeInterval:.05 repeats:YES block:^(NSTimer*) { g.timer(T_METER); }]; [NSRunLoop.mainRunLoop addTimer:t forMode:NSRunLoopCommonModes];
  if (g.g_headless) { std::thread([] { std::string s; while (std::getline(std::cin, s)) g_plat.run([s] { g.command(s); }); g_plat.run([] { g.quit(); exit(0); }); }).detach(); g.pushState(); [NSRunLoop.mainRunLoop run]; return 0; }
  [NSApplication sharedApplication]; static App* app = [App new]; app.tryFile = tryFile; NSApp.delegate = app; NSApp.activationPolicy = NSApplicationActivationPolicyRegular; [NSApp run]; return 0; } }
