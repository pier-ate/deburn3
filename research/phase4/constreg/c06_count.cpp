// C06: when does a repeated 0 become a register? stores separated by opaque calls (callee-saved reg needed).
void (*volatile g_fp)();
enum E { E0, E1 };
struct S { int a, b, c, d; unsigned u; E e; void *p; short h; char ch; bool f; };
S g_s[16];
#define CALL g_fp()
__declspec(noinline) void Z2(S *s) { s->a = 0; CALL; s->b = 0; CALL; }
__declspec(noinline) void Z3(S *s) { s->a = 0; CALL; s->b = 0; CALL; s->c = 0; CALL; }
__declspec(noinline) void Z4(S *s) { s->a = 0; CALL; s->b = 0; CALL; s->c = 0; CALL; s->d = 0; CALL; }
__declspec(noinline) void Z5(S *s) { s->a = 0; CALL; s->b = 0; CALL; s->c = 0; CALL; s->d = 0; CALL; s->u = 0; CALL; }
// mixed types: int, unsigned, enum, pointer
__declspec(noinline) void M4(S *s) { s->a = 0; CALL; s->u = 0; CALL; s->e = E0; CALL; s->p = 0; CALL; }
__declspec(noinline) void M4b(S *s) { s->a = 0; CALL; s->b = 0; CALL; s->e = E0; CALL; s->p = 0; CALL; }
// compare + stores
__declspec(noinline) int C3(S *s) { if (s->a == 0) return 1; CALL; s->a = 0; CALL; s->b = 0; CALL; return 2; }
__declspec(noinline) int C4(S *s) { if (s->a == 0) return 1; CALL; s->a = 0; CALL; s->b = 0; CALL; s->c = 0; return 2; }
// same block (no calls between): scratch reg
__declspec(noinline) void B2(S *s) { s->a = 0; s->b = 0; CALL; }
__declspec(noinline) void B3(S *s) { s->a = 0; s->b = 0; s->c = 0; CALL; }
__declspec(noinline) void Bb(S *s) { s->ch = 0; s->f = false; CALL; }
__declspec(noinline) void Bh(S *s) { s->h = 0; s->a = 0; CALL; }
extern "C" __declspec(dllexport) void HarnessEntry() { Z2(&g_s[0]); Z3(&g_s[1]); Z4(&g_s[2]); Z5(&g_s[3]); M4(&g_s[4]); M4b(&g_s[5]); C3(&g_s[6]); C4(&g_s[7]); B2(&g_s[8]); B3(&g_s[9]); Bb(&g_s[10]); Bh(&g_s[11]); }
