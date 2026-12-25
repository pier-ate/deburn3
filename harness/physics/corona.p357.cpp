// Stand-ins and data for 0x17E8A0 (CB3EffectsManager::Construct), batch p357_phys.
#include "physics/corona.h"
#include "render/sparks.h"
#include "render/trails.h"
#include "render/shapeparticles.h"
#include "common/conv.h"

static void (*volatile g_fp357)();
static int *volatile g_pq;
static volatile int g_p1, g_p2, g_p3;

extern int g_trailMemoryUsed;                 // 0x003F7318
extern CRandom g_trailRng;                         // 0x0045D1A0
SFxSparkDef g_fxSparkDefs[4];               // 0x003EADE8
int g_fxPoolSizes[4] = { 0x28, 0x3C, 0x28, 0x3C };   // 0x00387470 (.rdata, never written: not escaped, esc35)
int g_fxPoolStarts[4];                      // 0x00387480
char g_fxShapeParticles[0x1000];            // 0x00549FE0
extern SFxParticle g_fxListParticles[];       // 0x0045D4C0
extern int g_fxListNext;                           // 0x004A1D14
// esc567 (tools/escprune.py): &g_fxListNext no longer escaped: 0x17E8A0 102 -> 99, no MATCH lost.
// m22p: nor &g_trailMemoryUsed (its address is never taken in the image; row in config/data_noescape.csv): 0x17E8A0 8 -> 0.
void *volatile g_p357_escape[] = { &g_trailRng, g_fxSparkDefs, g_fxPoolStarts, g_fxShapeParticles, g_fxListParticles };

// 0x380D0 (cdecl, no arguments).
void AllocTrailMemory() { g_p1 = 1; g_fp357(); g_p2 = g_trailMemoryUsed; }
// 0x44BF0 CScrapeMgr::CScrapeMgr: this=EAX (leaf).
CScrapeMgr::CScrapeMgr() { free.count = 0; m_8B14 = -1; }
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
// 0x35740 CStreak::Init: this=ESI, type=EAX.
void CStreak::Init(int type)
{
    g_p1 = type;
    g_fp357();
    texture = 0;
    time = 0.0f;
}
// 0x36450 CTrail::Init: this=ESI, type=EAX.
void CTrail::Init(int type)
{
    g_p2 = type;
    g_fp357();
    def = 0;
    colour[0].x = 0.0f;
}

// ---- 0x184590 (FxHitEffects) ----
#include "game/raceobj.h"
CB3Game g_game;                            // 0x004A71A0 (input at +0x706C)
bool g_noFrontEndReturn;                              // 0x00752D33
void *g_feCurrentScreen;                               // 0x00557A70
int g_fxJoltModeA;                          // 0x004A1CB8
float g_fxJoltFadeA;                        // 0x004A1CBC
int g_fxJoltModeB;                          // 0x004A1CC0
float g_fxJoltFadeB;                        // 0x004A1CC4
float g_fxJoltScaleA = 1.0f;                // 0x003C8474
float g_fxJoltTimeA = 0.05f;                // 0x003C8478
float g_fxJoltScaleB = 1.0f;                // 0x003C847C
float g_fxJoltTimeB = 0.1f;                 // 0x003C8480
// esc567 (tools/escprune.py): &g_fxJoltFadeA and &g_fxJoltFadeB no longer escaped: 0x184590 172 -> 153 (each alone 161 / 157).
void *volatile g_p357_escape2[] = { &g_game, &g_noFrontEndReturn, &g_feCurrentScreen, &g_fxJoltModeA, &g_fxJoltModeB, &g_fxJoltScaleA, &g_fxJoltTimeA, &g_fxJoltScaleB, &g_fxJoltTimeB };
