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
void CHudWidget::Slot2(bool on, int state, int prevState) {}
