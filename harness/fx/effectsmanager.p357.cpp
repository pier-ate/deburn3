// Stand-ins and data for 0x17E8A0 (CB3EffectsManager::Construct), batch p357_phys.
#include "fx/effectsmanager.h"
#include "render/scrapes.h"
#include "render/trails.h"
#include "render/shapeparticles.h"
#include "common/conv.h"
#include "frontend/fefade.h"

static void (*volatile g_fp357)();
static int *volatile g_pq;
static volatile int g_p1, g_p2, g_p3;

extern int g_trailMemoryUsed;                 // 0x003F7318
extern CRandom g_trailRng;                         // 0x0045D1A0
SFxSparkDef g_fxSparkDefs[4];            // q31x: render/scrapes.cpp
extern const int g_fxPoolSizes[4] = { 0x28, 0x3C, 0x28, 0x3C };   // 0x00387470 (.rdata, never written: not escaped, esc35)
extern const int g_fxPoolStarts[4] = { 0, 40, 100, 140 };         // 0x00387480
CShapeParticle g_fxShapeParticles[200];    // 0x00549FE0
#include "render/glowpool.h"
CGlowSprite g_fxListParticles[270];                // pb2: render/glowsprites.cpp
CRandom g_trailRng;                                // pb2: render/trails.cpp
int g_fxListNext;                                  // 0x004A1D14 (render/createshape.cpp)
// esc567 (tools/escprune.py): &g_fxListNext no longer escaped: 0x17E8A0 102 -> 99, no MATCH lost.
// m22p: nor &g_trailMemoryUsed (its address is never taken in the image; row in config/data_noescape.csv): 0x17E8A0 8 -> 0.
void *volatile g_p357_escape[] = { &g_trailRng, g_fxSparkDefs, (void *)g_fxPoolStarts, g_fxShapeParticles, g_fxListParticles };

// 0x380D0 (cdecl, no arguments).
void AllocTrailMemory() { g_p1 = 1; g_fp357(); g_p2 = g_trailMemoryUsed; }
// 0x44BF0 CScrapeMgr::CScrapeMgr: this=EAX (leaf).
CScrapeMgr::CScrapeMgr() { free.count = 0; m_prepareStage = -1; }
// 0x3BFB0 CShapeParticlePool::CreateShape: this=EDI, shape=EAX.
void CShapeParticlePool::CreateShape(int shape)
{
    g_p1 = shape;
    int *q = g_pq;
    g_fp357();
    q[0] = (int)this;
    q[1] = (int)this + 1;
    q[2] = (int)this + 2;
    next = q[3];
    numTriVerts = q[4];
}
// 0x35740 CParticleType::Init: this=ESI, type=EAX.
void CParticleType::Init(int type)
{
    g_p1 = type;
    g_fp357();
    texture = 0;
    time = 0.0f;
}
// 0x36450 CTrailSparkType::Init: this=ESI, type=EAX.
void CTrailSparkType::Init(int type)
{
    g_p2 = type;
    g_fp357();
    def = 0;
    colour[0].x = 0.0f;
}

// ---- 0x184590 (FxHitEffects) ----
#include "game/b3game.h"
CB3Game g_game;                            // 0x004A71A0 (input at +0x706C)
// esc567 (tools/escprune.py): &g_fxJoltFadeA and &g_fxJoltFadeB no longer escaped: 0x184590 172 -> 153 (each alone 161 / 157).
void *volatile g_p357_escape2[] = { &g_game, &g_replayPlaying, &g_frontEndShared.m_screen, &g_fxJoltModeA, &g_fxJoltModeB, &g_fxJoltScaleA, &g_fxJoltTimeA, &g_fxJoltScaleB, &g_fxJoltTimeB };
