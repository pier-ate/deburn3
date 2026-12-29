// What the online result boards share (src/frontend/screens/boardbase.cpp, boardinput.cpp and groupboard.cpp, 0x89FE0-0x8BFF0): the
// table and its layout, and free functions. The shared member functions are declared in CB3OnlineCrashResultsPage (crashboard.h).
#ifndef FRONTEND_ONLINE_BOARDINPUT_H
#define FRONTEND_ONLINE_BOARDINPUT_H

#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/crashboard.h"
#include "frontend/online/onlinetable.h"
#include "net/netsession.h"
#include "score/crashmessage.h"
#include "core/textbank.h"
#include "hud/hudwidget.h"
#include "vehicle/snapshotbuffer.h"


template <class T> inline T &RawAt(void *base, int offset) { return *(T *)((char *)base + offset); }

// The button prompts after which the result screens ask something first, by their texts (the 64-bit mask of
// CB3PromptsComponent::Prepare 0xD4700).
#define BUTTON_QUIT              0x20000ui64            // back: "Quit"
#define BUTTON_CONTINUE_TO_LOBBY 0x200000ui64           // accept: "Continue To Lobby"
#define BUTTON_QUIT_TO_LOBBY     0x800000ui64           // back: "Quit To Lobby"

// The online mode asks to leave the event. Needs gamemodes/gamemode.h and game/b3game.h.
#define g_quitRequested (((CB3OnlineStageLogic *)g_game.current->mode)->m_quitRequested)

// qsort callback of CB3RoadRageResultsPage's board (cdecl): 0x8B370.
int __cdecl CompareBoardRows(const void *a, const void *b);

// 0x8BD20 lays the board out (screen on the stack, ret 4) and calls 0x8BFF0, which fills its cells; with `flag` the table is laid
// out again for the new texts.
void __stdcall BoardShow(CB3RoadRageResultsPage *screen);        // 0x8BD20
void __stdcall BoardApply(bool flag);                   // 0x8BFF0

void InitBoardLayout();                                 // 0x8A0E0 (no arguments)
void BoardLeave();                                      // 0x8AFF0 (no arguments)
// The table of the result boards, filled by InitBoardLayout 0x8A0E0 (frontend/online/onlinetable.h has the records; each
// has a name of its own here because the types are part of the globals' link names: every user must declare them with these).
struct SFeBoardCell : STableCell {};
struct SFeBoardTrack : STableTrack {};
struct SFeGrid : STable {};
enum { BOARD_MAX_ROWS = 9, BOARD_COLS = 5 };            // row 0 is the captions
extern SFeGrid g_feBoardGrid;                           // 0x0056D810
#define g_feBoardGridBytes ((char *)&g_feBoardGrid)            // the same address, for the harness
// 0x00467738 The sprites behind the rows, by row: CFeSpriteDef *, with room for ten (the next object starts 0x28 on). `char` and
// 16 are only its link name, which must not change.
extern char g_feBoardBars[16];
extern SFeBoardCell g_feBoardCells[BOARD_MAX_ROWS][BOARD_COLS]; // 0x00467760 the cells
extern SFeBoardTrack g_feBoardTracks[BOARD_MAX_ROWS + BOARD_COLS];    // 0x00467980 the rows' heights, then the columns' widths
#define BOARD_COLUMN(i) g_feBoardTracks[BOARD_MAX_ROWS + (i)]

struct SFeStyle : SBoardStyle {};                       // also the style part of g_feBoardRecordTemplate (0x56D870)
extern SFeStyle g_feBoardStyleTemplate;                            // 0x0056D660 the template of the player names' style

// 0x8A700 (ret 0xC): writes text `textId` with the seconds that are left, `value` rounded up, in place of its %1.
void __stdcall FormatTextNumber(UTF16 *dst, int textId, float value);

// 0x8A6B0: true when every connected player has finished.
bool NobodyRacing();

// 0x8A610 (cdecl, address taken): text-box size callback: the size of the box's prompt text.
struct SFeTextBox : SBoardStyle {};
void FeTextBoxSize(CVec2 *out, int unused, SFeTextBox *box);

#endif
