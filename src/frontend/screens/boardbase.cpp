// The base of the online result boards (CB3OnlineCrashResultsPage): opening, button prompts, table layout, adding a row.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants239(float r) { return r * krPopupWidth; }
#include "net/sessionhost.h"         // IsSessionHost
#include "frontend/online/boardinput.h"
#include <stdlib.h>
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "gamemodes/modec.h"
#include "audio/soundmgr.h"
#include "frontend/feheap.h"
#include "frontend/afterrace.h"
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
// Becomes the current screen with the button prompts `flags` and a fresh text block.
bool CB3OnlineCrashResultsPage::Open(unsigned flags)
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
// Sets the 64-bit mask of button prompts: refreshes the two flags derived from it and the prompt bar.
void CB3OnlineCrashResultsPage::SetMask(unsigned __int64 mask)
{
    unsigned lo = (unsigned)mask;
    unsigned hi = (unsigned)(mask >> 32);
    if (lo != RawAt<unsigned>(this, 0x38) || hi != RawAt<unsigned>(this, 0x3C)) {
        RawAt<unsigned>(this, 0x38) = lo;
        RawAt<unsigned>(this, 0x3C) = hi;
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        RawAt<bool>(this, 0x20) = (mask & 0x419E9003) != 0;
        RawAt<bool>(this, 0x21) = (mask & 0x000001C00020681Cui64) != 0;
        g_widgetMgr.m_prompts.Prepare(mask, 3);
    }
}

// The two text-layout tables of the board (0x56D810 and 0x56D660 / 0x56D870), laid out by 0x8A0E0.
// SFeCell, SFeStyle, SFeStep, g_fe_467980, g_fe_56D660: frontend/online/boardinput.h
// g_fe_467760 0x00467760 (SFeStep[9][5]): frontend/online/boardinput.h
extern char    g_fe_468678[];                           // 0x00468678
extern const float krBoardTextScale;                    // 0x003925A4 1.4 (boardinput.cpp)
extern CFeTextRecord g_fe_56D850;                       // 0x0056D850 the board's text record template
#define g_boardTemplateStyle (*(SFeStyle *)&g_fe_56D850.m_colour)    // its style part, 0x56D870 (must not be an object of its own)
extern CFeTextRecord g_fe_56D850;               // 0x0056D850 the record template

// FUNCTION: 0x0008a0e0
// Sets up the board's layout tables: the grid (cells zeroed, the extra row off) and the two text
// styles (selected colour and the camera target colour, font g_graphicsManager.m_font).
void InitBoardLayout()
{
    SFeGrid *grid = &g_feBoardGrid;
    grid->size = CVec2(-1.0f, -1.0f);
    grid->count = 5;
    grid->workText = g_fe_468678;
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
    g_fe_56D660.m_text = 0;
    g_fe_56D660.m_style = 1;
    g_fe_56D660.m_30 = 1;

    g_boardTemplateStyle.colour = g_feFade.m_selected;
    g_boardTemplateStyle.a = CVec2(0.5f, 0.5f);
    g_boardTemplateStyle.b = CVec2(krBoardTextScale, krBoardTextScale);
    g_boardTemplateStyle.size = g_k3A795C;
    g_boardTemplateStyle.font = g_graphicsManager.m_font;
    g_boardTemplateStyle.m_text = 0;
    g_boardTemplateStyle.m_style = 2;

    grid->cells = g_fe_467980;
    grid->extra = &g_fe_467980[9];
    grid->steps = &g_fe_467760[0][0];
}

// FUNCTION: 0x0008a2b0
// Adds a row to the first free place of the board.
void CB3OnlineCrashResultsPage::ApplyDecrease(int arg)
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
