// Front-end number/time/distance text formatting (src/frontend/flow/flow_001.cpp, 0x63F50-0x6422B)
// and the per-frame string pool at 0x557A78. Names are placeholders.
#ifndef FRONTEND_FETEXT_H
#define FRONTEND_FETEXT_H

#include "cg1/wstring.h"
#include "frontend/fecommon.h"          // g_textBank

extern int   g_language;                // 0x0045B9BC
// g_thousandSep and g_minusSign are in include/cg1/wstring.h.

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

// CFeStringPool (g_feFade.m_strings 0x557A78) is in frontend/fefade.h (p8x).

#endif
