// Harness driver for src/render/trails.cpp: the storage of the flying sparks. DrawLightTrails and BeginTrailParticles: trails.draw.cpp.
// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
extern const float g_k395BE0 = 128.0f;     // 0x00395BE0 (rdataconst.h)
#include <xtl.h>
#include "render/graphicsmgr.h"
#include "render/trails.h"

bool g_flagA, g_flagB;
CTrailSparkDef g_trailSparkDefs[6];         // trailstyles.cpp fills it at start-up
void *(*g_onlineAlloc)(int size, int flags);
int g_trailMemoryUsed = -1;
char g_trailMemory[0x1AC00];                // fx/effectsmanager.cpp
CTrailSparkType *g_trails;
float g_height, g_time;
CVec4 g_pos, g_vel;
int g_trailCount;
void *g_trailItems;
void ResetEffectStates();

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry()
{
    AllocTrailMemory();                 // 0x17E8AB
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
    ResetEffectStates();                // 0x17F9C9 on
}
#pragma inline_depth()
