// Built without AVX, so an old Intel Mac gets a clear message instead of a crash.
#import <Cocoa/Cocoa.h>
#include <sys/sysctl.h>
int appMain(int, const char**);
int main(int argc, const char** argv) {
#if defined(__x86_64__)
  int avx = 0, fma = 0; size_t n = sizeof avx; sysctlbyname("hw.optional.avx2_0", &avx, &n, nullptr, 0); n = sizeof fma; sysctlbyname("hw.optional.fma", &fma, &n, nullptr, 0);
  if (!avx || !fma) @autoreleasepool { [NSApplication sharedApplication]; NSAlert* a = [NSAlert new]; a.messageText = @"Woodshed needs a newer Mac"; a.informativeText = @"It runs on Apple silicon, and on Intel Macs from about 2014 on."; [a runModal]; return 1; }
#endif
  return appMain(argc, argv); }
