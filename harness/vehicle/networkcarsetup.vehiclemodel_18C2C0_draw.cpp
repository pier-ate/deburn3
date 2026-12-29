// Stand-ins for 0x18DE00's callees and globals (p179_veh).
#include "common/align.h"
#include "core/conv.h"
#include "fx/effectsmanager.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"
#include "core/matrix.h"

struct SModelDrawState { char pad00[0x18]; bool m_blur; };
extern char g_modelDrawState[];  // 0x004D6C90
#define g_modelBlurState IN_OBJECT(g_modelDrawState, 0, SModelDrawState *)  // 0x004D6C90
CB3EffectsManager g_effectsManager;                             // 0x005A9A00
CGraphicsManager g_graphicsManager;         // 0x004D6170
void *volatile harness_escapeDraw[] = { &g_modelBlurState, &g_effectsManager, &g_graphicsManager, &g_graphicsManager.m_currentView };

static void (*volatile g_fpDraw)();
static volatile int g_sDraw;
static void *volatile g_pDraw;

// 0x303D0: lod=EAX, three stack args, ret 0xC, aligned frame.
void __stdcall DrawModelAtLod(SModelDrawState *state, struct SCarDefinition *placement, struct SCarDamage *block, int lod)
{
    ALIGN_NEED();
    g_sDraw = lod;
    g_fpDraw();
    CONV_STACK(state); CONV_STACK(placement); CONV_STACK(block);
    g_pDraw = state; g_pDraw = placement; g_pDraw = block;
}

// 0x17F730: this=EAX, car on the stack, ret 4.
void CB3EffectsManager::UpdateRaceCarEffects(CRacer *car)
{
    g_sDraw = (int)this;
    g_fpDraw();
    CONV_STACK(car);
    g_pDraw = car;
}
