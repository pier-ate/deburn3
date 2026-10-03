// HUD TU 106 (config/tu_split.csv, 0x57040-0x58AD0). Only small pieces are decompiled so far.
#include <stdio.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "hud/barwidget.h"

// A short string buffer: the inline text and an optional heap pointer that replaces it.
struct SShortText
{
    UTF16  text[30];
    UTF16 *heap;
};

// FUNCTION: 0x000589e0 ?FormatInt@@YAXPBHPAGPBG@Z (NONMATCHING: only the order of the two lea arguments of the Utf8ToUnicode call differs (the game sets EAX first); stand-in order, tried several Utf8ToUnicode stand-in shapes)
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    SShortText arg;
    char       num[32];
    arg.heap = 0;
    sprintf(num, "%d", *value);
    Utf8ToUnicode(arg.text, num, 30);
    WStrFormat(dst, fmt, arg.heap ? arg.heap : arg.text, 0, 0, 0);
}

// FUNCTION: 0x00058a40 ?FormatIntUnit@@YAXPBHPAGPBGPAPBG@Z (NONMATCHING: only the order of the two lea arguments of the Utf8ToUnicode call differs, as in FormatInt)
void FormatIntUnit(const int *value, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit)
{
    SShortText t[2];                    // the number, then the unit
    char       num[32];
    t[0].heap = 0;
    sprintf(num, "%d", *value);
    Utf8ToUnicode(t[0].text, num, 30);
    t[1].text[0] = 0;
    t[1].heap = (UTF16 *)*unit;
    WStrFormat(dst, fmt, t[0].heap ? t[0].heap : t[0].text, t[1].heap ? t[1].heap : t[1].text, 0, 0);
}

// FUNCTION: 0x00058380 ?Update@CBarWidget@@UAEXM@Z (NONMATCHING: the game builds an ebp frame with `and esp,-8` (an alignment mode inherited from its callees) and pushes edi then esi; ours has no frame; tried aligned CVec2/CVec4 locals in the 0x57040 and 0x585B0 stand-ins and in the driver entry)
void CBarWidget::Update(float dt)
{
    StepBarWidget(this, dt);
    Refresh(dt);
}
