// Helpers in src/frontend/screens/C_vt_003ABF04.cpp (0x89FE0-0x8BD20): the online screens' shared
// base methods (COnlineScreen3ABF84 is the family's layout), the score board rows and the number
// formatter.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABF04_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABF04_H

#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "net/netsession_min.h"
#include "score/scoremessage.h"
#include "core/textbank.h"
#include "hud/hudwidget.h"
#include "vehicle/netsnapshot.h"

extern unsigned short *g_feTextHeap;            // 0x00559278 bump allocator for screen texts

template <class T> inline T &RawAt(void *base, int offset) { return *(T *)((char *)base + offset); }

// qsort callback of C_vt_003ABF04's board (cdecl): 0x8B370.
int __cdecl CompareBoardRows(const void *a, const void *b);

// 0x8BD20 / 0x8BFF0: the board screen's refresh (screen on the stack, ret 4) and its apply step; the
// argument is a four-byte flag record whose upper bytes are never written.
struct SBoardFlag { unsigned char on; char pad[3]; };
void __stdcall BoardShow(C_vt_003ABF04 *screen);        // 0x8BD20
void __stdcall BoardApply(SBoardFlag flag);             // 0x8BFF0

void InitBoardLayout();                                 // 0x8A0E0 (p254_fe; and esp,-16 frame, no arguments)
void BoardShow2();                                      // 0x8AFF0 (no arguments; placeholder name)
extern char g_fe_56D810[0x20];                          // 0x0056D810 (placeholder: text box constants)
extern char g_fe_467738[16];                            // 0x00467738

// 0x00467760: the results board's cell callbacks, 9 rows x 5 columns of {draw, size, record} (InitBoardLayout's
// grid->steps; filled by C_vt_003ABF04/ABF84, screens_008/026/030). esc491: one type for every user (the full
// link had three manglings: SFeStep[5], SFeStep026[5], SCellCb*).
struct SFeStep { int a; int b; int c; };                // 12 bytes: a = draw, b = size, c = record
extern SFeStep g_fe_467760[9][5];                       // 0x00467760

// 0x8A700 (ret 0xC): formats the number `value + 1` into dst using text `textId` as the format.
void __stdcall FormatTextNumber(UTF16 *dst, int textId, float value);

// 0x8A6B0: true when every connected player is ready (placeholder name).
bool AllPlayersReady();

// 0x8A610 (cdecl, address taken): text-box size callback: the size of the box's prompt text.
struct SFeTextBox
{
    CVec4                 colour;       // +0x00
    char                  m_pad10[0x20 - 0x10];
    float                 height;       // +0x20
    struct CFont         *font;         // +0x24
    const unsigned short *text;         // +0x28
    int                   m_2c;         // +0x2C
    int                   m_30;         // +0x30
};
void FeTextBoxSize(CVec2 *out, int unused, SFeTextBox *box);

#endif
