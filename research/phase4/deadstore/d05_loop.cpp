// D05: constructor with constant-trip loops (fully unrolled): do the unrolled stores survive?
#include <float.h>
volatile int g_sink;
float g_in[8];
float *volatile g_src = g_in;
struct P { float pos[3]; float vel[3]; int flags; float volume, pitch, range; int prio;
    P() { for (int i = 0; i < 3; i++) pos[i] = FLT_MIN; flags = 0; for (int j = 0; j < 3; j++) vel[j] = 0.0f;
          volume = range = pitch = -1.0f; prio = -1; } };
struct Q { float pos[3]; float vel[3]; int flags; float volume, pitch, range; int prio;
    Q() { flags = 0; volume = range = pitch = -1.0f; prio = -1; for (int i = 0; i < 3; i++) { pos[i] = FLT_MIN; vel[i] = 0.0f; } } };
__declspec(noinline) void Use(const void *p) { const int *q = (const int *)p; for (int i = 0; i < 11; i++) g_sink += q[i]; }
__declspec(noinline) void LP(const float *s) { P p; p.pos[0] = s[0]; p.pos[1] = s[1]; p.pos[2] = s[2]; p.vel[0] = s[3]; p.volume = s[4]; Use(&p); }
__declspec(noinline) void LQ(const float *s) { Q p; p.pos[0] = s[0]; p.pos[1] = s[1]; p.pos[2] = s[2]; p.vel[0] = s[3]; p.volume = s[4]; Use(&p); }
extern "C" __declspec(dllexport) void HarnessEntry() { LP(g_src); LQ(g_src); }
