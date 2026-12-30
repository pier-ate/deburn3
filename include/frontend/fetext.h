// Front-end number/time/distance text formatting (src/frontend/flow/formattext.cpp, 0x63F50-0x6422B).
#ifndef FRONTEND_FETEXT_H
#define FRONTEND_FETEXT_H

#include "cg1/wstring.h"
#include "core/textids.h"
#include "frontend/fecommon.h"          // g_textBank

extern int   g_language;                // 0x0045B9BC
// g_thousandSep and g_minusSign are in include/cg1/wstring.h.

void   FormatMoney(UTF16 *out, int value);                      // 0x63F50 (out=EAX, value=EDX)
void   FormatTime(UTF16 *out, float seconds);                   // 0x63FD0 (seconds=XMM0, out on the stack)
void   FormatDistance(UTF16 *out, float metres);                 // 0x640B0 (out=EAX, metres on the stack)
void   FormatArgs(UTF16 *dst, const UTF16 *fmt, const UTF16 *a, const UTF16 *b,
                  const UTF16 *c);                              // 0x641C0 (a=EDX, b=ECX, c=EAX)

// CFeStringPool (g_frontEndShared.m_strings 0x557A78), where the screens put such texts, is in frontend/fefade.h. It is emptied
// when a screen closes (CFrontEndShared::Reset), not in every frame.

#endif
