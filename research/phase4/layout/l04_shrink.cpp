// L04: when does VC7.1 shrink-wrap a callee-saved push (push/pop around the one region that uses it) versus
// pushing it in the entry block (every exit pops)? 0x7DEE0 shape: early returns, then an EBX-param call.
volatile int g_sink; int g_state; short g_name[16]; char g_act;
struct W { int a; char act; int b; };
W g_w1, g_w2;
// EBX-param callee: 'this' used twice after an opaque call, only load/store through it.
static void (*volatile g_fp)();
__declspec(noinline) void Show(W *w, int x) { g_sink = x; g_fp(); w->b = 1; g_fp(); w->a = 2; }
__declspec(noinline) void Rel(W *w) { g_sink = w->a; }
__declspec(noinline) int Len(const short *s) { int n = 0; while (s[n]) n++; return n; }
#define TAIL Show(&g_w1, 5); if (g_w2.act) Rel(&g_w2); g_sink = 3;
__declspec(noinline) void S1(int *st) { if (*st != 0x11) return; TAIL }
__declspec(noinline) void S2(int *st) { if (*st != 0x11) return; if (Len(g_name) == 0) return; TAIL }
__declspec(noinline) void S3(int *st) { if (*st != 0x11) return; int n = 0; while (g_name[n]) n++; if (n == 0) return; TAIL }
__declspec(noinline) void S4(int *st) { if (*st == 0x11) { int n = 0; while (g_name[n]) n++; if (n != 0) { TAIL } } }
__declspec(noinline) void S5(int *st) { if (*st != 0x11) return; Show(&g_w1, 5); }
__declspec(noinline) void S6(int *st) { if (*st != 0x11) return; g_fp(); Show(&g_w1, 5); g_fp(); }
__declspec(noinline) void S7(int *st) { if (*st != 0x11) return; int n = 0; while (g_name[n]) n++; if (n == 0) return; Show(&g_w1, 5); }
extern "C" __declspec(dllexport) void HarnessEntry() { S1(&g_state); S2(&g_state); S3(&g_state); S4(&g_state); S5(&g_state); S6(&g_state); S7(&g_state); }
