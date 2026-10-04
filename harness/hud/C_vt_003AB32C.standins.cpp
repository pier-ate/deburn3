// Stand-in callees for src/hud/C_vt_003AB32C.cpp.
#include "hud/hud3ab32cwidget.h"
#include "score/scoremessage.h"
#include "core/conv.h"

static void (*volatile g_clobber)();
static volatile int g_sink;

// 0x17A720: msg=ESI, dst on the stack, caller-pop.
void GetScoreMessageText(const CScoreMessage *msg, UTF16 *dst)
{
    CONV_STACK(dst);
    g_sink = msg->type;
    g_clobber();
    g_sink = msg->count;
    *dst = (UTF16)msg->type;
}

// 0x4E450 draw callback (address only).
void HudDrawPopupBar(CHudSprite *spr, void *ctx)
{
    g_sink = (int)spr + (int)ctx;
}


void CHudWidget::SetFade(float t, bool fadeIn, int a, int b) { g_sink = (int)t; }

// 0x4E300 CHudWidget::SetVisible (this=EDI, show on the stack, ret 4): the body of hudsigns.cpp.
void CHudWidget::SetVisible(bool show)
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
void CHudWidget::Slot2(bool on, int state, int prevState) {}
