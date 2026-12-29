// The score board of an online event (class CB3CrashResultsPage): one row per player, name and score, best score first.
#define OWN_g_textBank            // must stay
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetextrecord.h"
#include "frontend/online/boardinput.h"
#include "frontend/online/lobbypage.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "score/crashmessage.h"
#include "gamemodes/modetext.h"
#include "app/racetask.h"
#include "track/racetasks.h"            // g_turnBasedChallenge
#include <stdlib.h>
#include <stdio.h>

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
const float krCellGap           = 7.0f;
const float krNameColumnWidth   = 200.0f;
const float krPlaceColumnWidth  = 50.0f;
const float krScoreColumnWidth  = 200.0f;
const float krColumnGap         = 5.0f;
const float krFirstColumnIndent = 40.0f;
const float krTableEndMargin    = 20.0f;
const float krShortColumnWidth  = 140.0f;

// The game has an object here that leaves nothing in the image; a zero vector fits. Its name is a guess.
const CVec2 kResultsPivot(0.0f, 0.0f);
const float krTableTotalWidth = krFirstColumnIndent + krNameColumnWidth + krColumnGap + krPlaceColumnWidth + krColumnGap + krScoreColumnWidth + krTableEndMargin; // 0x0056AA74 520
const float krTableHeight = (krListBottom - krListTop) - 20.0f;         // 0x0056AA6C 305
const float krPanelX = (krMenuTotalWidth - krTableTotalWidth) * 0.5f;   // 0x0056AA20 60
const float krBoardAnchorY = krListTop + 10.0f;                         // 0x0056AA44 95

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants197(float r) { return r * krShortColumnWidth + r * krPopupWidth; }

// The columns of the board (the place column in between stays empty).
enum { COL_NAME, COL_PLACE, COL_SCORE };
extern CFeTextRecord g_feBoardRecords[9][5]; // 0x0056C850
extern CFeTextRecord g_feBoardRecordTemplate;       // 0x0056D850 the text record template
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x1C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x1C4750
// g_feBoardCells 0x00467760 (SFeBoardCell[9][5], the board's cell callbacks): frontend/online/boardinput.h
// The board's cell texts, 9 rows x 5 cells x 35 characters; row 0 is the header row (0x467AB4 is its score cell).
extern UTF16 g_feBoardTexts[9][5][35];     // 0x00467A28

// The results board's per-row cell tables: five cells of {draw, text size, record} per row in g_feBoardCells
// (boardinput.h), their text buffers (35 characters) in g_feBoardTexts and the records at 0x56C850.
// Row 0 is the header row in all three, so board row r uses row r + 1.
extern CFeTextRecord g_feBoardRecords[9][5]; // 0x0056C850
extern CFeTextRecord g_feBoardRecordTemplate;       // 0x0056D850 the text record template
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x1C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x1C4750
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x1C3A80
void FeGetCellTextSizeA(CVec2 *out, int unused, CFeStyledCell *cell);                 // 0x1C4850
void __stdcall LayoutResultCells(CB3CrashResultsPage *screen);    // 0x759F0 (screen on the stack, ret 4)

// The copy of a CFeTextRecord, inlined.
static __forceinline void CopyTextRecord(CFeTextRecord *d, const CFeTextRecord *o)
{
    d->m_outlineColour = o->m_outlineColour;
    d->m_shadowOffset = o->m_shadowOffset;
    d->m_outlineSize = o->m_outlineSize;
    d->m_colour = o->m_colour;
    d->m_pivot = o->m_pivot;
    d->m_scale = o->m_scale;
    d->m_height = o->m_height;
    d->m_font = o->m_font;
    d->m_text = o->m_text;
    d->m_style = o->m_style;
}

// AddRow must call IntToWStr through this helper: called directly, IntToWStr takes its parameters in other registers.
static __forceinline void BoardScoreDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 0, g_thousandSep);
}
int CompareResultEntries(const void *pa, const void *pb);
void __stdcall LayoutResultCells(CB3CrashResultsPage *screen);

// FUNCTION: 0x000755e0 ?AddRow@CB3CrashResultsPage@@UAEXPBUSOnlineBoardRow@@@Z
// Takes in a change of the board (StoreRow), re-sorts it and rebuilds the first and third cell of every
// row (name or "Pending", and the score, or "OUT" when it is negative) with the board's text styles.
// All three tables must be indexed with the same `[n]`.
void CB3CrashResultsPage::AddRow(const SOnlineBoardRow *newRow)
{
    ((CB3OnlineCrashResultsPage *)this)->StoreRow(newRow);
    qsort(g_onlineBoard, 8, 0x38, CompareResultEntries);
    if (g_widgetMgr.m_table.m_active) {
        g_widgetMgr.m_table.DoRelease();
        LayoutResultCells(this);
    }
    const SOnlineBoardRow *entries = g_onlineBoard;
    for (int n = 1; n < g_feBoardGrid.numRows; n++) {
        char name[36];
        if (entries[n - 1].m_used) {
            _snprintf(name, 0x23, "%s", entries[n - 1].m_player);
            Utf8ToUnicode(name, g_feBoardTexts[n][0], 0x23);
        } else {
            _snprintf(name, 0x23, "%s", "Pending");
            Utf8ToUnicode(name, g_feBoardTexts[n][0], 0x23);
        }
        g_feBoardRecordTemplate.m_text = g_feBoardTexts[n][COL_NAME];
        CopyTextRecord(&g_feBoardRecords[n][COL_NAME], &g_feBoardRecordTemplate);
        g_feBoardRecords[n][COL_NAME].m_colour = g_frontEndShared.m_selected;
        CVec2 pivot(0.0f, 0.5f);
        g_feBoardRecords[n][COL_NAME].m_pivot = pivot;
        g_feBoardCells[n][COL_NAME].draw = (PTableCellCb)DrawFeCellFitB;
        g_feBoardCells[n][COL_NAME].measure = (PTableCellCb)FeGetCellTextSize;
        g_feBoardCells[n][COL_NAME].record = &g_feBoardRecords[n][COL_NAME];
    }
    int count = g_feBoardGrid.numRows;
    for (int n = 1; n < count; n++) {
        if (entries[n - 1].m_used) {
            if (entries[n - 1].m_eventScore >= 0) {
                BoardScoreDigits(g_feBoardTexts[n][COL_SCORE], entries[n - 1].m_eventScore);
            } else {
                UTF16 *dst = g_feBoardTexts[n][2];
                const UTF16 *src = g_textBank->strings[TEXT_OUT];
                UTF16 *last = dst + 0x22;
                UTF16 *d = dst;
                *d = *src;
                while (d < last) {
                    if (*src == 0)
                        goto copied;
                    *++d = *++src;
                }
                *last = 0;
            copied:;
            }
            g_feBoardRecordTemplate.m_text = g_feBoardTexts[n][COL_SCORE];
            CopyTextRecord(&g_feBoardRecords[n][COL_SCORE], &g_feBoardRecordTemplate);
            g_feBoardRecords[n][COL_SCORE].m_colour = g_frontEndShared.m_caption;
            CVec2 pivot(1.0f, 0.5f);
            g_feBoardRecords[n][COL_SCORE].m_pivot = pivot;
            g_feBoardCells[n][COL_SCORE].draw = (PTableCellCb)DrawFeCellFitA;
            g_feBoardCells[n][COL_SCORE].measure = (PTableCellCb)FeGetCellTextSizeA;
            g_feBoardCells[n][COL_SCORE].record = &g_feBoardRecords[n][COL_SCORE];
        } else {
            g_feBoardCells[n][COL_SCORE].draw = 0;
            g_feBoardCells[n][COL_SCORE].measure = 0;
            g_feBoardCells[n][COL_SCORE].record = 0;
        }
    }
    g_widgetMgr.m_table.FitToText();
}

// FUNCTION: 0x00075950 ??4CFeTextRecord@@
// The three callers (0x759F0 here, 0x96FE0, 0xCF5F9) all call it.
// ONLY-MATCHING: extern inline together with noinline (the game's callers treat it as an inline that was not expanded).
extern inline __declspec(noinline) CFeTextRecord &CFeTextRecord::operator=(const CFeTextRecord &o)
{
    m_outlineColour = o.m_outlineColour;
    m_shadowOffset = o.m_shadowOffset;
    m_outlineSize = o.m_outlineSize;
    m_colour = o.m_colour;
    m_pivot = o.m_pivot;
    m_scale = o.m_scale;
    m_height = o.m_height;
    m_font = o.m_font;
    m_text = o.m_text;
    m_style = o.m_style;
    return *this;
}

// FUNCTION: 0x000759b0
// qsort order: valid entries first, then by descending score.
int CompareResultEntries(const void *pa, const void *pb)
{
    const SOnlineBoardRow *a = (const SOnlineBoardRow *)pa;
    const SOnlineBoardRow *b = (const SOnlineBoardRow *)pb;
    if (!b->m_used)
        return -1;
    if (!a->m_used)
        return 1;
    if (a->m_eventScore < b->m_eventScore)
        return 1;
    if (a->m_eventScore > b->m_eventScore)
        return -1;
    return 0;
}

extern struct SBoardStyle g_feBoardStyles[];  // 0x0056D6B0
#define g_feBoardScoreStyle (g_feBoardStyles[COL_SCORE])  // 0x0056D730
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
struct SPromptOwner;
struct SPromptText;
void DrawPromptText(const CVec2 *anchor, const CVec2 *maxSize, unsigned short *buf, const SPromptOwner *owner,
                    const SPromptText *text);   // 0x8A340

// LayoutResultCells must call FormatInt 0x589E0 and FormatWithText 0x2C080 through these helpers: called directly,
// functions further down take their parameters in other registers.
static __forceinline void ResultRoundText(const int &round, UTF16 *dst, const UTF16 *fmt)
{
    FormatInt(&round, dst, fmt);
}

static __forceinline void ResultNameText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    FormatWithText(name, dst, fmt);
}

// FUNCTION: 0x000759f0
// Lays the board out: the number of rows, the column widths and gaps, the panel, and the header's last cell. That cell
// shows "ROUND n", or after the last round "<name> WINS!" with the leader's name.
// The arm order (the name arm last, behind `if (0)`) and the store order of the columns must stay.
void __stdcall LayoutResultCells(CB3CrashResultsPage *screen)
{
    InitBoardLayout();
    CB3StageLogic *mode = g_game.current->mode;
    if (mode->IsTurnBased() && !mode->IsCrashBattle() && !g_onlineStage) {
        g_feBoardGrid.numRows = g_turnBasedChallenge.m_numPlayers + 1;    // the number of players
    } else {
        int n = 0;
        for (int i = 0; i < g_netSession.m_numPlayers; i++)
            if (g_netSession.m_players[i])
                n++;
        g_feBoardGrid.numRows = g_numLocalRacers + n + 1;
    }
    g_feBoardTracks[0].gap = 0.0f;
    g_feBoardTracks[1].gap = krCellGap; g_feBoardTracks[2].gap = krCellGap; g_feBoardTracks[3].gap = krCellGap; g_feBoardTracks[4].gap = krCellGap;
    g_feBoardTracks[5].gap = krCellGap; g_feBoardTracks[6].gap = krCellGap; g_feBoardTracks[7].gap = krCellGap; g_feBoardTracks[8].gap = krCellGap;
    BOARD_COLUMN(COL_NAME).size = krNameColumnWidth;
    BOARD_COLUMN(COL_NAME).gap = krFirstColumnIndent;
    BOARD_COLUMN(COL_PLACE).size = krPlaceColumnWidth;
    BOARD_COLUMN(COL_PLACE).gap = krColumnGap;
    BOARD_COLUMN(COL_SCORE).size = krScoreColumnWidth;
    BOARD_COLUMN(COL_SCORE).gap = krColumnGap;
    g_feBoardRecordTemplate.m_height = 22.0f;
    // The rounds are asked for a second time only when they are below the limit.
    CStageBase *session = g_game.current;
    {
        int round;
        int got = mode->GetNumRoundsPlayed();
        // ONLY-MATCHING: the function table is read before the number is stored (the call is session->GetNumLaps(),
        // slot 6), and the number is read back (volatile) in two equal arms; the condition means nothing.
        typedef int (__fastcall *PFN_GetNumLaps)(CStageBase *);
        PFN_GetNumLaps *table = *(PFN_GetNumLaps **)session;
        round = got;
        int limit = table[6](session);
        int first;
        if ((int)mode > 0)
            first = *(MATCH_VOLATILE int *)&round;
        else
            first = *(MATCH_VOLATILE int *)&round;
        if (first < limit)
            round = mode->GetNumRoundsPlayed();
        else if (g_onlineBoard[0].m_used)
            goto withName;
        ResultRoundText(round, g_feBoardTexts[0][COL_SCORE], g_textBank->strings[TEXT_ROUND_NUMBER]);
    }
    {
        g_feBoardRecordTemplate.m_text = g_feBoardTexts[0][COL_SCORE];
        g_feBoardRecords[0][COL_SCORE] = g_feBoardRecordTemplate;
        g_feBoardRecords[0][COL_SCORE].m_colour = g_frontEndShared.m_selected;
        g_feBoardRecords[0][COL_SCORE].m_pivot = CVec2(1.0f, 0.5f);
        g_feBoardCells[0][COL_SCORE].draw = (PTableCellCb)DrawFeCellFitB;
        g_feBoardCells[0][COL_SCORE].measure = (PTableCellCb)FeGetCellTextSize;
        g_feBoardCells[0][COL_SCORE].record = &g_feBoardRecords[0][COL_SCORE];
    }
    if (0) {
    withName:
        CUtf8Text name;
        name.text = (const char *)g_onlineBoard[0].m_player;
        ResultNameText(name, g_feBoardTexts[0][COL_SCORE], g_textBank->strings[TEXT_WINS]);
        g_feBoardScoreStyle.colour = g_feBoardStyleTemplate.colour;
        g_feBoardScoreStyle.scale = g_feBoardStyleTemplate.scale;
        g_feBoardScoreStyle.height = g_feBoardStyleTemplate.height;
        g_feBoardScoreStyle.font = g_feBoardStyleTemplate.font;
        g_feBoardScoreStyle.style = g_feBoardStyleTemplate.style;
        g_feBoardScoreStyle.colourStyle = g_feBoardStyleTemplate.colourStyle;
        g_feBoardScoreStyle.text = g_feBoardTexts[0][COL_SCORE];
        g_feBoardScoreStyle.pivot = CVec2(1.0f, 0.5f);
        g_feBoardCells[0][COL_SCORE].draw = (PTableCellCb)DrawPromptText;
        g_feBoardCells[0][COL_SCORE].record = &g_feBoardScoreStyle;
        g_feBoardCells[0][COL_SCORE].measure = (PTableCellCb)FeTextBoxSize;
    }
    screen->m_anchor = CVec2(krPanelX, krBoardAnchorY);
    screen->m_pivot = CVec2(0.0f, 0.0f);
    screen->m_size = CVec2(krTableTotalWidth, krTableHeight);
    {
        CVec2 size(krTableTotalWidth, krTableHeight);
        CVec2 zero(0.0f, 0.0f);
        CVec2 box(krPanelX, krBoardAnchorY);
        g_widgetMgr.m_table.PrepareRowBackgrounds(&box, &size, 0, &zero, false, &g_feBoardGrid, (CFeSpriteDef **)g_feBoardBars);
    }
    g_widgetMgr.m_table.FitToText();
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
