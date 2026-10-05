// S04: when does a dword jump table become a byte-index table? Same 5 bodies as S03, label 11 kept by a dead arm.
volatile int g_sink;
int g_c[8];
inline void NopB(bool) {}
signed char g_t; bool g_f;
#define HEAD switch (g_t) { case 1: g_c[0]++; break; case 5: if (!f) g_c[1]++; break; case 8: if (!f) g_c[2]++; break; case 4: g_c[3]++; case 9: if (!f) g_c[4]++; break;
#define TAIL } g_sink = 1;
__declspec(noinline) void U0(bool f) { HEAD case 2: case 3: case 6: case 7: case 10: case 11: NopB(f); break; TAIL }
__declspec(noinline) void U1(bool f) { HEAD case 6: case 7: case 10: case 11: NopB(f); break; TAIL }
__declspec(noinline) void U2(bool f) { HEAD case 10: case 11: NopB(f); break; TAIL }
__declspec(noinline) void U3(bool f) { HEAD case 11: NopB(f); break; default: NopB(f); break; TAIL }
__declspec(noinline) void U4(bool f) { HEAD case 3: case 11: NopB(f); break; TAIL }
__declspec(noinline) void U5(bool f) { HEAD case 2: case 3: case 6: case 7: case 10: case 11: break; TAIL }
__declspec(noinline) void U6(bool f) { HEAD case 2: case 3: NopB(f); break; case 6: case 7: NopB(f); break; case 10: case 11: NopB(f); break; TAIL }
extern "C" __declspec(dllexport) void HarnessEntry() { U0(g_f); U1(g_f); U2(g_f); U3(g_f); U4(g_f); U5(g_f); U6(g_f); }
