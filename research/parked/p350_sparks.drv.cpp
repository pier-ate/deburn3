// Harness driver for src/render/sparks.cpp (run with sparks.rw.cpp and sparks.texdict.cpp).
// Call sites: 0x17E8F0 constructor (EAX = effects+0x5B9B0), 0x17F256 Init (EDX), 0x17F347 Update
// (EBX), 0x17F7CC Render (EBX), 0x1855FF/0x1861E7/0x1869C8 CScrapeEmitter::AddPoint (emitter in
// EDI, mgr in EDX, four pushes).
#include <new>
#include "render/sparks.h"
#include "cg1/twod.h"
#include "common/conv.h"
#include "common/pin.h"

float g_frameTime;
float g_worldTime;
void *volatile g_pinClock[] = { &g_frameTime, &g_worldTime };
extern CTexDict *g_hudTextures;
CTexDict **volatile g_pinHudTextures = &g_hudTextures;
CRandom *volatile g_pinScrapeRandom = &g_scrapeRandom;     // CRandom::Float (0x48760) takes it by address

static void (*volatile g_fp)();
int g_sparkSink[8];

// 0x3B6B0 (skids): sets RW/D3D state through calls; clobbers the scratch registers.
void BeginSkids() { g_fp(); g_sparkSink[0]++; }

// 0x453F0 (DrawScrapes) is the real function now (src/render/sparks.cpp): the draw call, the vertex buffer and
// the bound-texture global it uses.
struct SScrapeVertex { float x, y, z; unsigned int colour; float u, v; };
SScrapeVertex g_scrapeVerts[64];
C2DTexture *g_2dBoundTexture;
void *volatile g_scrapeEsc[] = { g_scrapeVerts, &g_2dBoundTexture };
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_sparkSink[1] = mode + b + a + size;
    g_fp();
}
PIN_FUNC(RwXbDrawWithState);
struct CEffectsStub
{
    char       pad[0x5B9B0];
    CScrapeMgr scrapes;
};
CEffectsStub *g_fx;
void *g_fxMem;
CScrapeEmitter *g_emitter;
CVec4 *g_pos, *g_normal;

extern "C" __declspec(dllexport) int HarnessEntry(int which)
{
    CEffectsStub *fx = g_fx;
    switch (which) {
    case 0:
        new (&((CEffectsStub *)g_fxMem)->scrapes) CScrapeMgr;
        g_fp();
        break;
    case 1:
        g_sparkSink[3] = fx->scrapes.Init();
        g_fp();
        break;
    case 2:
        fx->scrapes.Update();
        g_fp();
        break;
    case 3:
        fx->scrapes.Render();
        break;
    default:
        g_emitter->AddPoint(&fx->scrapes, *g_pos, *g_normal, 0, NULL);
        break;
    }
    return 0;
}
