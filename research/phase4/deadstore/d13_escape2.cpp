// D13: escape (callee stores the block's address) x where the overwriting values are loaded from.
#include <float.h>
const void *volatile g_esc;
volatile int g_sink;
struct P { float pos[3]; int flags; float vol; int prio;
    P() { pos[2] = pos[1] = pos[0] = FLT_MIN; flags = 0; vol = -1.0f; prio = -1; } };
struct Src { float v[4]; };
Src g_srcs[4];
Src *g_ptrs[4] = { &g_srcs[0], &g_srcs[1], &g_srcs[2], &g_srcs[3] };
int g_idx;
__declspec(noinline) void UseR(const P *p) { g_sink = p->flags + (int)p->pos[0] + p->prio; }
__declspec(noinline) void UseE(const P *p) { g_esc = p; g_sink = p->flags + (int)p->pos[0] + p->prio; }
#define OVER(s) p.pos[0] = s->v[0]; p.pos[1] = s->v[1]; p.pos[2] = s->v[2]; p.vol = s->v[3];
__declspec(noinline) void RP(const Src *s) { P p; OVER(s) UseR(&p); }            // param pointer, read-only callee
__declspec(noinline) void EP(const Src *s) { P p; OVER(s) UseE(&p); }            // param pointer, escaping callee
__declspec(noinline) void RG() { P p; const Src *s = g_ptrs[g_idx]; OVER(s) UseR(&p); }   // loaded pointer, read-only
__declspec(noinline) void EG() { P p; const Src *s = g_ptrs[g_idx]; OVER(s) UseE(&p); }   // loaded pointer, escaping
__declspec(noinline) void EGL() { const Src *s = g_ptrs[g_idx]; P p; OVER(s) UseE(&p); }  // pointer loaded before the ctor
__declspec(noinline) void EGD() { P p; OVER((&g_srcs[1])) UseE(&p); }           // direct global, escaping
extern "C" __declspec(dllexport) void HarnessEntry(Src *s) { RP(s); EP(s); RG(); EG(); EGL(); EGD(); }
