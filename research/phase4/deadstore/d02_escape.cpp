// D02: dead default stores survive when the block's address escapes (callee stores the pointer)
// AND the overwriting values are loaded through a pointer (which may then read the block).
#include <float.h>
const void *volatile g_esc;
volatile int g_sink;
float g_in[8];
float *volatile g_src = g_in;
struct V3 { float x, y, z; };
struct P { V3 pos; V3 vel; int flags; float volume, pitch, range; int prio;
    P() { pos.x = pos.y = pos.z = FLT_MIN; flags = 0; vel.x = vel.y = vel.z = 0.0f;
          volume = range = pitch = -1.0f; prio = -1; } };
// reads the block, does not keep the pointer
__declspec(noinline) void UseRead(const P *p) { const int *q = (const int *)p; for (int i = 0; i < 11; i++) g_sink += q[i]; }
// reads the block and lets the pointer escape
__declspec(noinline) void UseEsc(const P *p) { g_esc = p; const int *q = (const int *)p; for (int i = 0; i < 11; i++) g_sink += q[i]; }
#define FILLG(p) p.pos.x = g_in[0]; p.pos.y = g_in[1]; p.pos.z = g_in[2]; p.vel.x = g_in[3]; p.vel.y = g_in[4]; p.vel.z = g_in[5];
#define FILLP(p, s) p.pos.x = s[0]; p.pos.y = s[1]; p.pos.z = s[2]; p.vel.x = s[3]; p.vel.y = s[4]; p.vel.z = s[5];
__declspec(noinline) void R_glob() { P p; FILLG(p) UseRead(&p); }
__declspec(noinline) void R_ptr(const float *s) { P p; FILLP(p, s) UseRead(&p); }
__declspec(noinline) void E_glob() { P p; FILLG(p) UseEsc(&p); }
__declspec(noinline) void E_ptr(const float *s) { P p; FILLP(p, s) UseEsc(&p); }
extern "C" __declspec(dllexport) void HarnessEntry() { R_glob(); R_ptr(g_src); E_glob(); E_ptr(g_src); }
