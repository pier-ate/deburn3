// S03: which dead arm bodies keep a case label through switch lowering (label 11 sets the table range)?
volatile int g_sink;
int g_c[8];
inline void Nop() {}
inline void NopB(bool) {}
signed char g_t; bool g_f;
#define HEAD switch (g_t) { case 1: g_c[0]++; break; case 5: if (!f) g_c[1]++; break; case 8: if (!f) g_c[2]++; break; case 4: g_c[3]++; case 9: if (!f) g_c[4]++; break;
#define TAIL } g_sink = 1;
__declspec(noinline) void T0(bool f) { HEAD case 11: break; TAIL }
__declspec(noinline) void T1(bool f) { HEAD case 11: Nop(); break; TAIL }
__declspec(noinline) void T2(bool f) { HEAD case 11: f; break; TAIL }
__declspec(noinline) void T3(bool f) { HEAD case 11: {} break; TAIL }
__declspec(noinline) void T4(bool f) { HEAD case 11: if (!f) {} break; TAIL }
__declspec(noinline) void T5(bool f) { int t = 0; HEAD case 11: t = 1; break; TAIL }
__declspec(noinline) void T6(bool f) { HEAD case 11: (void)0; break; TAIL }
__declspec(noinline) void T7(bool f) { HEAD case 10: case 11: NopB(f); break; TAIL }
__declspec(noinline) void T8(bool f) { HEAD case 11: ; TAIL }
__declspec(noinline) void T9(bool f) { HEAD case 11: g_c[5] += 0; break; TAIL }
extern "C" __declspec(dllexport) void HarnessEntry() { T0(g_f); T1(g_f); T2(g_f); T3(g_f); T4(g_f); T5(g_f); T6(g_f); T7(g_f); T8(g_f); T9(g_f);}
