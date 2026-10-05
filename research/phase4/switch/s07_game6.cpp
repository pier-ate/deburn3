// S07 (esc22): the 0x1B4A0 shape (arms 1,4->9,5,8,9 + a dead label 11): which forms count 5 arms (byte table)?
volatile int g_sink; int g_c[8]; signed char g_t; bool g_f;
inline void NopB(bool) {}
#define HEAD switch (g_t) { case 1: g_c[0]++; break; case 5: if (!f) g_c[1]++; break; case 8: if (!f) g_c[2]++; break; case 4: g_c[3]++; case 9: if (!f) g_c[4]++; break;
__declspec(noinline) void V1(bool f) { HEAD case 11: default: NopB(f); break; } g_sink = 1; }
__declspec(noinline) void V2(bool f) { HEAD default: case 11: if (!f) {} break; } g_sink = 1; }
__declspec(noinline) void V3(bool f) { HEAD default: break; case 11: NopB(f); break; } g_sink = 1; }
__declspec(noinline) void V4(bool f) { HEAD case 11: NopB(f); } g_sink = 1; }
__declspec(noinline) void V5(bool f) { switch (g_t) { case 1: g_c[0]++; break; case 4: g_c[3]++; case 9: if (!f) g_c[4]++; break; case 5: if (!f) g_c[1]++; break; case 8: if (!f) g_c[2]++; break; case 11: NopB(f); break; } g_sink = 1; }
__declspec(noinline) void V6(bool f) { HEAD case 11: NopB(f); default: break; } g_sink = 1; }
extern "C" __declspec(dllexport) void HarnessEntry() { V1(g_f); V2(g_f); V3(g_f); V4(g_f); V5(g_f); V6(g_f); }
