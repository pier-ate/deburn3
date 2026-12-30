// Stand-in callees for src/hud/crashcombo.cpp.
#include "hud/crashcombo.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "score/crashmessage.h"
#include "core/conv.h"
#define HUD_REAL_WIDGET_BASE
#define HUD_REAL_RENDER2D006            // Draw2DTexturedStrip, Set2DMode, Flush2D, Alloc: crashcombo.r2d6.cpp
#include "hud_standins.h"
#include "frontend/barsprites.h"

static void (*volatile g_clobber)();
static volatile int g_sink;

// esc453's Set2DMode (mode live across an opaque call) / Flush2D (calls out) are the shared ones in hud_standins.h
// since esc455.

// 0x17A720: msg=ESI, dst on the stack, caller-pop.
void GetScoreMessageText(const CCrashMessage *msg, UTF16 *dst)
{
    CONV_STACK(dst);
    g_sink = msg->type;
    g_clobber();
    g_sink = msg->count;
    *dst = (UTF16)msg->type;
}

// 0x4E450 HudDrawCrashComboLine is real source now (p555).

void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b) { g_sink = (int)t; }

// 0x4E300 CB3HUDComponent::SetVisible (this=EDI, show on the stack, ret 4): the body of hudcomponent.cpp.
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
void CB3HUDComponent::StartTransition(bool on, int state, int prevState) {}

static CVec2 *volatile g_aligned;
#define ALIGNED_FRAME() CVec2 al_v(1.0f, 2.0f); g_aligned = &al_v
static volatile float g_initF;
static volatile int g_initI;

// 0x4E100 CB3HUDComponent::Init: this on the stack, player=EAX, nPools=ECX, 4 ints on the stack (ret 0x14).
bool CB3HUDComponent::Init(int nPools, int player, int nSprites, int nNodes, int anchor, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(nSprites);
    CONV_STACK(nNodes);
    CONV_STACK(anchor);
    CONV_STACK(flags);
    g_initI <<= nPools;
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    Register(player, m_owner, nPools, nSprites, nNodes + 1);
    g_initF = 1.0f;
    ALIGNED_FRAME();
    return true;
}

// 0xFA780 SetupPanel (real body; matched in render/panelsprite).
void DrawFePanel(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr + (int)ctx; }
void CFeSpriteSetup::SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_frontEndShared.m_white;
    draw = DrawFePanel;
}
