// Harness driver for src/frontend/widgets/C_vt_003AB488.cpp.
#include "frontend/C_vt_003AB488.h"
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

// 0xB7E60 stand-in: this=EAX, dt on the stack (ret 4); calls out and uses XMM registers.
void CFeTally::Update(float dt)
{
    CONV_STACK(dt);
    g_sk[0] = (int)this;
    g_clob();
    g_sk[1] = (int)dt;
}

// 0xB79A0 CFeTallyObj::Init: this=EAX, three stack arguments (ret 0xC); holds an 8-aligned frame.
void CFeTallyObj::Init(CFeTexDict *dict, int layerA, int layerB)
{
    CONV_STACK(dict);
    CONV_STACK(layerA);
    CONV_STACK(layerB);
    ALIGN_NEED();
    g_sk[2] = (int)this;
    g_clob();
    g_sk[3] = (int)dict + layerA + layerB;
}
// 0xB8360 / 0xB8410 (this=ECX, kept): leaves.
void CFeTallyObj::FreeSprites() { g_sk[4] += m_layerA; }
void CFeTallyObj::FreeAll() { g_sk[5] += m_layerB; }
typedef void (CFeTallyObj::*PFN_TallyFree)();
PIN_METHOD(CFeTallyObj, FreeSprites, PFN_TallyFree);
PIN_METHOD(CFeTallyObj, FreeAll, PFN_TallyFree);

// 0x2DDF0 CTexDict::Find: this=ESI, name on the stack (ret 4).
CTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_sk[6] = (int)name;
    g_clob();
    g_sk[7] = count;
    return entries[g_sk[7]].tex;
}
extern const char *g_tallyTextureNames[];
void CGt2dFrame::FreeChildren() { g_sk[4] = (int)this; g_clob(); }    // 0x1C1740: this=ECX
typedef void (CGt2dFrame::*PFN_FreeKids)();
PIN_METHOD(CGt2dFrame, FreeChildren, PFN_FreeKids);
void *volatile g_esc488[] = { &g_hudTextures, g_tallyTextureNames, &g_feFade.m_texDict.m_textureId };
static const char *const kNames[8] = { "HUD_crash_score01", "HUD_crash_score02", "HUD_crash_score03", "HUD_crash_breaker",
                                       "HUD_crash_x2", "HUD_crash_x4", "HUD_crash_skull", "HUD_crash_stealer" };
static int InitNames() { for (int i = 0; i < 8; i++) g_tallyTextureNames[i] = kNames[i]; return 0; }
static int g_initNames = InitNames();

// The 2D library's globals (address-taken: in the game they sit inside larger objects).
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
void *volatile g_feEscape[] = { &g_feFade.m_texDict.m_layers, &g_feFade.m_nextLayer, &g_feFade.m_widgets, &g_feFade.m_texDict };
// 0x1C1610 FeFreeRootSprite: node=EAX (copied to ESI), calls out.
void FeFreeRootSprite(CFeSpriteDef *node)
{
    g_sk[0] = (int)node;
    g_clob();
    g_sk[1] = node->m_28;
    g_sk[2] = node->m_28 + 1;
    for (int i = 0; i < g_sk[3]; i++) {
        g_clob();
        g_sk[4] = i;
    }
}

C_vt_003AB488 g_w488;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int arg)
{
    w->Slot0(arg);
    w->Release();
    g_w488.Open();
}
