// C10: two uses of a constant around one call: 0 vs 1, tail call vs not.
void (*volatile g_fp)();
struct S { int a, b; };
S g_s[8]; int g_k;
#define CALL g_fp()
__declspec(noinline) void T0(S *s) { s->a = 0; CALL; s->b = 0; g_k++; }
__declspec(noinline) void T1(S *s) { s->a = 1; CALL; s->b = 1; g_k++; }
__declspec(noinline) void T0t(S *s) { s->a = 0; CALL; s->b = 0; CALL; }
__declspec(noinline) void T1t(S *s) { s->a = 1; CALL; s->b = 1; CALL; }
__declspec(noinline) void T7(S *s) { s->a = 7; CALL; s->b = 7; g_k++; }
extern "C" __declspec(dllexport) void HarnessEntry(int k) { T0(&g_s[0]); T1(&g_s[1]); T0t(&g_s[2]); T1t(&g_s[3]); T7(&g_s[4]); }
