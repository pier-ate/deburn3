// C_vt_003ABF84. Part of C_vt_003ABF04.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 239 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants239(float r) { return r * krPopupWidth; }
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include "frontend/online/screens_C_vt_003ABF04.h"
#include <stdlib.h>
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "gamemodes/modec.h"
#include "audio/soundmgr.h"
#include "frontend/feheap.h"
#include "frontend/C_vt_003AC150.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "hud/hudwidget.h"
#include "cg1/wstring.h"
#include "cg1/fenode.h"
#include "frontend/fetextrecord.h"
#include "game/racers.h"
#include "core/rdataconst.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "render/graphicsmgr.h"

// FUNCTION: 0x00089fe0
// Becomes the current screen with the widget mask `flags` and a fresh text block.
bool COnlineScreen3ABF84::Open(unsigned flags)
{
    RawAt<float>(this, 0x28) = 0.0f;
    RawAt<int>(this, 0x24) = 0;
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 128;
    RawAt<unsigned short *>(this, 0x30) = text;
    RawAt<int>(this, 0x38) = -1;
    RawAt<int>(this, 0x3C) = 0;
    SetMask(flags);
    SetCurrentScreen(this);
    return true;
}

// FUNCTION: 0x0008a060
// Sets the 64-bit widget mask: refreshes the two flags derived from it and the shared widget.
void COnlineScreen3ABF84::SetMask(unsigned __int64 mask)
{
    unsigned lo = (unsigned)mask;
    unsigned hi = (unsigned)(mask >> 32);
    if (lo != RawAt<unsigned>(this, 0x38) || hi != RawAt<unsigned>(this, 0x3C)) {
        RawAt<unsigned>(this, 0x38) = lo;
        RawAt<unsigned>(this, 0x3C) = hi;
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        RawAt<bool>(this, 0x20) = (mask & 0x419E9003) != 0;
        RawAt<bool>(this, 0x21) = (mask & 0x000001C00020681Cui64) != 0;
        g_widgetMgr.m_w0D80.Func_D4700(mask, 3);
    }
}

// The two text-layout tables of the board (0x56D810 and 0x56D660 / 0x56D870), laid out by 0x8A0E0.
struct SFeCell { float a; float b; bool c; };           // 12 bytes
// SFeStep (12 bytes): frontend/online/screens_C_vt_003ABF04.h
struct SFeGrid                                          // 0x56D810 (g_fe_56D810 is its first 16 bytes)
{
    CVec2    size;                                      // +0x00
    int      m_08;
    int      count;                                     // +0x0C
    SFeCell *cells;                                     // +0x10
    SFeCell *extra;                                     // +0x14
    SFeStep *steps;                                     // +0x18
    const void *m_1c;                                   // +0x1C
};
struct SFeStyle                                         // 0x56D660 / 0x56D870 (0x40 bytes apart in use)
{
    CVec4    colour;                                    // +0x00
    CVec2    a;                                         // +0x10
    CVec2    b;                                         // +0x18
    float    size;                                      // +0x20
    CFont   *font;                                      // +0x24
    int      m_28;                                      // +0x28
    int      m_2c;                                      // +0x2C
    int      m_30;                                      // +0x30
};
extern SFeCell g_fe_467980[14];                         // 0x00467980 (9 cells, then the extra row of 5)
// g_fe_467760 0x00467760 (SFeStep[9][5]): frontend/online/screens_C_vt_003ABF04.h
extern char    g_fe_468678[];                           // 0x00468678
extern SFeStyle g_fe_56D660;                            // 0x0056D660
extern const float krBoardTextScale;                    // 0x003925A4 1.4 (C_vt_003ABF04.cpp)
extern CFeTextRecord g_fe_56D850;                       // 0x0056D850 the board's text record template
#define g_fe_56D870 (*(SFeStyle *)&g_fe_56D850.m_20)    // its style part, 0x56D870 (m15w: one object, not two)
extern CFeTextRecord g_fe_56D850;               // 0x0056D850 the record template
extern char g_fe_56D810[0x20];

// FUNCTION: 0x0008a0e0
// Sets up the board's layout tables: the grid (cells zeroed, the extra row off) and the two text
// styles (selected colour and the camera target colour, font g_graphicsManager.m_font).
void InitBoardLayout()
{
    SFeGrid *grid = (SFeGrid *)g_fe_56D810;
    grid->size = CVec2(-1.0f, -1.0f);
    grid->count = 5;
    grid->m_1c = g_fe_468678;
    for (int i = 0; i < 9; i++) {
        g_fe_467980[i].c = true;
        g_fe_467980[i].b = 0.0f;
        g_fe_467980[i].a = 0.0f;
        for (int j = 0; j < 5; j++) {
            g_fe_467760[i][j].a = 0;
            g_fe_467760[i][j].c = 0;
            g_fe_467760[i][j].b = 0;
        }
    }
    for (int i = 9; i < 14; i++) {
        g_fe_467980[i].c = false;
        g_fe_467980[i].b = 0.0f;
        g_fe_467980[i].a = 0.0f;
    }

    g_fe_56D660.colour = g_feFade.m_white;
    g_fe_56D660.a = CVec2(0.0f, 0.0f);
    g_fe_56D660.b = CVec2(krBoardTextScale, krBoardTextScale);
    g_fe_56D660.size = g_k3A795C;
    g_fe_56D660.font = g_graphicsManager.m_font;
    g_fe_56D660.m_28 = 0;
    g_fe_56D660.m_2c = 1;
    g_fe_56D660.m_30 = 1;

    g_fe_56D870.colour = g_feFade.m_selected;
    g_fe_56D870.a = CVec2(0.5f, 0.5f);
    g_fe_56D870.b = CVec2(krBoardTextScale, krBoardTextScale);
    g_fe_56D870.size = g_k3A795C;
    g_fe_56D870.font = g_graphicsManager.m_font;
    g_fe_56D870.m_28 = 0;
    g_fe_56D870.m_2c = 2;

    grid->cells = g_fe_467980;
    grid->extra = &g_fe_467980[9];
    grid->steps = &g_fe_467760[0][0];
}

// FUNCTION: 0x0008a2b0
// Adds a row to the first free place of the board.
void COnlineScreen3ABF84::ApplyDecrease(int arg)
{
    const SOnlineBoardRow *row = (const SOnlineBoardRow *)arg;
    for (int i = 0; i < 8; i++) {
        if (!g_onlineBoard[i].m_used) {
            g_onlineBoard[i] = *row;
            g_onlineBoard[i].m_used = 1;
            return;
        }
    }
}
extern SFeStep g_fe_467760[9][5];
extern char g_fe_468678[72];
extern CFeTextRecord g_fe_56D850;
