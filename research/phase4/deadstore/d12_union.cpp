// D12: does a union member in the parameter block keep the ctor's dead default stores?
#include <float.h>
volatile int g_sink;
struct R { int pad[0x44]; int m110; void *snd; };
R g_r[2];
R *volatile g_pr = g_r;
struct V3 { float x, y, z; };
#define CTOR(T) T() { z = y = x = FLT_MIN; snd = 0; maxd = 50.0f; voice = -1; prio = 0; }
struct PN { float x, y, z; void *snd; float maxd; unsigned voice; unsigned char prio; CTOR(PN) };
struct PU { union { struct { float x, y, z; }; V3 pos; }; void *snd; float maxd; unsigned voice; unsigned char prio; CTOR(PU) };
__declspec(noinline) void Use(const void *p) { const int *q = (const int *)p; for (int i = 0; i < 7; i++) g_sink += q[i]; }
__declspec(noinline) void U_none(R *r) { PN p; p.snd = r->snd; p.voice = r->m110; Use(&p); }
__declspec(noinline) void U_union(R *r) { PU p; p.snd = r->snd; p.voice = r->m110; Use(&p); }
__declspec(noinline) void U_union_pos(R *r) { PU p; p.snd = r->snd; p.voice = r->m110; p.x = 1.0f; Use(&p); }
extern "C" __declspec(dllexport) void HarnessEntry() { U_none(g_pr); U_union(g_pr); U_union_pos(g_pr); }
