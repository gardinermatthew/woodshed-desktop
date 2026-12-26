// Thin wrapper around Microsoft Edge WebView2, the browser engine built into Windows.
#pragma once
#include <windows.h>
#include <shellapi.h>
#include <functional>
#include <string>
#include <vector>
#include "WebView2.h"
namespace ws {
inline bool same(REFIID a, const wchar_t* s) { IID b; return SUCCEEDED(IIDFromString(s, &b)) && IsEqualIID(a, b); }
// One reference-counted callback object for any WebView2 "handler" interface
template <class I, class A, class B> struct Handler : I {
  LONG n = 0; const IID& iid; std::function<HRESULT(A, B)> f; Handler(const IID& i, std::function<HRESULT(A, B)> g) : iid(i), f(std::move(g)) {}
  ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&n); } ULONG STDMETHODCALLTYPE Release() override { LONG k = InterlockedDecrement(&n); if (!k) delete this; return k; }
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID r, void** o) override { if (!o) return E_POINTER; if (IsEqualIID(r, IID_IUnknown) || IsEqualIID(r, iid)) { *o = static_cast<I*>(this); AddRef(); return S_OK; } *o = nullptr; return E_NOINTERFACE; }
  HRESULT STDMETHODCALLTYPE Invoke(A a, B b) override { return f(a, b); } virtual ~Handler() = default; };
#define WS_ON(I, A, B, ...) new Handler<I, A, B>(IID_##I, [=, this](A a, B b) -> HRESULT { (void)a; (void)b; __VA_ARGS__; return S_OK; })

class WebView {
  HWND w_ = 0; ICoreWebView2Controller* c_ = nullptr; ICoreWebView2* v_ = nullptr; std::wstring home_, origin_; std::vector<std::wstring> js_; std::function<void(const std::wstring&)> on_;
  static std::wstring take(LPWSTR s) { std::wstring r = s ? s : L""; CoTaskMemFree(s); return r; }
  bool ext_ = false; // the video window: only YouTube and Instagram pages
  bool ours(const std::wstring& u) const { return ext_ ? videoSite(u, false) : u.rfind(origin_, 0) == 0; }
  static void outside(const std::wstring& u) { if (u.rfind(L"https://", 0) == 0 || u.rfind(L"http://", 0) == 0 || u.rfind(L"mailto:", 0) == 0) ShellExecuteW(0, L"open", u.c_str(), 0, 0, SW_SHOWNORMAL); }
  void fail(const wchar_t* t) { MessageBoxW(w_, t, L"Woodshed", MB_ICONERROR); }
  void ready() {
    EventRegistrationToken k; ICoreWebView2Settings* s = nullptr; if (SUCCEEDED(v_->get_Settings(&s)) && s) { s->put_IsStatusBarEnabled(FALSE); s->Release(); }
    v_->add_WebMessageReceived(WS_ON(ICoreWebView2WebMessageReceivedEventHandler, ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs*, { LPWSTR u = 0, m = 0; b->get_Source(&u); if (ours(take(u)) && SUCCEEDED(b->TryGetWebMessageAsString(&m))) on_(take(m)); }), &k);
    v_->add_NewWindowRequested(WS_ON(ICoreWebView2NewWindowRequestedEventHandler, ICoreWebView2*, ICoreWebView2NewWindowRequestedEventArgs*, { LPWSTR u = 0; b->get_Uri(&u); b->put_Handled(TRUE); outside(take(u)); }), &k);
    v_->add_NavigationStarting(WS_ON(ICoreWebView2NavigationStartingEventHandler, ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs*, { LPWSTR u = 0; b->get_Uri(&u); auto q = take(u); if (!ours(q) && !(ext_ && videoSite(q, true)) && q.rfind(L"blob:", 0) != 0 && q.rfind(L"data:", 0) != 0 && q.rfind(L"about:", 0) != 0) { b->put_Cancel(TRUE); outside(q); } }), &k);
    for (size_t i = 0; i + 1 < js_.size(); i++) v_->AddScriptToExecuteOnDocumentCreated(js_[i].c_str(), WS_ON(ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler, HRESULT, LPCWSTR, {})); // pictures first; the screens still work without them
    v_->AddScriptToExecuteOnDocumentCreated(js_.back().c_str(), WS_ON(ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler, HRESULT, LPCWSTR, { v_->Navigate(home_.c_str()); }));
  }
public:
  explicit WebView(bool ext = false) : ext_(ext) {}
  // an https page on YouTube or Instagram. signIn also allows the pages those sites send you to when you log in
  static bool videoSite(const std::wstring& u, bool signIn) { if (u.rfind(L"https://", 0) != 0) return false; auto e = u.find_first_of(L"/?#", 8); std::wstring h = u.substr(8, e == std::wstring::npos ? e : e - 8); if (h.find_first_of(L"@:\\") != std::wstring::npos) return false; for (auto& c : h) c = towlower(c);
    auto on = [&](const wchar_t* d) { std::wstring x(d); return h == x || (h.size() > x.size() && h.compare(h.size() - x.size() - 1, std::wstring::npos, L"." + x) == 0); }; return on(L"youtube.com") || on(L"instagram.com") || (signIn && (on(L"facebook.com") || on(L"accounts.google.com") || on(L"consent.google.com"))); }
  bool open() const { return v_ != nullptr; } void go(const std::wstring& u) { if (v_) v_->Navigate(u.c_str()); }
  std::wstring create(HWND w, const std::wstring& data, const wchar_t* home, const wchar_t* origin, const std::vector<std::wstring>& js, std::function<void(const std::wstring&)> on) {
    w_ = w; home_ = home; origin_ = origin; js_ = js; on_ = std::move(on); wchar_t p[MAX_PATH * 4]; GetModuleFileNameW(0, p, MAX_PATH * 4); std::wstring d(p); d = d.substr(0, d.find_last_of(L'\\') + 1) + L"WebView2Loader.dll";
    HMODULE m = LoadLibraryExW(d.c_str(), 0, LOAD_WITH_ALTERED_SEARCH_PATH); if (!m) return L"WebView2Loader.dll is missing. Keep it in the same folder as Woodshed.exe (unzip the whole folder first).";
    auto make = (decltype(&CreateCoreWebView2EnvironmentWithOptions))(void*)GetProcAddress(m, "CreateCoreWebView2EnvironmentWithOptions"); if (!make) return L"WebView2Loader.dll is damaged. Unzip Woodshed again.";
    HRESULT hr = make(0, data.c_str(), 0, WS_ON(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, HRESULT, ICoreWebView2Environment*, {
      if (FAILED(a) || !b) { fail(L"Windows couldn't start its web view."); return a; }
      b->CreateCoreWebView2Controller(w_, WS_ON(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, HRESULT, ICoreWebView2Controller*, { if (FAILED(a) || !b) { fail(L"Windows couldn't open the Woodshed page."); return a; } c_ = b; c_->AddRef(); c_->get_CoreWebView2(&v_); resize(); ready(); focus(); })); }));
    if (FAILED(hr)) return L"Woodshed needs Microsoft's WebView2 Runtime, which this PC doesn't have. Get the free \"Evergreen Bootstrapper\" from developer.microsoft.com/microsoft-edge/webview2, then open Woodshed again."; return L"";
  }
  void post(const std::wstring& s) { if (!v_) return; LPWSTR u = 0; v_->get_Source(&u); if (ours(take(u))) v_->PostWebMessageAsString(s.c_str()); }
  void resize() { if (!c_) return; RECT r; GetClientRect(w_, &r); c_->put_Bounds(r); }
  void moved() { if (c_) c_->NotifyParentWindowPositionChanged(); }
  void focus() { if (c_) c_->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC); }
  void close() { if (c_) { c_->Close(); c_->Release(); c_ = nullptr; } if (v_) { v_->Release(); v_ = nullptr; } }
};
} // namespace ws
