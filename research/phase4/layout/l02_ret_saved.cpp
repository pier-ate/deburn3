// L02: as L01 but with callee-saved registers live across the calls (0x1785C0 shape, stdcall stack params).
volatile int g_sink; int g_t[16]; struct S { int *p; int n; } g_s[8];
__declspec(noinline) bool __fastcall F(int *p, int a) { g_sink = a; return p[a] != 0; }
__declspec(noinline) int __fastcall G(S *s, int a, int b, int c) { g_sink = a + b + c + s->n; return g_t[b]; }
#define PRE int d = to - from; if (d < 0) d += g_s[s].n;
#define TEST !F(g_s[s].p, d)
#define CALL G(&g_s[s], from, a, to)
__declspec(noinline) int __stdcall L1(unsigned char s, int a, unsigned short from, unsigned short to) { PRE if (s == 0xFF || TEST) return 4; return CALL; }
__declspec(noinline) int __stdcall L2(unsigned char s, int a, unsigned short from, unsigned short to) { PRE if (s != 0xFF && !TEST) return CALL; return 4; }
__declspec(noinline) int __stdcall L4(unsigned char s, int a, unsigned short from, unsigned short to) { PRE if (s == 0xFF) return 4; if (TEST) return 4; return CALL; }
__declspec(noinline) int __stdcall L5(unsigned char s, int a, unsigned short from, unsigned short to) { PRE if (s == 0xFF) goto fail; if (TEST) goto fail; return CALL; fail: return 4; }
__declspec(noinline) int __stdcall L5b(unsigned char s, int a, unsigned short from, unsigned short to) { PRE if (s == 0xFF || TEST) goto fail; return CALL; fail: return 4; }
__declspec(noinline) int __stdcall L5c(unsigned char s, int a, unsigned short from, unsigned short to) { PRE if (s == 0xFF) goto fail; if (!TEST) return CALL; fail: return 4; }
__declspec(noinline) int __stdcall L6(unsigned char s, int a, unsigned short from, unsigned short to) { PRE if (s != 0xFF) { if (!TEST) return CALL; } return 4; }
__declspec(noinline) int __stdcall L8(unsigned char s, int a, unsigned short from, unsigned short to) { PRE if (s == 0xFF) return 4; if (!TEST) return CALL; return 4; }
extern "C" __declspec(dllexport) void HarnessEntry() { g_sink = L1(1,2,3,4)+L2(1,2,3,4)+L4(1,2,3,4)+L5(1,2,3,4)+L5b(1,2,3,4)+L5c(1,2,3,4)+L6(1,2,3,4)+L8(1,2,3,4); }
