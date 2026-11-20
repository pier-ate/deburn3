// Callee stand-ins of CB3EventSummaryComponent::BuildRow (0xC4690): CHudSprite::SetPromptText (0x5AA60), the bar draw callback
// (0x48430) and Draw2DImage (0x1C1A60). Own file: hudwidget.h's CFont clashes with eatrax.h in the driver.
#include "hud/hudwidget.h"
#include "frontend/fesprite.h"
#include "common/conv.h"

static void (*volatile g_c480Clob)();
static volatile int g_c480Sink;
static volatile float g_c480SinkF;

// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d, float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_c480Sink = *(int *)font;
    g_c480Sink += *text;
    g_c480Clob();
    g_c480SinkF = *(float *)font;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_c480Sink; i++)
        g_c480Clob();
}
void DrawSplitBar(CHudSprite *spr, void *ctx) { g_c480Sink = (int)spr; }
#include "common/pin.h"
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { ASM_OPAQUE(); g_c480Sink = (int)spr; }
