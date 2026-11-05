// Stand-in callees for src/hud/C_vt_003AB32C.cpp.
#include "hud/hud3ab32cwidget.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "score/scoremessage.h"
#include "core/conv.h"
#define HUD_REAL_WIDGET_BASE
#define HUD_STANDINS_OWN_SET2DMODE
#include "hud_standins.h"
#include "net/fesprites.h"

static void (*volatile g_clobber)();
static volatile int g_sink;

// esc453 (as hud_003, esc451): 0x1C82E0 Set2DMode with mode live across an opaque call, and 0x1C69C0 Flush2D
// calling out (the shared leaf kept HudDrawPopupBar's Set2DTexture pointer in EAX across it; the game: ESI).
static volatile int g_modeSink;
void Set2DMode(int mode)
{
    g_modeSink = mode;
    g_clobber();
    g_modeSink += mode;
}
void Flush2D()
{
    g_clobber();
    g_2dBatchCount = 0;
}

// 0x17A720: msg=ESI, dst on the stack, caller-pop.
void GetScoreMessageText(const CScoreMessage *msg, UTF16 *dst)
{
    CONV_STACK(dst);
    g_sink = msg->type;
    g_clobber();
    g_sink = msg->count;
    *dst = (UTF16)msg->type;
}

// 0x4E450 HudDrawPopupBar is real source now (p555).
// esc100: 0x1C7710 Draw2DTexturedStrip in the game's order (was unresolved under /FORCE): corners stored
// first = EAX, colour pinned to ECX by a shift count, origin/count/uvs on the stack.
#include "cg1/twod.h"
int g_stripColourShift;
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count,
                         const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    g_sink = (int)corners;
    g_stripColourShift <<= (int)colour;
    g_clobber();
    g_sink = (int)origin + count + (int)uvs;
}


void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b) { g_sink = (int)t; }

// 0x4E300 CB3HUDComponent::SetVisible (this=EDI, show on the stack, ret 4): the body of hudsigns.cpp.
void CB3HUDComponent::SetVisible(bool show)
{
    CHudView *view = &m_owner->players[m_player].view;
    {
        int i = m_poolId;
        if (i < m_nPools + m_poolId) {
            do {
                unsigned int f = (view->pools[i]).flags;
                if (show) {
                    view->pools[i].flags = f = (f & ~1);
                } else {
                    view->pools[i].flags = f = (1 | f);
                }
                ++i;
            } while (i < m_poolId + m_nPools);
        }
    }
}
void CB3HUDComponent::Slot2(bool on, int state, int prevState) {}

static CVec2 *volatile g_aligned;
#define ALIGNED_FRAME() CVec2 al_v(1.0f, 2.0f); g_aligned = &al_v
static volatile float g_initF;
static volatile int g_initI;
CVec4 g_feWhite;

// 0x4E100 CB3HUDComponent::Init: this on the stack, player=EAX, nPools=ECX, 4 ints on the stack (ret 0x14).
bool CB3HUDComponent::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(nSprites);
    CONV_STACK(nTexts);
    CONV_STACK(anchor);
    CONV_STACK(flags);
    g_initI <<= nPools;
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    Register(player, m_owner, nPools, nSprites, nTexts + 1);
    g_initF = 1.0f;
    ALIGNED_FRAME();
    return true;
}

// 0xFA780 SetupPanel (real body; matched in net_002).
void DrawFePanel(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr + (int)ctx; }
void CFeSpriteSetup::SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feWhite;
    draw = DrawFePanel;
}
