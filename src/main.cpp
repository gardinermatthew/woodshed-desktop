// Woodshed Desktop for Windows - the window, WebView2 and the file dialogs. The shared part is core.h.
#include "asio_host.h"
#include "core.h"
#include "webview.h"
#include <commdlg.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shlobj.h>

static const wchar_t* kHome = L"https://playwoodshed.app/";
static const wchar_t* kOrigin = L"https://playwoodshed.app/"; // only this site may talk to the engine
enum { WM_RUN = WM_APP + 1, WM_SHOWME };
static HWND g_wnd; static WebView g_web, g_ext{true}; static HWND g_extWnd; static std::wstring g_extUrl;
static fs::path known(REFKNOWNFOLDERID id) { PWSTR p = nullptr; fs::path r; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, 0, &p))) r = p; CoTaskMemFree(p); return r; }
static struct Win : Plat { // definitions follow
  void post(const std::string&) override; void run(std::function<void()>) override; void after(int, int) override; std::pair<const uint8_t*, size_t> builtin(const std::string&) override; std::string pick(bool) override; void reveal(const fs::path&) override; void browse(const std::string&) override;
  void fullscreen() override; void theme(bool, long) override; void extOpen(const std::string&) override; void extClose() override; void extSend(const std::string&) override; } g_plat;
static Core g{g_plat};
void Win::post(const std::string& s) { g_web.post(widen(s)); }
void Win::run(std::function<void()> f) { auto* p = new std::function<void()>(std::move(f)); if (!PostMessageW(g_wnd, WM_RUN, 0, (LPARAM)p)) delete p; }
void Win::after(int id, int ms) { SetTimer(g_wnd, id, ms, 0); }
void Win::reveal(const fs::path& p) { ShellExecuteW(g_wnd, L"open", p.c_str(), 0, 0, SW_SHOWNORMAL); }
void Win::browse(const std::string& u) { ShellExecuteW(g_wnd, L"open", widen(u).c_str(), 0, 0, SW_SHOWNORMAL); }
void Win::theme(bool d, long v) { BOOL dark = d; DwmSetWindowAttribute(g_wnd, 20, &dark, sizeof dark); if (v >= 0) { COLORREF col = RGB(v >> 16, v >> 8 & 255, v & 255); DwmSetWindowAttribute(g_wnd, 35, &col, sizeof col); } }
std::pair<const uint8_t*, size_t> Win::builtin(const std::string& name) { std::wstring n = widen(name); HMODULE m = GetModuleHandleW(nullptr); HRSRC r = FindResourceW(m, n.c_str(), (LPCWSTR)RT_RCDATA); if (!r) return {nullptr, 0}; return {(const uint8_t*)LockResource(LoadResource(m, r)), SizeofResource(m, r)}; }

// ---------- file pickers ----------
static std::string pickFile(const wchar_t* title, const wchar_t* filter) { wchar_t f[2048] = {0}; OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = g_wnd; o.lpstrFilter = filter; o.lpstrFile = f; o.nMaxFile = 2047; o.lpstrTitle = title; o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY; return GetOpenFileNameW(&o) ? narrow(f) : ""; }
std::string Win::pick(bool amp) { return amp ? pickFile(L"Choose an amp capture", L"Amp captures (*.nam)\0*.nam\0") : pickFile(L"Choose a cab IR", L"Cab impulse responses (*.wav)\0*.wav\0"); }

// ---------- window: full screen, and where it was last time ----------
static WINDOWPLACEMENT g_place{sizeof(WINDOWPLACEMENT)}; static bool g_full = false;
void Win::fullscreen() {
  if (!g_full) { MONITORINFO m{sizeof m}; if (!GetWindowPlacement(g_wnd, &g_place) || !GetMonitorInfoW(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &m)) return; g_full = true; SetWindowLongPtrW(g_wnd, GWL_STYLE, (GetWindowLongPtrW(g_wnd, GWL_STYLE) & ~(LONG_PTR)WS_OVERLAPPEDWINDOW)); SetWindowPos(g_wnd, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
  else { g_full = false; SetWindowLongPtrW(g_wnd, GWL_STYLE, GetWindowLongPtrW(g_wnd, GWL_STYLE) | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_place); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
static void saveWindow() { if (g.g_headless) return; if (!g_full && !GetWindowPlacement(g_wnd, &g_place)) return; json j = {{"x", g_place.rcNormalPosition.left}, {"y", g_place.rcNormalPosition.top}, {"r", g_place.rcNormalPosition.right}, {"b", g_place.rcNormalPosition.bottom}, {"max", g_place.showCmd == SW_SHOWMAXIMIZED}}; std::ofstream(g.g_data / "window.json", std::ios::binary | std::ios::trunc) << j; }
static int restoreWindow() { try { std::ifstream f(g.g_data / "window.json", std::ios::binary); if (!f) return SW_SHOW; json j = json::parse(f); RECT r{j.at("x"), j.at("y"), j.at("r"), j.at("b")}; if (r.right - r.left < 300 || r.bottom - r.top < 300 || !MonitorFromRect(&r, MONITOR_DEFAULTTONULL)) return SW_SHOW; // that screen is gone
    WINDOWPLACEMENT p{sizeof p}; p.rcNormalPosition = r; p.showCmd = SW_HIDE; SetWindowPlacement(g_wnd, &p); return j.value("max", false) ? SW_SHOWMAXIMIZED : SW_SHOW; } catch (...) { return SW_SHOW; } }

// ---------- the video window: for reels and videos that refuse to play inside another app ----------
static std::wstring resource(const wchar_t* n) { HMODULE h = GetModuleHandleW(nullptr); HRSRC r = FindResourceW(h, n, (LPCWSTR)RT_RCDATA); return r ? widen(std::string((char*)LockResource(LoadResource(h, r)), SizeofResource(h, r))) : L""; }
static LRESULT CALLBACK extProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) { case WM_SIZE: g_ext.resize(); return 0; case WM_MOVE: g_ext.moved(); return 0; case WM_SETFOCUS: g_ext.focus(); return 0;
    case WM_DPICHANGED: { RECT* r = (RECT*)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_CLOSE: g_ext.close(); DestroyWindow(h); g_extWnd = nullptr; g_extUrl.clear(); g.emit({{"ev", "ext"}, {"m", {{"closed", true}}}}); return 0; }
  return DefWindowProcW(h, m, w, l); }
void Win::extOpen(const std::string& url) {
  std::wstring u = widen(url);
  if (g_extWnd) { if (IsIconic(g_extWnd)) ShowWindow(g_extWnd, SW_RESTORE); SetForegroundWindow(g_extWnd); if (u != g_extUrl) { g_extUrl = u; g_ext.go(u); } return; }
  static bool reg = false; if (!reg) { reg = true; WNDCLASSW c{}; c.lpfnWndProc = extProc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"WoodshedVideo"; c.hIcon = LoadIconW(c.hInstance, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); c.hbrBackground = CreateSolidBrush(RGB(12, 14, 13)); RegisterClassW(&c); }
  UINT dpi = GetDpiForWindow(g_wnd); bool wide = u.find(L"youtube.com") != std::wstring::npos; RECT r; GetWindowRect(g_wnd, &r); MONITORINFO mi{sizeof mi}; GetMonitorInfoW(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); int W = std::min<int>(MulDiv(wide ? 900 : 560, dpi, 96), mi.rcWork.right - mi.rcWork.left), H = std::min<int>(MulDiv(wide ? 640 : 900, dpi, 96), mi.rcWork.bottom - mi.rcWork.top);
  int x = std::clamp<int>(r.right - W - 20, mi.rcWork.left, mi.rcWork.right - W), y = std::clamp<int>(r.top + 40, mi.rcWork.top, mi.rcWork.bottom - H); g_extWnd = CreateWindowExW(0, L"WoodshedVideo", L"Woodshed video", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, x, y, W, H, 0, 0, GetModuleHandleW(nullptr), 0); if (!g_extWnd) return;
  BOOL dark = TRUE; DwmSetWindowAttribute(g_extWnd, 20, &dark, sizeof dark); ShowWindow(g_extWnd, SW_SHOW); g_extUrl = u;
  std::wstring err = g_ext.create(g_extWnd, (g.g_data / "WebView").wstring(), u.c_str(), L"", {resource(L"BRIDGE")}, [](const std::wstring& m) { try { json j = json::parse(narrow(m.c_str())); if (j.is_object()) g.emit({{"ev", "ext"}, {"m", j}}); } catch (...) {} }); if (!err.empty()) { g.say(narrow(err.c_str()), true); SendMessageW(g_extWnd, WM_CLOSE, 0, 0); } }
void Win::extClose() { if (g_extWnd) SendMessageW(g_extWnd, WM_CLOSE, 0, 0); }
void Win::extSend(const std::string& m) { if (g_extWnd) g_ext.post(widen(m)); }

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_SIZE: g_web.resize(); return 0;
    case WM_MOVE: g_web.moved(); return 0;
    case WM_SETFOCUS: g_web.focus(); return 0;
    case WM_DPICHANGED: { RECT* r = (RECT*)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = {MulDiv(960, GetDpiForWindow(h), 96), MulDiv(640, GetDpiForWindow(h), 96)}; return 0;
    case WM_TIMER: if (w != T_METER) KillTimer(h, w); g.timer((int)w); return 0;
    case WM_RUN: { std::unique_ptr<std::function<void()>> f((std::function<void()>*)l); (*f)(); return 0; }
    case WM_SHOWME: if (IsIconic(h)) ShowWindow(h, SW_RESTORE); SetForegroundWindow(h); return 0;
    case WM_CLOSE: g.quit(); saveWindow(); g_web.close(); DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
  } return DefWindowProcW(h, m, w, l); }

int appMain(HINSTANCE hi) {
  g.g_headless = wcsstr(GetCommandLineW(), L"--headless") != nullptr; // used by the tests: same engine, driven over stdin
  if (!g.g_headless) { CreateMutexW(0, FALSE, L"WoodshedDesktopSingle"); if (GetLastError() == ERROR_ALREADY_EXISTS) { if (HWND o = FindWindowW(L"WoodshedDesktop", 0)) PostMessageW(o, WM_SHOWME, 0, 0); return 0; } }
  CoInitializeEx(0, COINIT_APARTMENTTHREADED); SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
  PROCESS_POWER_THROTTLING_STATE t{}; t.Version = 1; t.ControlMask = 1 /*execution speed*/ | 4 /*timer resolution*/; t.StateMask = 0; SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &t, sizeof t); // stay fast when minimized
  g.g_data = known(FOLDERID_LocalAppData) / "Woodshed"; g.g_music = known(FOLDERID_Music) / "Woodshed";
  WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = hi; c.lpszClassName = L"WoodshedDesktop"; c.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); c.hbrBackground = CreateSolidBrush(RGB(12, 14, 13)); RegisterClassW(&c);
  UINT dpi = GetDpiForSystem(); g_wnd = CreateWindowExW(0, c.lpszClassName, L"Woodshed", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, std::min(MulDiv(1360, dpi, 96), GetSystemMetrics(SM_CXMAXIMIZED) - 40), std::min(MulDiv(880, dpi, 96), GetSystemMetrics(SM_CYMAXIMIZED) - 40), 0, 0, hi, 0);
  BOOL dark = TRUE; DwmSetWindowAttribute(g_wnd, 20, &dark, sizeof dark);
  g.g_asio.wnd = g_wnd; g.setup(); SetTimer(g_wnd, T_METER, 50, 0);
  if (g.g_headless) { std::thread([] { std::string s; while (std::getline(std::cin, s)) g_plat.run([s] { g.command(s); }); PostMessageW(g_wnd, WM_CLOSE, 0, 0); }).detach(); g.pushState(); }
  else { ShowWindow(g_wnd, restoreWindow()); std::vector<std::wstring> js; for (const wchar_t* n : {L"ART0", L"ART1", L"ART2", L"ART3", L"VOCAL", L"RIGJS"}) if (HRSRC r = FindResourceW(hi, n, (LPCWSTR)RT_RCDATA)) js.push_back(widen(std::string((char*)LockResource(LoadResource(hi, r)), SizeofResource(hi, r))));
    std::wstring err = g_web.create(g_wnd, (g.g_data / "WebView").wstring(), kHome, kOrigin, js, [](const std::wstring& m) { g.command(narrow(m.c_str())); });
    if (!err.empty()) { MessageBoxW(g_wnd, err.c_str(), L"Woodshed", MB_ICONERROR); return 1; } }
  MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } return 0; }
