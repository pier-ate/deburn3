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

// The file's own constants, in the game's order: the tables further down.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants243(float r) { return r * krPopupWidth; }
#include "core/vec2.h"
#include "core/rdataconst.h"
// The single event set-up screen (CB3SingleEventGameOptionsPage, g_screenMgr+0x2340): the player picks the region, the track and the
// number of laps or cars, or a crash event. "Random" is the first entry of each list.
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "frontend/menuoption.h"            // COptionRange
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/fecommon.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "assets/events.h"
#include "assets/idlist.h"
#include "assets/trackregion.h"         // inline twins (Start expands Find/FindTrackIndex/GetRegion)
#include "game/input.h"

extern const float krItemTextCentreX[9];  // 0x00572104 the scale per item type

#include "profile/calculateddata.h"

#include "frontend/randomunlock.h"      // PickRandomCrashEvent, g_crashEventIds

// COption::InitChoice (0x78D50) as the game inlines it into the menu builders (cf. CB3MultiplayerGameOptionsPage).
static __forceinline void InitBodyChoice(SMenuBody *b, const unsigned short *title, void *items, unsigned char style, unsigned char m_0e, int m_10)
{
    b->title = title;
    b->items = items;
    b->style = style;
    b->kind = 4;
    b->m_disabled = m_0e;
    b->m_choiceDisabled = m_10;
    b->m_04 = 0;
}

// The menu for mode 2: the same body. Start keeps two separate arms that both call 0x8D490, as it has two equal mode
// tables (kStateMode1 / kStateMode2 below): two equal functions the linker folded (/OPT:ICF).
void CB3SingleEventGameOptionsPage::ShowMenuMode2(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 2;
    SMenuBody *body = (SMenuBody *)(p + 0x28);
    InitBodyChoice(body, g_textBank->strings[685], p + 0xdc, (unsigned char)p[0xec], 0, 0);
    SMenuBody *body2 = (SMenuBody *)(p + 0x3c);
    int style2 = *(int *)(p + 0x1e0);
    if (style2 > 1)
        InitBodyChoice(body2, g_textBank->strings[698], p + 0x190, (unsigned char)style2, 0, 0);
    else
        InitBodyChoice(body2, g_textBank->strings[698], p + 0x190, (unsigned char)style2, 1, 0);
    g_widgetMgr.m_vOptionsSelect.OpenList(header, g_k398CC0, body);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_vOptionsSelect.SetItem(0, on, krItemTextCentreX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_vOptionsSelect.SetItem(1, on, krItemTextCentreX[type]);
    }
}
extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)
CgsID PickRandomTrackB();               // 0x9AC40 (CB3OnlineGameOptionsPageStorage)
CgsID __stdcall PickRandomTrackInRegion(int region);    // 0x9ADB0

// CIdList::GetRegion as Start expands it. The name buffer must have 13 bytes: CgsIDToString writes 12 characters and the
// NUL, and a bigger one changes the stack layout.
static __forceinline int TrackIdRegion8(CgsID id)
{
    char name[13];
    CgsIDToString(id, name);
    switch (name[0]) {
    case 'A':
        return REGION_AS;
    case 'E':
        return REGION_EU;
    }
    return name[0] == 'U' ? REGION_US : REGION_NONE;
}

// FUNCTION: 0x0008c920 ?Start@CB3SingleEventGameOptionsPage@@
// Opens the event set-up screen: three pick lists, each
// with a random entry (text 0x2CB) first: the open crash events (+0x1E8 ids, +0x518 texts, +0x6B0 count,
// +0x6BC cursor), the regions that have an open track (+0xCC values, +0xDC texts 0x2CC..0x2CE, +0xEC count,
// +0x6B4 cursor) and the open tracks of the chosen region (+0xF0 ids, +0x190 texts, +0x1E0 count, +0x6B8
// cursor); then the menu for the mode (two or three rows), the title (text 0x181) and the help bar.
bool CB3SingleEventGameOptionsPage::Start(int mode)
{
    char *p = (char *)this;
    *(int *)(p + 0x20) = mode;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    // ONLY-MATCHING: SetCurrentScreen's four stores must all be volatile, so that they stay together and in order.
    *(void *MATCH_VOLATILE *)&g_feFade.m_screen = this;
    *(MATCH_VOLATILE bool *)&g_feFade.m_startFlag = false;
    *(MATCH_VOLATILE float *)&g_feFade.m_timer = 0.0f;
    *(MATCH_VOLATILE int *)&g_feFade.m_phase = 2;
    *(unsigned short *)(p + 0xC8) = 0;
    *(unsigned short *)(p + 0xCA) = 5;

    *(int *)(p + 0x518) = 0x2CB;
    *(CgsID *)(p + 0x1E8) = PickRandomCrashEvent();
    *(int *)(p + 0x6B0) = 1;
    int &countA = *(int *)(p + 0x6B0);
    int i = 0;
    do {
        if (IsLocked(i))
            continue;
        *(CgsID *)(p + 0x1E8 + countA * 8) = g_crashEventIds[i];
        *(int *)(p + 0x518 + countA * 4) = i >= 0 ? i + 0x5AD : 0x47B;
        countA++;
    } while (++i < 100);
    if (*(int *)(p + 0x6BC) >= countA)
        *(int *)(p + 0x6BC) = 0;

    int &countB = *(int *)(p + 0xEC);
    *(int *)(p + 0xCC) = 3;
    *(int *)(p + 0xDC) = 0x2CB;
    countB = 1;
    for (int r = 0; r < 3; r++) {
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            if (IdListIndexOf(&g_game.trackList, id) < 0)
                continue;
            int t = TrackIndexOf(id);
            if (t != -1 && !g_calculatedData.m_trackOpen[t])
                continue;
            if (TrackIdRegion8(id) != r)
                continue;
            *(int *)(p + 0xCC + countB * 4) = r;
            int text;
            switch (r) {
            case 0:
                text = 0x2CC;
                break;
            case 1:
                text = 0x2CD;
                break;
            case 2:
                text = 0x2CE;
                break;
            default:
                text = 0;
                break;
            }
            *(int *)(p + 0xDC + countB * 4) = text;
            countB++;
            break;
        }
    }
    if (*(int *)(p + 0x6B4) >= countB)
        *(int *)(p + 0x6B4) = 0;

    int &countC = *(int *)(p + 0x1E0);
    *(int *)(p + 0x190) = 0x2CB;
    if (*(int *)(p + 0x6B4) == 0) {
        *(CgsID *)(p + 0xF0) = PickRandomTrackB();
        countC = 1;
    } else {
        int region = *(int *)(p + 0xCC + *(int *)(p + 0x6B4) * 4);
        *(CgsID *)(p + 0xF0) = PickRandomTrackInRegion(region);
        countC = 1;
        // ONLY-MATCHING: the count and the index must both be read again at the loop head.
        for (int i = 0; i < *(MATCH_VOLATILE int *)&g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[*(MATCH_VOLATILE int *)&i];
            if (IdListIndexOf(&g_game.trackList, id) < 0)
                continue;
            int t = TrackIndexOf(id);
            if (t != -1 && !g_calculatedData.m_trackOpen[t])
                continue;
            if (TrackIdRegion8(id) != region)
                continue;
            *(CgsID *)(p + 0xF0 + countC * 8) = id;
            int index = TrackIndexOf(id);
            *(int *)(p + 0x190 + countC * 4) = index > -1 ? g_optionTextIds[index] : 0x4E9;
            countC++;
        }
    }
    if (*(int *)(p + 0x6B8) >= countC)
        *(int *)(p + 0x6B8) = 0;

    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x604 / 4]);
    switch (*(int *)(p + 0x20)) {      // must read the stored mode, not `mode`

    case 1:
        ShowMenuTwo(0);
        break;
    case 2:
        ShowMenuMode2(0);
        break;
    case 3:
        ShowMenu(0);
        break;
    default:
        ShowMenuThree(0);
        break;
    }
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x111, 3);
    g_widgetMgr.m_promptBar.Refresh();
    *(int *)(p + 0x6C4) = 0;
    return true;
}

// FUNCTION: 0x0008cdb0
// Per-frame update: while the screen is in phase 5, runs the step for its sub-state.
void CB3SingleEventGameOptionsPage::Update()
{
    CONV_ALIGN_OBJ();       // ONLY-MATCHING
    if (g_feFade.m_phase == 5) {
        switch (*(int *)((char *)this + 0x6c4)) {
        case 0:
            UpdateMenu();
            break;
        case 1:
            UpdateScroll();
            break;
        }
    }
}

// UpdateMenu must play the move cue through this helper, and its other sounds through SfxPlayInline: called directly,
// FindSound (0x1C9E50) takes its parameters in other registers.
static __forceinline void EventMoveCue()
{
    g_sfx.PlayVertical();
}

// FUNCTION: 0x0008cdf0 ?UpdateMenu@CB3SingleEventGameOptionsPage@@
// Phase-5 step in state 0: accept starts the selected event (mode 3 looks its track up from the
// event table at +0x1E8, otherwise the entry at +0xF0), back leaves with the back cue, up/down
// move the selection (+0x24 of the +0x26 entries) with the move cue, left/right enter state 1.
void CB3SingleEventGameOptionsPage::UpdateMenu()
{
    char *p = (char *)this;
    unsigned short *selected = (unsigned short *)(p + 0x24);
    unsigned short *count = (unsigned short *)(p + 0x26);
    if (g_game.input.MenuAccept(0)) {
        if (*(int *)(p + 0x20) == 3) {
            int index = *(int *)(p + 0x6bc);
            *(CgsID *)(p + 0x10) = *(CgsID *)(p + 0x1e8 + index * 8);
            *(CgsID *)(p + 0x8) = GetEventTrack(*(CgsID *)(p + 0x10));
            *(int *)(p + 0x18) = 0;
        } else {
            int index = *(int *)(p + 0x6b8);
            *(CgsID *)(p + 0x8) = *(CgsID *)(p + 0xf0 + index * 8);
            *(int *)(p + 0x10) = 0;
            *(int *)(p + 0x14) = 0;
            *(int *)(p + 0x18) = *(int *)(p + 0x6c0);
        }
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                SfxPlayInline(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                SfxPlayInline(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                SfxPlayInline(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                SfxPlayInline(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuUp(0) && *selected != 0) {
        (*selected)--;
        EventMoveCue();
        return;
    }
    if (g_game.input.MenuDown(0) && (int)*selected + 1 < (int)*count) {
        (*selected)++;
        EventMoveCue();
        return;
    }
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        UpdateScroll();
}

static const int kStateMode0[3]  = { 0, 1, 3 };         // 0x392808
static const int kStateMode1[2]  = { 0, 1 };            // 0x392814
static const int kStateMode2[2]  = { 0, 1 };            // 0x39281C
static const int kStateMode3[1]  = { 2 };               // 0x392824

// FUNCTION: 0x0008d020 ?UpdateScroll@CB3SingleEventGameOptionsPage@@
// Left/right on the selected row of the event-setup screen: changes the
// row's value (wrapping), refreshes its item and, for the track row, rebuilds the track list
// (0x79590 is the same step on the other event screen).
void CB3SingleEventGameOptionsPage::UpdateScroll()
{
    CONV_STACK_THIS();
    char *p = (char *)this;
    int mode = *(int *)(p + 0x20);
    int *cur;
    int hi;
    int lo;
    int variant;
    switch (mode) {
    default:
        variant = kStateMode0[*(unsigned short *)(p + 0x24)];
        break;
    case 3:
        variant = kStateMode3[*(unsigned short *)(p + 0x24)];
        break;
    case 2:
        variant = kStateMode2[*(unsigned short *)(p + 0x24)];
        break;
    case 1:
        variant = kStateMode1[*(unsigned short *)(p + 0x24)];
        break;
    }

    switch (variant) {
    default:
        hi = *(int *)(p + 0xEC);
        cur = (int *)(p + 0x6B4);
        lo = 0;
        break;
    case 3:
        cur = (int *)(p + 0x6C0);
        lo = *(unsigned short *)(p + 0xC8);
        hi = *(unsigned short *)(p + 0xCA) + 1;
        break;
    case 2:
        hi = *(int *)(p + 0x6B0);
        cur = (int *)(p + 0x6BC);
        lo = 0;
        break;
    case 1:
        hi = *(int *)(p + 0x1E0);
        cur = (int *)(p + 0x6B8);
        lo = 0;
        break;
    }

    int old = *cur;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    bool left = false;
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i] && pads[i]->menu.rep[kMenuLeft].pressed) {
            left = true;
            break;
        }
    }
    if (left) {
        if (--*cur < lo)
            *cur = hi - 1;
    } else if (g_game.input.MenuRight(0)) {
        if (++*cur >= hi)
            *cur = lo;
    }
    if (*cur == old)
        return;

    int row = *(unsigned short *)(p + 0x24);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[row].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(row, *cur, krItemTextCentreX[type]);
    if (!g_sfx.m_verticalStarted) {      // CSfxPlayer::PlayVertical inlined
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_enabled)
            SfxPlayInline(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
        else
            SfxPlayInline(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
    if (variant != 0)
        return;

    if (*(int *)(p + 0x6B4) == 0) {
        *(CgsID *)(p + 0xF0) = PickRandomTrackB();
        *(int *)(p + 0x1E0) = 1;
    } else {
        int region = *(int *)(p + 0xCC + *(int *)(p + 0x6B4) * 4);
        *(CgsID *)(p + 0xF0) = PickRandomTrackInRegion(region);
        *(int *)(p + 0x1E0) = 1;
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            if (g_game.trackList.Find(id) < 0)
                continue;
            int t = FindTrackIndex(id);
            if (t != -1 && !g_calculatedData.m_trackOpen[t])
                continue;
            if (g_game.trackList.GetRegion(id) != region)
                continue;
            *(CgsID *)(p + 0xF0 + *(int *)(p + 0x1E0) * 8) = id;
            int index = FindTrackIndex(id);
            *(int *)(p + 0x190 + *(int *)(p + 0x1E0) * 4) = index > -1 ? g_optionTextIds[index] : 0x4E9;
            (*(int *)(p + 0x1E0))++;
        }
    }
    *(int *)(p + 0x6B8) = 0;
    mode = *(int *)(p + 0x20);
    if (mode >= 0 && mode <= 2) {
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(1, *(int *)(p + 0x1E0) > 1);
        type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(1, *(int *)(p + 0x6B8), krItemTextCentreX[type]);
    }
}

// COption::InitRange (0x78D90) inlined: a range entry over min..max.
static __forceinline void InitBodyRange(SMenuBody *b, const COptionRange *range, const unsigned short *title, unsigned char m_0e, int m_10)
{
    b->title = title;
    b->items = (void *)range;
    b->style = (unsigned char)(range->max - range->min);
    b->kind = 5;
    b->m_disabled = m_0e;
    b->m_choiceDisabled = m_10;
    b->m_04 = 0;
}

// FUNCTION: 0x0008d330 ?ShowMenuThree@CB3SingleEventGameOptionsPage@@QAEXG@Z
// body2 must get a whole InitBodyChoice in each arm, although only m_0e differs.
// The three-column variant of ShowMenuTwo: a third body (+0x50, kind 5) over the items at +0xc8.
void CB3SingleEventGameOptionsPage::ShowMenuThree(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 3;
    SMenuBody *body = (SMenuBody *)(p + 0x28);
    InitBodyChoice(body, g_textBank->strings[685], p + 0xdc, (unsigned char)p[0xec], 0, 0);
    SMenuBody *body2 = (SMenuBody *)(p + 0x3c);
    int style2 = *(int *)(p + 0x1e0);
    if (style2 > 1)
        InitBodyChoice(body2, g_textBank->strings[698], p + 0x190, (unsigned char)style2, 0, 0);
    else
        InitBodyChoice(body2, g_textBank->strings[698], p + 0x190, (unsigned char)style2, 1, 0);
    InitBodyRange((SMenuBody *)(p + 0x50), (const COptionRange *)(p + 0xc8), g_textBank->strings[691], 0, 0);
    g_widgetMgr.m_vOptionsSelect.OpenList(header, g_k398CC0, body);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_vOptionsSelect.SetItem(0, on, krItemTextCentreX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_vOptionsSelect.SetItem(1, on, krItemTextCentreX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[2].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6c0);
        g_widgetMgr.m_vOptionsSelect.SetItem(2, on, krItemTextCentreX[type]);
    }
}

// FUNCTION: 0x0008d490 ?ShowMenuTwo@CB3SingleEventGameOptionsPage@@
// The two-column variant of ShowMenu: a second body (+0x3C) with its own items (+0x190) and style (+0x1E0).
void CB3SingleEventGameOptionsPage::ShowMenuTwo(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 2;
    SMenuBody *body = (SMenuBody *)(p + 0x28);
    InitBodyChoice(body, g_textBank->strings[685], p + 0xdc, (unsigned char)p[0xec], 0, 0);
    SMenuBody *body2 = (SMenuBody *)(p + 0x3c);
    int style2 = *(int *)(p + 0x1e0);
    if (style2 > 1)
        InitBodyChoice(body2, g_textBank->strings[698], p + 0x190, (unsigned char)style2, 0, 0);
    else
        InitBodyChoice(body2, g_textBank->strings[698], p + 0x190, (unsigned char)style2, 1, 0);
    g_widgetMgr.m_vOptionsSelect.OpenList(header, g_k398CC0, body);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_vOptionsSelect.SetItem(0, on, krItemTextCentreX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_vOptionsSelect.SetItem(1, on, krItemTextCentreX[type]);
    }
}

// FUNCTION: 0x0008d590
// The one-row variant for mode 3: only the list of crash events (+0x518).
void CB3SingleEventGameOptionsPage::ShowMenu(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 1;
    unsigned char style = (unsigned char)p[0x6b0];
    SMenuBody *body = (SMenuBody *)(p + 0x28);
    body->title = g_textBank->strings[699];
    body->items = p + 0x518;
    body->style = style;
    body->kind = 4;
    body->m_disabled = 0;
    body->m_choiceDisabled = 0;
    body->m_04 = 0;
    g_widgetMgr.m_vOptionsSelect.OpenList(header, g_k398CC0, body);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6bc);
        g_widgetMgr.m_vOptionsSelect.SetItem(0, on, krItemTextCentreX[type]);
    }
}

// FUNCTION: 0x0008d630
// A random one of the unlocked crash events, or 0. The loops must stay do-while.
CgsID PickRandomCrashEvent()
{
    int count = 0;
    int i = 0;
    do {
        if (!IsLocked(i))
            count++;
        i++;
    } while (i < kNumUnlockables);

    if (count > 0) {
        int pick = g_feRandom.Int() % count;

        int n = 0;
        CgsID id;
        i = 0;
        do {
            id = g_crashEventIds[i];
            if (!IsLocked(i)) {
                if (pick == n)
                    return id;
                n++;
            }
            i++;
        } while (i < kNumUnlockables);
        return id;
    }
    return 0;
}
