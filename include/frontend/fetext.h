// Front-end number/time/distance text formatting (src/frontend/flow/flow_001.cpp, 0x63F50-0x6422B)
// and the per-frame string pool at 0x557A78. Names are placeholders.
// MERGE ITEMS: g_minusSign is also declared (as wchar_t) in hud/hudwidget.h; g_textBank is
// hudwidget.h's g_textDB.
#ifndef FRONTEND_FETEXT_H
#define FRONTEND_FETEXT_H

#include "cg1/wstring.h"
#include "frontend/fecommon.h"          // g_textBank

extern int   g_language;                // 0x0045B9BC
// L",", L".", L"+", L"-" sit at 0x3F7B00/04/08/0C (two characters each). UpdateNumberSeparators
// (0x173D0) rewrites the first two per language.
extern UTF16 g_thousandSep;             // 0x003F7B00
extern UTF16 g_minusSign;               // 0x003F7B0C

enum
{
    TEXT_TIME_FORMAT  = 0x988,          // "%1:%2.%3"-style format used by FormatTime
    TEXT_UNIT_METRES  = 0x7C4,
    TEXT_UNIT_FEET    = 0x7C5
};

void   FormatMoney(UTF16 *out, int value);                      // 0x63F50 (out=EAX, value=EDX)
void   FormatTime(UTF16 *out, float seconds);                   // 0x63FD0 (seconds=XMM0, out on the stack)
void   FormatDistance(UTF16 *out, float metres);                 // 0x640B0 (out=EAX, metres on the stack)
void   FormatArgs(UTF16 *dst, const UTF16 *fmt, const UTF16 *a, const UTF16 *b,
                  const UTF16 *c);                              // 0x641C0 (a=EDX, b=ECX, c=EAX)

// 0x557A78: transient strings handed to widgets; reset elsewhere every frame.
class CFeStringPool
{
public:
    UTF16 *AddTime(float seconds);      // 0x64180 (this=EDI, seconds=XMM0)

    UTF16  m_buf[0xC00];
    UTF16 *m_next;                      // +0x1800
};
extern CFeStringPool g_feStrings;       // 0x00557A78

#endif
