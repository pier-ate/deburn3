// esc46_sib: 0x119C00's loop `[i + this->ps + 0x4B2]` (ps reloaded each pass, i=ECX, ps=EDX).
// The SIB order is set by the branch that encloses the loop, not by the loop:
//   game [ecx+edx] (i base): no enclosing if (N0), if on a direct field of v (Fc, Fi), if on ps[0] (Ps0)
//   ours [edx+ecx] (ps base): if on a global (Gc, any type, also early return), on v->x->flag (Xf, the real 0x119C00
//                              condition), on another loaded pointer (Vp)
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc46_sib/branchctx.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump "@@YAXPAUV@@@Z"
struct T { char pad[0xC]; signed char n; };
struct U { char pad[0x40]; T *t; };
struct X { char pad[0x19BE]; char flag; };
volatile int g_id;
void (*volatile g_call)(void *, void *);
volatile char g_c;

struct V {
    char pad[0xCC0];
    U *u;        // +0xCC0
    char *ps;    // +0xCC4
    char pad2[0x1580 - 0xCC8];
    X *x1580;
    int i1584;
    char c1588;
    V *v1590;
};

#define LOOP(ID) g_call(v, v->ps); int i = 0; \
    if (v->u->t->n > 0) { do { char *s = &v->ps[i + 0x4B2]; if (*s == 3) *s = 4; i++; } while (i < v->u->t->n); } \
    g_id = ID;
#define P(name) __declspec(noinline) void name(V *v)
P(N0)  { LOOP(1) }
P(Fc)  { if (v->c1588) { LOOP(2) } }
P(Fi)  { if (v->i1584) { LOOP(3) } }
P(Ps0) { if (v->ps[0]) { LOOP(4) } }
P(Gc)  { if (g_c) { LOOP(5) } }
P(Gr)  { if (g_c == 0) return; LOOP(6) }
P(Xf)  { if (v->x1580->flag) { LOOP(7) } }
P(Vp)  { if (v->v1590->c1588) { LOOP(8) } }

V *volatile g_v;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    N0(g_v); Fc(g_v); Fi(g_v); Ps0(g_v); Gc(g_v); Gr(g_v); Xf(g_v); Vp(g_v);
}
