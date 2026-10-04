// C08: do zero constants of different types share one CSE (count toward one register)?
void (*volatile g_fp)();
enum E { E0, E1 };
struct S { int a, b, c; E d, e; void *p, *q; unsigned u; };
S g_s[16];
#define CALL g_fp()
__declspec(noinline) void IE(S *s) { s->a = 0; CALL; s->b = 0; CALL; s->c = 0; CALL; s->d = E0; CALL; s->e = E0; CALL; }
__declspec(noinline) void IP(S *s) { s->a = 0; CALL; s->b = 0; CALL; s->c = 0; CALL; s->p = 0; CALL; s->q = 0; CALL; }
__declspec(noinline) void IU(S *s) { s->a = 0; CALL; s->b = 0; CALL; s->c = 0; CALL; s->u = 0; CALL; s->u = 0u; CALL; }
__declspec(noinline) void II(S *s) { s->a = 0; CALL; s->b = 0; CALL; s->c = 0; CALL; s->d = (E)0; CALL; s->a = 0; CALL; }
extern "C" __declspec(dllexport) void HarnessEntry(int k) { IE(&g_s[0]); IP(&g_s[1]); IU(&g_s[2]); II(&g_s[3]); }
