// D04: block boundaries from inlined helpers: which forms keep the constructor's overwritten stores?
#include <float.h>
volatile int g_sink;
float g_in[8];
float *volatile g_src = g_in;
struct V3 { float x, y, z; };
struct P { V3 pos; V3 vel; int flags; float volume, pitch, range; int prio;
    P() { pos.x = pos.y = pos.z = FLT_MIN; flags = 0; vel.x = vel.y = vel.z = 0.0f;
          volume = range = pitch = -1.0f; prio = -1; }
    void SetPos(const float *s) { pos.x = s[0]; pos.y = s[1]; pos.z = s[2]; } };
__declspec(noinline) void Use(const void *p) { const int *q = (const int *)p; for (int i = 0; i < 11; i++) g_sink += q[i]; }
inline void Fill(P *p, const float *s) { p->pos.x = s[0]; p->pos.y = s[1]; p->pos.z = s[2]; }
inline P Make(const float *s) { P p; p.pos.x = s[0]; p.pos.y = s[1]; p.pos.z = s[2]; return p; }
inline P Make2() { return P(); }
inline V3 Get(const float *s) { V3 v; v.x = s[0]; v.y = s[1]; v.z = s[2]; return v; }
__declspec(noinline) void A_plain(const float *s) { P p; p.pos.x = s[0]; p.pos.y = s[1]; p.pos.z = s[2]; Use(&p); }
__declspec(noinline) void B_fill(const float *s) { P p; Fill(&p, s); Use(&p); }
__declspec(noinline) void C_member(const float *s) { P p; p.SetPos(s); Use(&p); }
__declspec(noinline) void D_make(const float *s) { P p = Make(s); Use(&p); }
__declspec(noinline) void E_make2(const float *s) { P p = Make2(); p.pos.x = s[0]; p.pos.y = s[1]; p.pos.z = s[2]; Use(&p); }
__declspec(noinline) void F_get(const float *s) { P p; p.pos = Get(s); Use(&p); }
__declspec(noinline) void G_assign(const float *s) { P p; p = P(); p.pos.x = s[0]; p.pos.y = s[1]; p.pos.z = s[2]; Use(&p); }
extern "C" __declspec(dllexport) void HarnessEntry() { A_plain(g_src); B_fill(g_src); C_member(g_src); D_make(g_src); E_make2(g_src); F_get(g_src); G_assign(g_src); }
