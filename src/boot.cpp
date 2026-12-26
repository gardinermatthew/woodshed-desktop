// Built without AVX so an old PC gets a clear message instead of a crash.
#include <windows.h>
int appMain(HINSTANCE);
int WINAPI wWinMain(HINSTANCE h, HINSTANCE, PWSTR, int) {
  __builtin_cpu_init();
  if (!__builtin_cpu_supports("avx2") || !__builtin_cpu_supports("fma")) { MessageBoxW(0, L"Woodshed needs a processor with AVX2 (most PCs since about 2014).", L"Woodshed", MB_ICONERROR); return 1; }
  return appMain(h);
}
