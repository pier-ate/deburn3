// L06: when is a callee-saved register popped right after its last use (shrink-wrapped pop) vs at every exit?
// 0xB15A0 shape: push edi; call Poll(this=EDI); then branches with calls.
volatile int g_sink; int g_ph; float g_f, g_tm; char g_bs, g_en;
static void (*volatile g_fp)();
struct W { int a, b; } g_w;
__declspec(noinline) int Poll(W *w, int x, bool y) { g_sink = x + y; g_fp(); w->b = 1; g_fp(); w->a = 2; return g_sink; }
__declspec(noinline) void Snd(int c, float v) { g_sink = c; g_f = v; g_fp(); }
__declspec(noinline) void Other(int *p) { g_sink = *p; g_fp(); }
__declspec(noinline) void P1(int *me) { if (!Poll(&g_w, 0, true)) { if (*me == 0) { g_sink = 3; Snd(1, 0.2f); } else Other(me); } }
__declspec(noinline) void P2(int *me) { if (!Poll(&g_w, 0, true)) { if (*me == 0) { g_sink = 3; g_tm = g_f; Snd(1, 0.2f); } else Other(me); } }
__declspec(noinline) void P3(int *me) { if (Poll(&g_w, 0, true)) return; if (*me != 0) { Other(me); return; } g_sink = 3; Snd(1, 0.2f); }
__declspec(noinline) void P4(int *me) { if (!Poll(&g_w, 0, true)) { if (*me == 0) { if (!g_bs) { g_bs = 1; if (g_en) Snd(1, 0.2f); else Snd(2, 0.2f); } } else Other(me); } }
__declspec(noinline) void P5(int *me) { int r = Poll(&g_w, 0, true); if (!r) { if (*me == 0) { g_sink = 3; Snd(1, 0.2f); } else Other(me); } }
extern "C" __declspec(dllexport) void HarnessEntry() { int x = 0; P1(&x); P2(&x); P3(&x); P4(&x); P5(&x); }
