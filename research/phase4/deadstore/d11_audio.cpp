// D11: the audio_014 AmbientSlotStart shape: ctor default m_voice = -1, then m_voice = r->m_110 * 100 % K.
#include <float.h>
#include "core/conv.h"
volatile int g_sink;
bool g_flag;
struct R { int pad[0x44]; int m110; void *snd; };
R g_r[2];
R *volatile g_pr = g_r;
struct P { float pos[3]; void *snd; float maxd; unsigned voice; unsigned char prio; bool looped;
    P() { pos[0] = pos[1] = pos[2] = FLT_MIN; snd = 0; maxd = 50.0f; voice = -1; prio = 0; looped = false; } };
__declspec(noinline) void Use(const void *p) { const int *q = (const int *)p; for (int i = 0; i < 7; i++) g_sink += q[i]; }
__declspec(noinline) void __stdcall S_after(R *r) { P p; p.snd = r->snd; p.prio = 8; if (g_flag) p.maxd = 500.0f; p.voice = r->m110 * 100 % 0xFD2; Use(&p); }
__declspec(noinline) void __stdcall S_before(R *r) { P p; p.snd = r->snd; p.prio = 8; p.voice = r->m110 * 100 % 0xFD2; if (g_flag) p.maxd = 500.0f; Use(&p); }
__declspec(noinline) void __stdcall S_after_cs(R *r) { CONV_STACK(r); P p; p.snd = r->snd; p.prio = 8; if (g_flag) p.maxd = 500.0f; p.voice = r->m110 * 100 % 0xFD2; Use(&p); }
__declspec(noinline) void __stdcall S_before_cs(R *r) { CONV_STACK(r); P p; p.snd = r->snd; p.prio = 8; p.voice = r->m110 * 100 % 0xFD2; if (g_flag) p.maxd = 500.0f; Use(&p); }
__declspec(noinline) void __stdcall S_simple(R *r) { P p; p.voice = r->m110; Use(&p); }
__declspec(noinline) void __stdcall S_simple_cs(R *r) { CONV_STACK(r); P p; p.voice = r->m110; Use(&p); }
extern "C" __declspec(dllexport) void HarnessEntry() { S_after(g_pr); S_before(g_pr); S_after_cs(g_pr); S_before_cs(g_pr); S_simple(g_pr); S_simple_cs(g_pr); }
