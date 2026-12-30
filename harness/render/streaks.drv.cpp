// Harness driver for src/render/streaks.cpp (run with rw.standins.cpp).
// Real d3d8ltcg.lib: D3DDevice_SetVertexShaderConstant1 (0x34F840), called by CParticleType::DrawList.
// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
extern const float g_k395BE0 = 128.0f;      // 0x00395BE0 (rdataconst.h)
#include <xtl.h>
#include "render/graphicsmgr.h"
#include "render/trails.h"
#include "race/playerflow.h"

CGraphicsManager g_graphicsManager;
CParticleType *g_style;
bool g_flagA, g_flagB;
void (*g_hook)();

CTrailSparkDef g_trailSparkDefs[6];           // (q25x) defined in src/render/trailstyles.cpp and filled at start-up
CParticleDef g_particleDefs[24];
char *g_streakObjs;
extern void *g_trailBuffer;
void *(*g_onlineAlloc)(int size, int flags);
extern char g_trailMemory[];
int g_trailMemoryUsed = -1;
CTrailSparkType *g_trails;
float g_height, g_time;
CVec4 g_pos, g_vel;
int g_trailCount;
void *g_trailItems;

CB3PlayerCameraManager *g_flows;
CParticleType *g_streak;
CVec4 g_sp, g_sc;
float g_sf[6];
int g_sOut;
int g_flowOut;

// 0x34130 DrawList reads the current view camera (0x4D6520) and the graphics manager (defined above).
class CViewCamera;
// esc312: re-escaped g_graphicsManager.m_currentView (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_view[] = { &g_graphicsManager, g_graphicsManager.m_viewport, &g_graphicsManager.m_currentView };
extern "C" void VctorPin007();          // streaks.vctor.nogl.cpp (keeps ??_H stdcall; esc470)
void *volatile harness_escape_vctor[] = { (void *)&VctorPin007 };

CVec4 g_la, g_lb, g_lr;
float g_lt;

#pragma inline_depth(0)
static void CallLerp() { g_lr = LerpCall(g_la, g_lb, g_lt); }
#pragma inline_depth()

// The aligned local (a CVec4 copy of the direction) lives in its own helper so HarnessEntry stays unaligned.
static __declspec(noinline) void CallUpdate()
{
    CVec4 dir = g_vel;
    g_streak->Update(g_pos, dir);
}

// 0x182072 / 0x18249B / 0x182909: the three game callers build pos in an aligned CVec4 local
// (`addps; movaps [esp+..]`), which limits AddParticle to two register params (R11): this=EAX, pos=EDX,
// colour on the stack (esc532).
static __declspec(noinline) void CallAddSegment()
{
    CVec4 p;
    p.v = _mm_add_ps(g_sp.v, g_sc.v);
    if (g_streak->AddParticle(p, g_sc, g_sf[0], g_sf[1], g_sf[2], g_sf[3], g_sf[4], g_sf[5], g_flagA, g_flagB))
        g_sOut++;
}

// 0x17F949 / 0x17F972: this in EDI, the ring pushed. In its own helper, without the aligned locals of
// HarnessEntry (an aligned caller re-homes the register `this`).
static __declspec(noinline) void CallDrawList()
{
    g_style->DrawList(&g_style->lists[0]);
    g_style->DrawList(&g_style->lists[1]);
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CallLerp();
    AllocTrailMemory();                 // 0x17E8AB
    // 0x17F90F: this pushed, colour=ECX (an owner field), dir=EDX (a local copy).
    CallUpdate();
    // 0x182040: this in EAX, pos in EDX, nine pushes, result tested in AL.
    CallAddSegment();
    // 0x45E60: `mov esi, flow; mov ecx, 2; call; test al,al`
    if (!g_flows[0].TestFlag(2) && g_flows[0].TestFlag(5))
        g_flowOut = 1;
    // 0x17E9B2: Init on each streak (this in ESI, type in EAX, stride 0x100).
    for (int i = 0; i < g_trailCount; i++)
        ((CParticleType *)(g_streakObjs + i * 0x100))->Init(i);
    // 0x17ED2B: Init on each trail (this in ESI, type in EAX).
    CTrailSparkType *t = g_trails;
    for (int i = 0; i < g_trailCount; i++, t++)
        t->Init(i);
    // 0x180384: big=false, height in XMM5, this/pos/vel/time pushed.
    g_trails[0].AddSpark(g_pos, g_vel, g_height, g_time, g_flagA);
    // The game has three callers (SpawnWreckedSparkTrail+0x394, FxSpawnImpact+0x340, SpawnSparkBurst+0x37A): with one call
    // site LTCG specialises AddSpark (pos/vel in registers), so give it the other two.
    g_trails[1].AddSpark(g_vel, g_pos, g_time, g_height, false);
    g_trails[2].AddSpark(g_pos, g_pos, g_height, g_time, g_flagB);
    // 0x17F224: Clear on both pools of an item.
    char *item = (char *)g_trailItems;
    ((CTrailSparkPool *)(item + 0x40))->Clear();
    ((CTrailSparkPool *)(item + 0x94))->Clear();

    BeginTrails(g_flagB, g_flagA);
    CallDrawList();
    CParticleType *s = g_style;
    SetTrailBlend(s);
    g_hook();
    ResetTrailBlend(s);
    EndTrails();
}

// Inlining budget (esc9, ltcg-matching.md "Inlining budget"): the game calls Normalise 0x11640 out of line in CParticleType::Update 0x35A80;
// the full program exhausts the LTCG inliner budget, this small harness does not.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
