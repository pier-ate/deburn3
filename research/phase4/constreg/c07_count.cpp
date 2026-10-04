// C07: thresholds for a zero register (continuation of C06).
void (*volatile g_fp)();
struct S { int a, b, c, d, e, f; unsigned char x, y, z, w; };
S g_s[16];
#define CALL g_fp()
// compare + 4 stores across calls
__declspec(noinline) int C5(S *s) { if (s->a == 0) return 1; CALL; s->a = 0; CALL; s->b = 0; CALL; s->c = 0; CALL; s->d = 0; return 2; }
// 5 stores, one per branch arm
__declspec(noinline) void Z5br(S *s, int k) { s->a = 0; CALL; if (k) { s->b = 0; CALL; } else { s->c = 0; CALL; } s->d = 0; CALL; s->e = 0; CALL; }
// 4 stores across calls + two in one block at the end
__declspec(noinline) void Z6(S *s) { s->a = 0; CALL; s->b = 0; CALL; s->c = 0; CALL; s->d = 0; s->e = 0; s->f = 0; }
// scratch: 3 dword in one block; 2 dword + 1 byte; 1 dword + 2 byte; 3 byte
__declspec(noinline) void D2B1(S *s) { s->a = 0; s->b = 0; s->x = 0; CALL; }
__declspec(noinline) void D1B2(S *s) { s->a = 0; s->x = 0; s->y = 0; CALL; }
__declspec(noinline) void D1B1(S *s) { s->a = 0; s->x = 0; CALL; }
// byte stores across calls
__declspec(noinline) void Bc2(S *s) { s->x = 0; CALL; s->y = 0; CALL; }
__declspec(noinline) void Bc3(S *s) { s->x = 0; CALL; s->y = 0; CALL; s->z = 0; CALL; }
// ones
__declspec(noinline) void O2(S *s) { s->a = 1; s->b = 1; CALL; }
__declspec(noinline) void O3(S *s) { s->a = 1; s->b = 1; s->c = 1; CALL; }
__declspec(noinline) void Ob2(S *s) { s->x = 1; s->y = 1; CALL; }
__declspec(noinline) void Oc5(S *s) { s->a = 1; CALL; s->b = 1; CALL; s->c = 1; CALL; s->d = 1; CALL; s->e = 1; CALL; }
extern "C" __declspec(dllexport) void HarnessEntry(int k) { C5(&g_s[0]); Z5br(&g_s[1], k); Z6(&g_s[2]); D2B1(&g_s[3]); D1B2(&g_s[4]); D1B1(&g_s[5]); Bc2(&g_s[6]); Bc3(&g_s[7]); O2(&g_s[8]); O3(&g_s[9]); Ob2(&g_s[10]); Oc5(&g_s[11]); }
