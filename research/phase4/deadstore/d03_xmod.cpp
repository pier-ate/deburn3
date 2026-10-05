// D03: constructor body defined `inline` in ANOTHER .cpp (d03_other.cpp), inlined across modules by LTCG.
#include <float.h>
const void *volatile g_esc;
volatile int g_sink;
float g_in[8];
float *volatile g_src = g_in;
struct V3 { float x, y, z; };
struct P { V3 pos; V3 vel; int flags; float volume, pitch, range; int prio; P(); };
struct Q { V3 pos; V3 vel; int flags; float volume, pitch, range; int prio; Q(); };
__declspec(noinline) void Use(const void *p) { const int *q = (const int *)p; for (int i = 0; i < 11; i++) g_sink += q[i]; }
#define FILLP(p, s) p.pos.x = s[0]; p.pos.y = s[1]; p.pos.z = s[2]; p.vel.x = s[3]; p.vel.y = s[4]; p.vel.z = s[5];
__declspec(noinline) void X_ptr(const float *s) { P p; FILLP(p, s) Use(&p); }
__declspec(noinline) void X_glob() { P p; FILLP(p, g_in) Use(&p); }
__declspec(noinline) void Y_ptr(const float *s) { Q p; FILLP(p, s) Use(&p); }
extern "C" __declspec(dllexport) void HarnessEntry() { X_ptr(g_src); X_glob(); Y_ptr(g_src); }
