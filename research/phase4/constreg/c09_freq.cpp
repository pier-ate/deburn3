// C09: are constant uses weighted by block frequency? (0x19CD10: game uses immediates for 1 in switch arms.)
void (*volatile g_fp)();
int (*volatile g_fi)();
struct S { int ph, a, b, c, d; bool x, y, z; };
S g_s[8];
#define CALL g_fp()
// 6 uses of 1 spread over switch arms, all across calls
__declspec(noinline) void W0(S *s) { switch (s->ph) { case 0: s->a = 1; CALL; s->x = true; break; case 1: s->b = 1; CALL; s->y = true; break; case 2: s->c = 1; CALL; s->z = true; break; case 3: s->d = 1; CALL; break; } }
// + entry compare with 1
__declspec(noinline) void W1(S *s) { if (g_fi() != 1) return; switch (s->ph) { case 0: s->a = 1; CALL; s->x = true; break; case 1: s->b = 1; CALL; s->y = true; break; case 2: s->c = 1; CALL; s->z = true; break; case 3: s->d = 1; CALL; break; } }
// straight line, 6 uses
__declspec(noinline) void W2(S *s) { s->a = 1; CALL; s->x = true; s->b = 1; CALL; s->y = true; s->c = 1; CALL; s->z = true; }
// 5 uses inside if-arms (two levels)
__declspec(noinline) void W3(S *s) { if (s->ph) { s->a = 1; CALL; s->b = 1; CALL; s->c = 1; CALL; s->d = 1; CALL; s->ph = 1; CALL; } }
// 7 dword uses in switch arms
__declspec(noinline) void W4(S *s) { switch (s->ph) { case 0: s->a = 1; CALL; s->b = 1; break; case 1: s->b = 1; CALL; s->c = 1; break; case 2: s->c = 1; CALL; s->d = 1; break; case 3: s->d = 1; CALL; break; } }
extern "C" __declspec(dllexport) void HarnessEntry(int k) { W0(&g_s[0]); W1(&g_s[1]); W2(&g_s[2]); W3(&g_s[3]); W4(&g_s[4]); }
