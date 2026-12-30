// Stand-ins for src/frontend/widgets/resultheading.cpp's Prepare (own file: hud/hudwidget.h's
// CFont clashes with render/eatrax.h that widget_standins.h pulls in).
#include "frontend/raceresults.h"
#include "frontend/feicons.h"
#include "hud/hudwidget.h"
#include "hud/timerwidget.h"
#include "frontend/online/boardinput.h"
#include "common/conv.h"
#include "render/graphicsmgr.h"

static void (*volatile g_promptClob)();
static volatile int g_promptSink;
static volatile float g_promptSinkF;
CFrontEndRequest g_frontEndRequest;
float g_fe_570510; 
#include "core/vec4init.h"
extern CVec4F g_resultHeadingStartColour;
void *volatile g_prompt4B0Esc[] = { &g_frontEndShared.m_strings.m_next, &g_frontEndRequest, &g_fe_570510, &g_resultHeadingStartColour, &g_graphicsManager.m_font };

// 0x5A920: dst=EAX, src=ECX, size and lastWord on the stack, caller-pop; a leaf.
// esc282: the game's body is in widget_standins.h (FE_TITLETEXT_GAMEBODY, defined by the drv);
// WStrNCpy 0x1B2E20 comes from the matched string TU.
#include "../../../src/cg1/string/wstring.cpp"
// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
void CHudSprite::SetPromptText(CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int a, int b, int c, float height, const wchar_t *text, int d, float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_promptSink = *(int *)font;
    g_promptSink += *text;
    g_promptClob();
    g_promptSinkF = *(float *)font;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_promptSink; i++)
        g_promptClob();
}
