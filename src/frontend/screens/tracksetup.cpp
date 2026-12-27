// An event set-up screen (CB3MultiplayerGameOptionsPage, g_screenMgr+0x2A08): region, track and a number, or a crash event, much like
// CB3SingleEventGameOptionsPage but with another choice of tracks. Also the initialisers of menu options, two random picks of a track,
// and CMenuScreen::Reset.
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
inline float UnplacedConstants207(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "core/textbank.h"
#include "frontend/menuoption.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "game/savegame.h"                           // SProfileRecord, g_profile
#include "frontend/fecommon.h"
#include "frontend/online/lobbypage.h"               // g_onlinePlayers
#include "frontend/flowviews.h"                      // CScreenView2A08 (0x78DD0)
#include "assets/trackregion.h"                      // TrackIdRegion

// FUNCTION: 0x00078d50
void COption::InitChoice(int textId, const void *choices, char count, char b, int c)
{
    label = g_textBank->strings[textId];
    m_choices = choices;
    this->count = count;
    kind = OPTION_CHOICE;
    m_disabled = b;
    m_choiceDisabled = c;
    m_04 = 0;
}

// FUNCTION: 0x00078d90
void COption::InitRange(const COptionRange *range, int textId, char b, int c)
{
    label = g_textBank->strings[textId];
    m_choices = range;
    count = range->max - range->min;
    kind = OPTION_RANGE;
    m_disabled = b;
    m_choiceDisabled = c;
    m_04 = 0;
}

CgsID PickRandomTrackA();
CgsID __stdcall PickRandomTrackAInRegion(int region);
extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)

// CScreenView2A08 is another view of the same object, g_screenMgr.m_s2A08.
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C a front-end screen object

// CIdList::IsEnabled (0x1575A0) on the track list, as an inline copy.
static __forceinline bool TrackListEnabled(CgsID id)
{
    for (int i = 0; i < g_game.trackList.count; i++) {
        if (g_game.trackList.ids[i] == id)
            return g_game.trackList.enabled[i] != 0;
    }
    return true;
}

// TrackAvailable with CIdList::IsEnabled / Find and FindTrackIndex written out; 0x78DD0 must use this one. The name
// buffer must have 13 bytes, here and in the next function.
static __forceinline bool TrackAvailableInl(CgsID id)
{
    char name[13];                      // 12 characters and the terminator
    CgsIDToString(id, name);
    if (name[3] == 'M')
        return false;
    if (TrackListEnabled(id))
        return false;
    if (IdListIndexOf(&g_game.trackList, id) < 0)
        return false;
    int variant = TrackIndexOf(id);
    return variant == -1 || g_calculatedData.m_trackOpen[variant];
}

// TrackIdRegion (assets/trackregion.h) with a 13-byte name buffer.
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

// The track filter both loops of 0x78DD0 share: skip names with an 'M' in the fourth character, tracks
// that are enabled already or not in the list, and variants that are not open.
static __forceinline bool TrackAvailable(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    if (name[3] == 'M')
        return false;
    if (g_game.trackList.IsEnabled(id))
        return false;
    if (g_game.trackList.Find(id) < 0)
        return false;
    int t = FindTrackIndex(id);
    return t == -1 || g_calculatedData.m_trackOpen[t];
}
CgsID PickRandomTrackA();
CgsID __stdcall PickRandomTrackAInRegion(int region);

// FUNCTION: 0x00078dd0 ?Prepare@CScreenView2A08@@QAE_NH@Z
// Sets the screen up; `value` is the mode: lists the unlocked crash events, the regions (US, EU, AS) that have a track to
// offer and the tracks of the chosen region, then builds the menu for the mode. "Random" (text 0x2CB) is the first
// entry of each list. Each of the two track loops must have its own counter.
bool CScreenView2A08::Prepare(int value)
{
    char *p = (char *)this;
#define F(T, off) (*(T *)(p + (off)))
    F(int, 0x20) = value;
    if (g_feFade.m_screen == g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    F(short, 0xC8) = 0;
    F(short, 0xCA) = 4;
    if (F(int, 0x6C0) > 4)
        F(int, 0x6C0) = 4;
    F(int, 0x518) = 0x2CB;
    F(CgsID, 0x1E8) = PickRandomCrashEvent();
    F(int, 0x6B0) = 1;
    int i = 0;
    do {        // must stay a do-while
        if (!IsLocked(i)) {
            F(CgsID, 0x1E8 + F(int, 0x6B0) * 8) = g_crashEventIds[i];
            int text = i + 0x5AD;
            if (i < 0)
                text = 0x47B;
            F(int, 0x518 + F(int, 0x6B0) * 4) = text;
            F(int, 0x6B0)++;
        }
        i++;
    } while (i < 100);
    if (F(int, 0x6BC) >= F(int, 0x6B0))
        F(int, 0x6BC) = 0;
    F(int, 0xCC) = 3;
    F(int, 0xDC) = 0x2CB;
    F(int, 0xEC) = 1;
    int region;
    for (region = 0; region < 3; region++) {
        for (int t = 0; t < g_game.trackList.count; t++) {
            CgsID id = g_game.trackList.ids[t];
            if (!TrackAvailableInl(id))
                continue;
            if (TrackIdRegion13(id) == region) {
                F(int, 0xCC + F(int, 0xEC) * 4) = region;
                int text;
                switch (region) {
                case 0:  text = 0x2CC; break;
                case 1:  text = 0x2CD; break;
                case 2:  text = 0x2CE; break;
                default: text = 0;     break;
                }
                F(int, 0xDC + F(int, 0xEC) * 4) = text;
                F(int, 0xEC)++;
                break;
            }
        }
    }
    if (F(int, 0x6B4) >= F(int, 0xEC))
        F(int, 0x6B4) = 0;
    F(int, 0x190) = 0x2CB;
    if (F(int, 0x6B4) == 0) {
        F(CgsID, 0xF0) = PickRandomTrackA();
        F(int, 0x1E0) = 1;
    } else {
        region = F(int, 0xCC + F(int, 0x6B4) * 4);
        F(CgsID, 0xF0) = PickRandomTrackAInRegion(region);
        F(int, 0x1E0) = 1;
        for (int t = 0; t < g_game.trackList.count; t++) {
            CgsID id = g_game.trackList.ids[t];
            if (!TrackAvailableInl(id))
                continue;
            if (TrackIdRegion13(id) == region) {
                F(CgsID, 0xF0 + F(int, 0x1E0) * 8) = id;
                int v = -1;
                for (int j = 0; j < kNumTrackVariants; j++) {
                    if (g_trackVariants[j] == id) {
                        v = j;
                        break;
                    }
                }
                F(int, 0x190 + F(int, 0x1E0) * 4) = v > -1 ? g_optionTextIds[v] : 0x4E9;
                F(int, 0x1E0)++;
            }
        }
    }
    if (F(int, 0x6B8) >= F(int, 0x1E0))
        F(int, 0x6B8) = 0;
    CB3MultiplayerGameOptionsPage *screen = (CB3MultiplayerGameOptionsPage *)this;
    switch (F(int, 0x20)) {
    case 2:
    case 3:
        screen->ShowMenuOneCol(0);
        break;
    default:
        screen->ShowMenuThreeCols(0);
        break;
    case 1:
        screen->ShowMenuTwoCols(0);
        break;
    }
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x111, 3);
    g_widgetMgr.m_promptBar.Refresh();
    F(int, 0x6C4) = 0;
    return true;
#undef F
}

// FUNCTION: 0x00079320
// Slot 0: while the screen is idle, run the mode's update (0 and 1 are the two modes).
void CB3MultiplayerGameOptionsPage::Update()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    if (g_feFade.m_phase == 5) {
        switch (m_mode) {
        case 0:
            UpdateMenu();
            break;
        case 1:
            UpdateScroll();
            break;
        }
    }
}

// FUNCTION: 0x00079360 ?UpdateMenu@CB3MultiplayerGameOptionsPage@@
// Mode 0 of the screen: accept picks the highlighted entry (an event list for modes 2
// and 3, a plain list otherwise) and leaves with a sound, back leaves with the back sound, up/down
// move the selection (+0x24 of the +0x26 entries) and left/right call the other handler.
void CB3MultiplayerGameOptionsPage::UpdateMenu()
{
    char *p = (char *)this;
    if (g_game.input.MenuAccept(0)) {
        int mode = *(int *)(p + 0x20);
        if (mode >= 2 && mode <= 3) {
            CgsID *event = (CgsID *)(p + 0x10);
            *event = *(CgsID *)(p + 0x1E8 + *(int *)(p + 0x6BC) * 8);
            *(CgsID *)(p + 0x08) = GetEventTrack(*event);
            *(int *)(p + 0x18) = 0;
        } else {
            int sel = *(int *)(p + 0x6B8);
            *(CgsID *)(p + 0x08) = *(CgsID *)(p + 0xF0 + sel * 8);
            *(CgsID *)(p + 0x10) = 0;
            *(int *)(p + 0x18) = *(int *)(p + 0x6C0);
        }
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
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
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    unsigned short *selected = (unsigned short *)(p + 0x24);
    unsigned short *count = (unsigned short *)(p + 0x26);
    if (g_game.input.MenuUp(0) && *selected != 0) {
        (*selected)--;
        g_sfx.PlayVertical();
        return;
    }
    if (g_game.input.MenuDown(0) && (int)*selected + 1 < (int)*count) {
        (*selected)++;
        g_sfx.PlayVertical();
        return;
    }
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        UpdateScroll();
}

extern const float krItemTextCentreX[9];  // 0x00572104 the scale per item type

// COption::InitChoice / InitRange as the game inlines them into the menu builders below.
static __forceinline void InitChoiceInl(COption *o, const unsigned short *label, const void *choices, char count, char b, int c)
{
    o->label = label;
    o->m_choices = choices;
    o->count = count;
    o->kind = OPTION_CHOICE;
    o->m_disabled = b;
    o->m_choiceDisabled = c;
    o->m_04 = 0;
}

static __forceinline void InitRangeInl(COption *o, const COptionRange *range, const unsigned short *label, char b, int c)
{
    o->label = label;
    o->m_choices = range;
    o->count = range->max - range->min;
    o->kind = OPTION_RANGE;
    o->m_disabled = b;
    o->m_choiceDisabled = c;
    o->m_04 = 0;
}

static const int kVariantMode0[3]  = { 0, 1, 3 };       // 0x3900E0
static const int kVariantMode1[2]  = { 0, 1 };          // 0x3900EC
static const int kVariantMode23[1] = { 2 };             // 0x3900F4

template <class T> static inline T &At79590(void *base, int offset) { return *(T *)((char *)base + offset); }

// FUNCTION: 0x00079590 ?UpdateScroll@CB3MultiplayerGameOptionsPage@@
// Left/right on the selected row of the event-setup screen: changes the
// row's value (wrapping), refreshes its item and, for the region row, rebuilds the track list.
// The `profile` local must come before `region`.
void CB3MultiplayerGameOptionsPage::UpdateScroll()
{
    CONV_STACK_THIS();
    void *p = this;
    int mode = At79590<int>(p, 0x20);
    int *cur;
    int hi;
    int lo;
    int variant;
    switch (mode) {
    case 2:
    case 3:
        variant = kVariantMode23[At79590<unsigned short>(p, 0x24)];
        break;
    default:
        variant = kVariantMode0[At79590<unsigned short>(p, 0x24)];
        break;
    case 1:
        variant = kVariantMode1[At79590<unsigned short>(p, 0x24)];
        break;
    }

    switch (variant) {
    default:
        hi = At79590<int>(p, 0xEC);
        cur = &At79590<int>(p, 0x6B4);
        lo = 0;
        break;
    case 3:
        cur = &At79590<int>(p, 0x6C0);
        lo = At79590<unsigned short>(p, 0xC8);
        hi = At79590<unsigned short>(p, 0xCA) + 1;
        break;
    case 2:
        hi = At79590<int>(p, 0x6B0);
        cur = &At79590<int>(p, 0x6BC);
        lo = 0;
        break;
    case 1:
        hi = At79590<int>(p, 0x1E0);
        cur = &At79590<int>(p, 0x6B8);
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

    int row = At79590<unsigned short>(p, 0x24);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[row].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(row, *cur, krItemTextCentreX[type]);
    if (variant != 0)
        return;

    if (At79590<int>(p, 0x6B4) == 0) {
        At79590<CgsID>(p, 0xF0) = PickRandomTrackA();
        At79590<int>(p, 0x1E0) = 1;
    } else {
        SProfileRecord *profile = g_profile;
        int region = At79590<int>(p, 0xCC + At79590<int>(p, 0x6B4) * 4);
        At79590<CgsID>(p, 0xF0) = PickRandomTrackAInRegion(region);
        At79590<int>(p, 0x1E0) = 1;
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            char name[CGSID_MAX_CHARS + 1];
            CgsIDToString(id, name);
            if (name[3] == 'M')
                continue;
            if (g_game.trackList.IsEnabled(id))
                continue;
            if (!profile->IsTrackOpen(id))
                continue;
            if (g_game.trackList.GetRegion(id) != region)
                continue;
            At79590<CgsID>(p, 0xF0 + At79590<int>(p, 0x1E0) * 8) = id;
            int index = FindTrackIndex(id);
            At79590<int>(p, 0x190 + At79590<int>(p, 0x1E0) * 4) = index > -1 ? g_optionTextIds[index] : 0x4E9;
            At79590<int>(p, 0x1E0)++;
        }
    }
    At79590<int>(p, 0x6B8) = 0;
    mode = At79590<int>(p, 0x20);
    if (mode >= 0 && mode <= 1) {
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(1, At79590<int>(p, 0x1E0) > 1);
        type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(1, At79590<int>(p, 0x6B8), krItemTextCentreX[type]);
    }
}

// FUNCTION: 0x00079880
// The second option must get a whole InitChoiceInl in each arm, although only m_disabled differs.
// Sets the three-column options menu up (header, three options) and applies the three items' values.
void CB3MultiplayerGameOptionsPage::ShowMenuThreeCols(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x14A]);
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 3;
    InitChoiceInl((COption *)(p + 0x28), g_textBank->strings[685], p + 0xdc, (char)p[0xec], 0, 0);
    COption *o2 = (COption *)(p + 0x3c);
    int style2 = *(int *)(p + 0x1e0);
    if (style2 > 1)
        InitChoiceInl(o2, g_textBank->strings[698], p + 0x190, (char)style2, 0, 0);
    else
        InitChoiceInl(o2, g_textBank->strings[698], p + 0x190, (char)style2, 1, 0);
    InitRangeInl((COption *)(p + 0x50), (const COptionRange *)(p + 0xc8), g_textBank->strings[0x2B3], 0, 0);
    g_widgetMgr.m_vOptionsSelect.OpenList(header, g_k398CC0,(const SMenuBody *)(p + 0x28));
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

// FUNCTION: 0x00079a00
// The two-column variant of ShowMenuThreeCols (no third option, two items).
void CB3MultiplayerGameOptionsPage::ShowMenuTwoCols(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x14B]);
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 2;
    InitChoiceInl((COption *)(p + 0x28), g_textBank->strings[685], p + 0xdc, (char)p[0xec], 0, 0);
    COption *o2 = (COption *)(p + 0x3c);
    int style2 = *(int *)(p + 0x1e0);
    if (style2 > 1)
        InitChoiceInl(o2, g_textBank->strings[698], p + 0x190, (char)style2, 0, 0);
    else
        InitChoiceInl(o2, g_textBank->strings[698], p + 0x190, (char)style2, 1, 0);
    g_widgetMgr.m_vOptionsSelect.OpenList(header, g_k398CC0,(const SMenuBody *)(p + 0x28));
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

// FUNCTION: 0x00079b20
// The one-column variant of ShowMenuThreeCols for modes 2 and 3 (header text 0x14D, or 0x14E in mode 3):
// a single choice option, one item. Caller 0x78DD0 passes count 0.
void CB3MultiplayerGameOptionsPage::ShowMenuOneCol(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    switch (*(int *)(p + 0x20)) {
    case 2:
        goto plain;
    case 3:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x14E]);
        break;
    default:
    plain:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x14D]);
        break;
    }
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 1;
    InitChoiceInl((COption *)(p + 0x28), g_textBank->strings[0x2BB], p + 0x518, p[0x6b0], 0, 0);
    g_widgetMgr.m_vOptionsSelect.OpenList(header, g_k398CC0,(const SMenuBody *)(p + 0x28));
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6bc);
        g_widgetMgr.m_vOptionsSelect.SetItem(0, on, krItemTextCentreX[type]);
    }
}

// FUNCTION: 0x00079bf0
// Picks a random track id among the listed tracks that are not enabled yet but are in the list and
// open in the profile (names with an 'M' in the fourth character are skipped). Callers 0x790B8, 0x796E1.
CgsID PickRandomTrackA()
{
    CgsID id;
    int count = 0;
    int i;
    char nameA[16];
    char nameB[16];
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        CgsIDToString(id, nameA);
        if (nameA[3] == 'M')
            continue;
        if (g_game.trackList.IsEnabled(id))
            continue;
        if (g_game.trackList.Find(id) < 0)
            continue;
        int t = FindTrackIndex(id);
        if (t == -1 || g_calculatedData.m_trackOpen[t])
            count++;
    }
    int pick = g_feRandom.Int() % count;
    count = 0;      // must be the same variable again
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        CgsIDToString(id, nameB);
        if (nameB[3] == 'M')
            continue;
        if (g_game.trackList.IsEnabled(id))
            continue;
        int f = -1;
        for (int j = 0; j < g_game.trackList.count; j++) {
            if (g_game.trackList.ids[j] == id) {
                f = j;
                break;
            }
        }
        if (f < 0)
            continue;
        int t = -1;
        for (int j = 0; j < kNumTrackVariants; j++) {
            if (g_trackVariants[j] == id) {
                t = j;
                break;
            }
        }
        if (t == -1 || g_calculatedData.m_trackOpen[t]) {
            if (pick == count)
                break;
            count++;
        }
    }
    return id;
}

// FUNCTION: 0x00079db0
// Same as PickRandomTrackA but only counts/picks tracks of the given region.
// Callers 0x790E4, 0x79732.
CgsID __stdcall PickRandomTrackAInRegion(int region)
{
    CgsID id;
    int count = 0;
    int i;
    char nameA[16];
    char nameB[16];
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        if (TrackIdRegion(id) == region) {
            CgsIDToString(id, nameA);
            if (nameA[3] == 'M')
                continue;
            if (g_game.trackList.IsEnabled(id))
                continue;
            if (g_game.trackList.Find(id) < 0)
                continue;
            int t = FindTrackIndex(id);
            if (t == -1 || g_calculatedData.m_trackOpen[t])
                count++;
        }
    }
    int pick = g_feRandom.Int() % count;
    count = 0;      // must be the same variable again
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        if (TrackIdRegion(id) == region) {
            CgsIDToString(id, nameB);
            if (nameB[3] == 'M')
                continue;
            if (g_game.trackList.IsEnabled(id))
                continue;
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
                    f = j;
                    break;
                }
            }
            if (f < 0)
                continue;
            int t = -1;
            for (int j = 0; j < kNumTrackVariants; j++) {
                if (g_trackVariants[j] == id) {
                    t = j;
                    break;
                }
            }
            if (t == -1 || g_calculatedData.m_trackOpen[t]) {
                if (pick == count)
                    break;
                count++;
            }
        }
    }
    return id;
}

// FUNCTION: 0x00079ff0
// Empties a menu screen's item list (every id set to the placeholder text 0x128).
void CMenuScreen::Reset()
{
    m_cursor = 0;
    m_count = 0;
    m_titleId = 0x128;
    for (int i = 0; i < 10; i++) {
        m_textIds[i] = 0x128;
        m_alwaysEnabled[i] = true;
        m_multiOnly[i] = false;
    }
    m_singlePad = false;
}
