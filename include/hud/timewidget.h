// A HUD widget that shows a race time as text (vtable 0x3AB398, src/hud/hud_008.cpp). Placeholder names.
#ifndef HUD_TIMEWIDGET_H
#define HUD_TIMEWIDGET_H

#include "hud/hudwidget.h"
#include "cg1/unicode.h"

// A racer record seen through the two fields the time widget reads.
struct CTimeRacer
{
    char  pad000[0x7C];
    int   m_7c;                         // +0x7C
    char  pad080[0x2C8 - 0x80];
    float time;                         // +0x2C8 (FLT_MAX = none)
};

class CTimeWidget : public CHudWidget
{
public:
    virtual void Update(float dt);                  // 0x00051FE0 (ret 4, dt unused)
    // 0x00051C70 (this=ESI, regs EAX/ECX/EDX, two stack args, ret 8; not decompiled): called from CHud::PrepareNormalComponents
    bool Init(int player, int anchor, bool a, int flags, bool b);

    char         m_pad20[0x34 - 0x20];
    CTimeRacer  *m_racer;               // +0x34
    float        m_shown;               // +0x38 the time currently shown
    char         m_pad3c[0xCC - 0x3C];
    bool         m_cc;                  // +0xCC
    char         m_padcd[0xD4 - 0xCD];
    int          m_d4;                  // +0xD4
};

// 0x00052620: format a time in seconds as "MM:SS:CC" (time in XMM0, dst on the stack, ret 4).
void __stdcall FormatRaceTime(float time, UTF16 *dst);

#endif
