// D09: dead store through a pointer, overwritten later in the same block. What between them keeps it?
struct H { unsigned char flags, dest, reliable; signed char type; int seq, ack; unsigned short stamp; short pad; };
struct S { int n; H h[10]; H *other; int *ip; char *cp; };
S g_s;
S *volatile g_ps = &g_s;
H *volatile g_ph = &g_s.h[3];
volatile int g_sink;
__declspec(noinline) void Use(H *h) { g_sink = h->flags + h->seq; }
// same base, other fields in between
__declspec(noinline) void K_same(H *p, int a, int b) { p->flags = 3; p->seq = a; p->ack = b; p->flags = 0; Use(p); }
// a store through an unrelated pointer of the same type in between
__declspec(noinline) void K_other(H *p, H *q, int a) { p->flags = 3; q->seq = a; p->flags = 0; Use(p); }
// a store through an int pointer in between
__declspec(noinline) void K_int(H *p, int *q, int a) { p->flags = 3; *q = a; p->flags = 0; Use(p); }
// a store through a char pointer in between
__declspec(noinline) void K_char(H *p, char *q, int a) { p->flags = 3; *q = (char)a; p->flags = 0; Use(p); }
// a load through another pointer in between (may read p->flags)
__declspec(noinline) void K_load(H *p, H *q) { p->flags = 3; p->seq = q->seq; p->flags = 0; Use(p); }
// a load through a char pointer in between
__declspec(noinline) void K_lchar(H *p, const char *q) { p->flags = 3; p->type = *q; p->flags = 0; Use(p); }
extern "C" __declspec(dllexport) void HarnessEntry(int a)
{ K_same(g_ph, a, a + 1); K_other(g_ph, g_ph + 1, a); K_int(g_ph, g_ps->ip, a); K_char(g_ph, g_ps->cp, a); K_load(g_ph, g_ph + 2); K_lchar(g_ph, g_ps->cp); }
