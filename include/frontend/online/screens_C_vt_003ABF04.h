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


template <class T> inline T &RawAt(void *base, int offset) { return *(T *)((char *)base + offset); }

// qsort callback of C_vt_003ABF04's board (cdecl): 0x8B370.
int __cdecl CompareBoardRows(const void *a, const void *b);

// 0x8BD20 / 0x8BFF0: the board screen's refresh (screen on the stack, ret 4) and its apply step.
void __stdcall BoardShow(C_vt_003ABF04 *screen);        // 0x8BD20
void __stdcall BoardApply(bool flag);                   // 0x8BFF0

void InitBoardLayout();                                 // 0x8A0E0 (p254_fe; and esp,-16 frame, no arguments)
void BoardShow2();                                      // 0x8AFF0 (no arguments; placeholder name)
extern struct SFeGrid g_feBoardGrid;                    // 0x0056D810 (below); most users read it by offset, as g_fe_56D810
#define g_fe_56D810 ((char *)&g_feBoardGrid)
extern char g_fe_467738[16];                            // 0x00467738

// 0x00467760: the results board's cell callbacks, 9 rows x 5 columns of {draw, size, record} (InitBoardLayout's
// grid->steps; filled by C_vt_003ABF04/ABF84, screens_008/026/030). esc491: one type for every user (the full
// link had three manglings: SFeStep[5], SFeStep026[5], SCellCb*).
struct SFeStep { int a; int b; int c; };                // 12 bytes: a = draw, b = size, c = record
extern SFeStep g_fe_467760[9][5];                       // 0x00467760

// q17x: the board's rows and columns, and the style template of its texts: one type each for every user, as SFeStep (each
// type is part of the object's decorated name, so three types were three objects in the link).
struct SFeCell { float a; float b; bool c; };           // 12 bytes: a = gap in front, b = size
extern SFeCell g_fe_467980[14];                         // 0x00467980 (9 cells, then the extra row of 5)
struct SFeGrid                                          // 0x56D810: the board's text layout, filled by InitBoardLayout 0x8A0E0
{
    CVec2    size;                                      // +0x00 (its constructor puts the object into LTCG's block of start-up objects)
    int      m_08;
    int      count;                                     // +0x0C
    SFeCell *cells;                                     // +0x10
    SFeCell *extra;                                     // +0x14
    SFeStep *steps;                                     // +0x18
    const void *m_1c;                                   // +0x1C
};
struct SFeStyle                                         // also the style part of g_fe_56D850 (0x56D870)
{
    CVec4    colour;                                    // +0x00
    CVec2    a;                                         // +0x10
    CVec2    b;                                         // +0x18
    float    size;                                      // +0x20
    class CFont *font;                                  // +0x24
    int      m_28;                                      // +0x28
    int      m_2c;                                      // +0x2C
    int      m_30;                                      // +0x30
};
extern SFeStyle g_fe_56D660;                            // 0x0056D660 (its users read it as SBoardStyle / SResultStyle too)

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
