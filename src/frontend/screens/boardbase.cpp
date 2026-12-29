// What the online result boards share: opening, button prompts, table layout, adding a row. Four classes derive from
// CResultBoardPage (frontend/screenmgr.h); the shared functions are written as members of one of them,
// CB3OnlineCrashResultsPage, and the others cast to it. The input is in boardinput.cpp.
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
#include "gamemodes/onlinemodeglobals.h"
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
    m_shownTime = 0.0f;
    m_state = STATE_BOARD;
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 128;
    m_countdownText = text;
    m_buttons = 0xFFFFFFFFui64;         // no real mask, so that SetMask sees a change
    SetMask(flags);
    SetCurrentScreen(this);
    return true;
}

// FUNCTION: 0x0008a060
// Sets the 64-bit mask of button prompts (HINT_, frontend/widgetmgr.h) and refreshes the prompt bar. The two flags say whether
// it has any prompt for the button of "back" (back, cancel, no, quit ..) and of "accept" (select, continue, yes, next round ..).
void CB3OnlineCrashResultsPage::SetMask(unsigned __int64 mask)
{
    if (mask != m_buttons) {
        m_buttons = mask;
        if (g_widgetMgr.m_prompts.m_active)
            g_widgetMgr.m_prompts.Release();
        m_canGoBack = (mask & 0x419E9003) != 0;
        m_canAccept = (mask & 0x000001C00020681Cui64) != 0;
        g_widgetMgr.m_prompts.Prepare(mask, PADARROW_UP_DOWN);
    }
}

// The two text-layout tables of the board (0x56D810 and 0x56D660 / 0x56D870), laid out by 0x8A0E0.
// SFeBoardTrack, SFeStyle, SFeBoardCell, g_feBoardTracks, g_feBoardStyleTemplate: frontend/online/boardinput.h
// g_feBoardCells 0x00467760 (SFeBoardCell[9][5]): frontend/online/boardinput.h
extern char    g_feBoardWorkText[];                           // 0x00468678
extern const float krBoardTextScale;                    // 0x003925A4 1.4 (boardinput.cpp)
extern CFeTextRecord g_feBoardRecordTemplate;                       // 0x0056D850 the board's text record template
#define g_boardTemplateStyle (*(SFeStyle *)&g_feBoardRecordTemplate.m_colour)    // its style part, 0x56D870 (must not be an object of its own)

// FUNCTION: 0x0008a0e0
// Sets up the board's layout tables: the grid (cells, rows and columns empty) and the two text
// styles (white and the selected colour, font g_graphicsManager.m_font).
void InitBoardLayout()
{
    SFeGrid *grid = &g_feBoardGrid;
    grid->maxSize = CVec2(-1.0f, -1.0f);
    grid->numCols = BOARD_COLS;
    grid->workText = (UTF16 *)g_feBoardWorkText;
    for (int i = 0; i < BOARD_MAX_ROWS; i++) {
        g_feBoardTracks[i].flexible = true;
        g_feBoardTracks[i].size = 0.0f;
        g_feBoardTracks[i].gap = 0.0f;
        for (int j = 0; j < BOARD_COLS; j++) {
            g_feBoardCells[i][j].draw = 0;
            g_feBoardCells[i][j].record = 0;
            g_feBoardCells[i][j].measure = 0;
        }
    }
    for (int i = BOARD_MAX_ROWS; i < BOARD_MAX_ROWS + BOARD_COLS; i++) {
        g_feBoardTracks[i].flexible = false;
        g_feBoardTracks[i].size = 0.0f;
        g_feBoardTracks[i].gap = 0.0f;
    }

    g_feBoardStyleTemplate.colour = g_frontEndShared.m_white;
    g_feBoardStyleTemplate.pivot = CVec2(0.0f, 0.0f);
    g_feBoardStyleTemplate.scale = CVec2(krBoardTextScale, krBoardTextScale);
    g_feBoardStyleTemplate.height = kTwentyFive;
    g_feBoardStyleTemplate.font = g_graphicsManager.m_font;
    g_feBoardStyleTemplate.text = 0;
    g_feBoardStyleTemplate.style = 1;
    g_feBoardStyleTemplate.colourStyle = 1;

    g_boardTemplateStyle.colour = g_frontEndShared.m_selected;
    g_boardTemplateStyle.pivot = CVec2(0.5f, 0.5f);
    g_boardTemplateStyle.scale = CVec2(krBoardTextScale, krBoardTextScale);
    g_boardTemplateStyle.height = kTwentyFive;
    g_boardTemplateStyle.font = g_graphicsManager.m_font;
    g_boardTemplateStyle.text = 0;
    g_boardTemplateStyle.style = 2;

    grid->rows = g_feBoardTracks;
    grid->cols = &BOARD_COLUMN(0);
    grid->cells = &g_feBoardCells[0][0];
}

// FUNCTION: 0x0008a2b0
// Adds a row to the first free place of the board.
void CB3OnlineCrashResultsPage::StoreRow(const SOnlineBoardRow *newRow)
{
    const SOnlineBoardRow *row = newRow;
    for (int i = 0; i < 8; i++) {       // the rows of g_onlineBoard
        if (!g_onlineBoard[i].m_used) {
            g_onlineBoard[i] = *row;
            g_onlineBoard[i].m_used = 1;
            return;
        }
    }
}
extern SFeBoardCell g_feBoardCells[9][5];
extern char g_feBoardWorkText[72];
extern CFeTextRecord g_feBoardRecordTemplate;
