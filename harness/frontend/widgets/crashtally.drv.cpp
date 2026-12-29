// Harness driver for src/frontend/widgets/crashtally.cpp.
#include "frontend/crashtally.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "frontend/fetally.h"
#include "cg1/fenode.h"
#include "track/texdict.h"
#include "hud/hudwidget.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_clob)();
static volatile int g_sk[8];
typedef void (CFeTallyObj::*PFN_TallyFree)();
PIN_METHOD(CFeTallyObj, FreeTexts, PFN_TallyFree);
PIN_METHOD(CFeTallyObj, FreeIcons, PFN_TallyFree);
extern const char *g_tallyTextureNames[];
void CGt2dFrame::FreeChildren() { g_sk[4] = (int)this; g_clob(); }    // 0x1C1740: this=ECX
typedef void (CGt2dFrame::*PFN_FreeKids)();
PIN_METHOD(CGt2dFrame, FreeChildren, PFN_FreeKids);
void *volatile g_esc488[] = { &g_hudTextures, g_tallyTextureNames, &g_frontEndShared.m_spritePool.m_rootNode };
static const char *const kNames[8] = { "HUD_crash_score01", "HUD_crash_score02", "HUD_crash_score03", "HUD_crash_breaker",
                                       "HUD_crash_x2", "HUD_crash_x4", "HUD_crash_skull", "HUD_crash_stealer" };
static int InitNames() { for (int i = 0; i < 8; i++) g_tallyTextureNames[i] = kNames[i]; return 0; }
static int g_initNames = InitNames();

// The 2D library's globals (address-taken: in the game they sit inside larger objects).
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
void *volatile g_feEscape[] = { &g_frontEndShared.m_spritePool.m_layers, &g_frontEndShared.m_nextLayer, &g_frontEndShared.m_widgets, &g_frontEndShared.m_spritePool };
// 0x1C1610 FeFreeRootSprite: node=EAX (copied to ESI), calls out.
void FeFreeRootSprite(CFeSpriteDef *node)
{
    g_sk[0] = (int)node;
    g_clob();
    g_sk[1] = node->drawData;
    g_sk[2] = node->drawData + 1;
    for (int i = 0; i < g_sk[3]; i++) {
        g_clob();
        g_sk[4] = i;
    }
}

CB3AftermathComponent g_w488;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int arg)
{
    w->UpdateFrame(arg);
    w->Release();
    g_w488.Open();
}
