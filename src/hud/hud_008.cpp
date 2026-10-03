// HUD TU 98+ (config/tu_split.csv, 0x51c70-0x52ab0): the race-time widget. Only the small pieces are decompiled so far.
#include <stdio.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "cg1/unicode.h"
#include "hud/timewidget.h"

#define NO_TIME 3.40282347e+38f

// 0x520D0: show a time (the widget on the stack, the time in XMM0; not decompiled).
void __stdcall ShowRaceTime(CTimeWidget *w, float time);

// FUNCTION: 0x00052620 ?FormatRaceTime@@YGXMPAG@Z (NONMATCHING the game converts t/60 to int twice (mins in ESI, no CSE; constant 1/60 held in a register) and we fold it to one; if/else zero branch matches; tried: nested casts, secs-first, temps, inline helper with out pointers, separate float temps)
void __stdcall FormatRaceTime(float time, UTF16 *dst)
{
    char buf[32];
    int  mins, secs, cs;
    if (time == NO_TIME) {
        mins = 0;
        secs = 0;
        cs = 0;
    } else {
        mins = (int)(time * (1.0f / 60.0f));
        float rest = time - (float)(int)(time * (1.0f / 60.0f)) * 60.0f;
        secs = (int)rest;
        cs = (int)((rest - (float)secs) * 100.0f) % 100;
    }
    _snprintf(buf, 31, "%02d:%02d:%02d", mins, secs, cs);
    Utf8ToUnicode(buf, dst, 32);
}

// FUNCTION: 0x00051fe0 ?Update@CTimeWidget@@UAEXM@Z (NONMATCHING same un-CSE'd t/60 conversion as 0x52620 (game recomputes it; constants held in XMM3/XMM4); field layout and tail jmp match; tried: the 0x52620 variants only)
void CTimeWidget::Update(float dt)
{
    CTimeRacer *r = m_racer;
    float t = r->time;
    if (t != NO_TIME && t != 0.0f) {
        int   mins = (int)(t * (1.0f / 60.0f));
        float rest = t - (float)mins * 60.0f;
        int   secs = (int)rest;
        int   cs = (int)((rest - (float)secs) * 100.0f) % 100;
        t = (float)cs * 0.01f + ((float)((int)(t * (1.0f / 60.0f))) * 60.0f + (float)secs);
    }
    if (t < 5.0f && m_shown > t)
        t = m_shown;
    if (m_shown != t || (m_cc && m_d4 != r->m_7c))
        ShowRaceTime(this, t);
}
