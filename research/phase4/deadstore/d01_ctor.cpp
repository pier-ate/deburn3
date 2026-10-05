// D01: which constructor forms keep dead default stores that the body overwrites before the call?
// Every Fx builds a parameter block, overwrites pos/vel/volume, passes &p to an opaque callee.
#include <float.h>
const void *volatile g_esc;
float g_in[8];
struct V3 { float x, y, z; };
#define FIELDS V3 pos; V3 vel; int flags; float volume, pitch, range; int prio;
#define BODY pos.x = pos.y = pos.z = FLT_MIN; flags = 0; vel.x = vel.y = vel.z = 0.0f; \
             volume = range = pitch = -1.0f; prio = -1;
struct PA { FIELDS PA() { BODY } };                       // in-class inline ctor (control)
struct PB { FIELDS PB(); };  inline PB::PB() { BODY }     // out-of-class inline
struct PC { FIELDS PC(); };  PC::PC() { BODY }            // plain, same file
struct PD { FIELDS PD(); };                               // plain, defined in d01_other.cpp
struct PE { FIELDS __forceinline PE() { BODY } };         // forceinline
struct PG { FIELDS void Reset() { BODY } PG() { Reset(); } };   // ctor calls an inline Reset
struct PH0 { FIELDS PH0() { BODY } }; struct PH : PH0 { int extra; PH() { extra = 0; } };  // base ctor
volatile int g_sink;
__declspec(noinline) void Use(const void *p) { g_esc = p; const int *q = (const int *)p; for (int i = 0; i < 11; i++) g_sink += q[i]; }
#define FILL(P) P p; p.pos.x = g_in[0]; p.pos.y = g_in[1]; p.pos.z = g_in[2]; \
    p.vel.x = g_in[3]; p.vel.y = g_in[4]; p.vel.z = g_in[5]; p.volume = g_in[6]; p.range = g_in[7]; Use(&p);
__declspec(noinline) void FA() { FILL(PA) }
__declspec(noinline) void FB() { FILL(PB) }
__declspec(noinline) void FC() { FILL(PC) }
__declspec(noinline) void FD() { FILL(PD) }
__declspec(noinline) void FE() { FILL(PE) }
__declspec(noinline) void FG() { FILL(PG) }
__declspec(noinline) void FH() { FILL(PH) }
extern "C" __declspec(dllexport) void HarnessEntry() { FA(); FB(); FC(); FD(); FE(); FG(); FH(); }
