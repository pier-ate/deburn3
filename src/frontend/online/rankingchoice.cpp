// The online screen for choosing a place to play (CB3OnlineSelectTrackPage): a track of one of the three regions, or a
// crash event.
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
inline float UnplacedConstants271(float r) { return r * krPopupWidth; }
#include "core/rdataconst.h"
#include "frontend/online/rankingchoice.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "assets/trackregion.h"         // TrackIndexOf (FindTrackIndex 0x158640 expanded)
#include "assets/idlist.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "cg1/cgsid.h"
#include "frontend/fescreen.h"          // PlayFeStartSound, PlayFeBackSound
#include "frontend/felist.h"

extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)
extern const float krItemTextCentreX[9];  // 0x00572104 the scale per item type

#include "frontend/onlineflowscreens.h" // COnlineScreenSelection

// The selection screen's lists (g_screenMgr+0xC9C0, the same object as CB3OnlineSelectTrackPage). The "vehicles" are the
// crash events: their texts are the events' names (0x5AD on).
struct SSelectionView
{
    char  m_00[0x58];
    int   regions[4];                   // +0x58
    int   regionText[4];                // +0x68
    int   regionCount;                  // +0x78
    int   m_7c;
    CgsID trackIds[20];                 // +0x80
    int   trackText[20];                // +0x120
    int   trackCount;                   // +0x170
    int   m_174;
    CgsID vehicleIds[102];              // +0x178
    int   vehicleText[102];             // +0x4A8
    int   vehicleCount;                 // +0x640
    int   regionPick;                   // +0x644
    int   trackPick;                    // +0x648
    int   vehiclePick;                  // +0x64C
    int   state;                        // +0x650
};

// TrackIdRegion (trackregion.h), but with a buffer of 13 bytes; that size must stay.
static __forceinline int TrackIdRegion13(CgsID id)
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

// FUNCTION: 0x000b2520
// Becomes the current screen: lists the crash events, one entry per region that has tracks and the tracks of the
// chosen region, then shows the menu.
bool COnlineScreenSelection::Prepare()
{
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    SSelectionView *s = (SSelectionView *)this;

    s->vehicleCount = 0;
    int v = 0;
    do {
        s->vehicleIds[s->vehicleCount] = g_crashEventIds[v];
        s->vehicleText[s->vehicleCount] = (v >= 0) ? 0x5ad + v : 0x47b;
        s->vehicleCount++;
        v++;
    } while (v < kNumCrashEventIds);
    if (s->vehiclePick >= s->vehicleCount)
        s->vehiclePick = 0;
    s->regionCount = 0;
    int region = 0;
    while (region < 3) {
        int i = 0;
        while (i < g_game.trackList.count) {
            if (TrackIdRegion13(g_game.trackList.ids[i]) == region) {
                s->regions[s->regionCount] = region;
                int text;
                switch (region) {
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
                s->regionText[s->regionCount] = text;
                s->regionCount++;
                break;
            }
            i++;
        }
        region++;
    }
    if (s->regionPick >= s->regionCount)
        s->regionPick = 0;
    int pickedRegion = s->regions[s->regionPick];
    s->trackCount = 0;
    for (int i = 0; i < g_game.trackList.count; i++) {
        CgsID id = g_game.trackList.ids[i];
        if (TrackIdRegion13(id) == pickedRegion) {
            s->trackIds[s->trackCount] = id;
            int variant = TrackIndexOf(id);
            s->trackText[s->trackCount] = variant > -1 ? g_optionTextIds[variant] : 0x4E9;
            s->trackCount++;
        }
    }
    if (s->trackPick >= s->trackCount)
        s->trackPick = 0;
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x283]);
    ((CB3OnlineSelectTrackPage *)this)->ShowMenu(0);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x141, 3);
    g_widgetMgr.m_promptBar.Refresh();
    s->state = 0;
    return true;
}

// FUNCTION: 0x000b2820 ?Update@CB3OnlineSelectTrackPage@@
void CB3OnlineSelectTrackPage::Update()
{
    if (g_feFade.m_phase == 5) {
        switch (m_state) {
        case 0:
            UpdateMenu();
            break;
        case 1:
            UpdateScroll();
            break;
        }
    }
}

// FUNCTION: 0x000b2860 ?UpdateMenu@CB3OnlineSelectTrackPage@@QAEXXZ
// The menu's input. Accept on an enabled row stores the choice (row 1 a track, table +0x80; row 2 a crash event,
// table +0x178) and leaves the screen; back and MenuPressed10 leave too; up/down move the cursor and switch the
// accept prompt; left/right change the row's value (0xB2B90).
// The locals `timer` and `eventId` must stay, and the two ways back must be written differently.
void CB3OnlineSelectTrackPage::UpdateMenu()
{
    char *p = (char *)this;
    if (g_game.input.MenuAccept(0) && p[0x2a + *(unsigned short *)(p + 0x18) * 20] == 0) {
        switch (*(unsigned short *)(p + 0x18)) {
        case 1: {
            int sel = *(int *)(p + 0x648);
            float timer = g_feFadeDuration;
            *(int *)(p + 4) = 1;
            *(CgsID *)(p + 8) = *(CgsID *)(p + 0x80 + sel * 8);
            *(int *)(p + 0x10) = 0;
            int *eventId = (int *)(p + 0x14);
            *eventId = 0;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = timer;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        }
        case 2: {
            int sel = *(int *)(p + 0x64C);
            *(int *)(p + 4) = 2;
            *(CgsID *)(p + 0x10) = *(CgsID *)(p + 0x178 + sel * 8);
            CgsID track = GetEventTrack(*(CgsID *)(p + 0x10));
            float timer = g_feFadeDuration;
            *(CgsID *)(p + 8) = track;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = timer;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
            return;
        }
        default:
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        // PlayFeBackSound with the channel test inverted: must stay, it keeps this copy apart from the one below.
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (!g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuPressed10(0)) {
        OnlineScreenBack(0x24);
        return;
    }
    CFeListPos *list;
    if (g_game.input.MenuUp(0)) {
        list = (CFeListPos *)(p + 0x18);
        if (list->pos != 0) {
            list->pos--;
            goto moved;
        }
    }
    if (g_game.input.MenuDown(0)) {
        list = (CFeListPos *)(p + 0x18);
        if (list->Next())
            goto moved;
    }
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        UpdateScroll();
    return;
moved:
    {
        CB3PromptsComponent &w = g_widgetMgr.m_prompts;
        if (p[0x2a + list->pos * 20] == 0 && list->pos != 0) {
            unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) | 4;
            w.SetPrompts(flags, 3);
        } else {
            unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) & ~4ULL;
            w.SetPrompts(flags, 3);
        }
        g_sfx.PlayVertical();
    }
}

// FUNCTION: 0x000b2b90 ?UpdateScroll@CB3OnlineSelectTrackPage@@QAEXXZ
// Left/right: changes the value of the row under the cursor (1 track, 2 crash event, else the region, which
// also rebuilds the list of tracks).
void CB3OnlineSelectTrackPage::UpdateScroll()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    char *p = (char *)this;
    int column = *(unsigned short *)(p + 0x18);
    int limit;
    int *cur;
    switch (column) {
    case 1:
        limit = *(int *)(p + 0x170);
        cur = (int *)(p + 0x648);
        break;
    case 2:
        limit = *(int *)(p + 0x640);
        cur = (int *)(p + 0x64c);
        break;
    default:
        limit = *(int *)(p + 0x78);
        cur = (int *)(p + 0x644);
        break;
    }
    if (!g_sfx.m_verticalStarted) {
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
    int old = *cur;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = pads[i];
        if (pad && pad->menu.rep[0].pressed) {
            if (--*cur < 0)
                *cur = limit - 1;
            goto moved;
        }
    }
    if (g_game.input.MenuRight(0)) {
        *cur = *cur + 1;
        if (*cur >= limit)
            *cur = 0;
    }
moved:
    if (*cur == old)
        return;
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[*(unsigned short *)(p + 0x18)].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(*(unsigned short *)(p + 0x18), *cur, krItemTextCentreX[type]);
    if (column > 0 && column <= 2)
        return;
    int region = *(int *)(p + 0x58 + *(int *)(p + 0x644) * 4);
    *(int *)(p + 0x170) = 0;
    for (int i = 0; i < g_game.trackList.count; i++) {
        CgsID id = g_game.trackList.ids[i];
        char name[CGSID_MAX_CHARS + 1];
        CgsIDToString(id, name);
        int r;
        switch (name[0]) {
        case 'A':
            r = 2;
            break;
        case 'E':
            r = 1;
            break;
        default:
            r = (name[0] == 'U') ? 0 : 3;
            break;
        }
        if (r == region) {
            ((CgsID *)(p + 0x80))[*(int *)(p + 0x170)] = id;
            int index = FindTrackIndex(id);
            *(int *)(p + 0x120 + *(int *)(p + 0x170) * 4) = index > -1 ? g_optionTextIds[index] : 0x4E9;
            (*(int *)(p + 0x170))++;
        }
    }
    *(int *)(p + 0x648) = 0;
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(1, *(int *)(p + 0x170) > 0);
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(2, *(int *)(p + 0x640) > 0);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, *(int *)(p + 0x648), krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[2].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(2, *(int *)(p + 0x64c), krItemTextCentreX[type]);
}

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

// FUNCTION: 0x000b2e50 ?ShowMenu@CB3OnlineSelectTrackPage@@
// Sets the menu of three rows up from this screen's lists and switches them to the values the screen holds. A row
// without values is locked (m_0e). Both arms must fill the whole row.
void CB3OnlineSelectTrackPage::ShowMenu(unsigned short count)
{
    CONV_STACK(count);      // ONLY-MATCHING
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x18);
    header->count = count;
    header->columns = 3;
    SMenuBody *body = (SMenuBody *)(p + 0x1c);
    InitBodyChoice(body, g_textBank->strings[0x2AD], p + 0x68, (unsigned char)p[0x78], 0, 0);
    SMenuBody *body2 = (SMenuBody *)(p + 0x30);
    int style2 = *(int *)(p + 0x170);
    if (style2 > 0)
        InitBodyChoice(body2, g_textBank->strings[0x2BA], p + 0x120, (unsigned char)style2, 0, 0);
    else
        InitBodyChoice(body2, g_textBank->strings[0x2BA], p + 0x120, (unsigned char)style2, 1, 0);
    SMenuBody *body3 = (SMenuBody *)(p + 0x44);
    int style3 = *(int *)(p + 0x640);
    if (style3 > 0)
        InitBodyChoice(body3, g_textBank->strings[0x2BB], p + 0x4a8, (unsigned char)style3, 0, 0);
    else
        InitBodyChoice(body3, g_textBank->strings[0x2BB], p + 0x4a8, (unsigned char)style3, 1, 0);
    g_widgetMgr.m_vOptionsSelect.OpenList(header, g_k398CC0, body);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x644);
        g_widgetMgr.m_vOptionsSelect.SetItem(0, on, krItemTextCentreX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x648);
        g_widgetMgr.m_vOptionsSelect.SetItem(1, on, krItemTextCentreX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[2].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x64c);
        g_widgetMgr.m_vOptionsSelect.SetItem(2, on, krItemTextCentreX[type]);
    }
}
