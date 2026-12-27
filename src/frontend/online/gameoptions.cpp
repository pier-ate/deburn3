// The online game's options screen: race type, region, track (or event), number of players and the allowed car
// categories. The host sets a game up with it; the same screen is opened to search for games.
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
#include "frontend/online/gameoptions.h"
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "game/savegame.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "assets/vehicledb.h"
#include "net/fesprites.h"
#include "frontend/online/terms.h"
#include "frontend/online/lobbyflow.h"
#include "frontend/online/boardinput.h"
#include "camera/tracktables.h"
#include "frontend/textpanel.h"
#include "assets/trackregion.h"         // TrackIdRegion
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
extern const int g_raceTypeTextIds[5] = { 709, 712, 714, 710, 713 }; // 0x00393758
extern const int g_categoryTextIds[9] = { 959, 958, 350, 351, 352, 353, 354, 355, 356 }; // 0x0039376C
const float krHelpTextHeight = 26.0f;

const CVec2 kHelpPosition(320.0f, 352.0f);                              // 0x004052F0
const CVec2 kHelpPivot(0.5f, 0.5f);                                     // 0x004052F8
const CVec2 kHelpPanelAnchor(64.0f, 304.0f);                            // 0x00405300
const CVec2 kHelpPanelSize(512.0f, 96.0f);                              // 0x00405308

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants256(float r) { return r * krPopupWidth; }

// FUNCTION: 0x00099510 ?BuildOptionList@CB3OnlineGameOptionsPage@@
// Builds the list of selectable categories: two fixed entries, then every vehicle category (2-8)
// that has at least one unlocked vehicle (category 8 is hidden in modes 0 and 1).
void CB3OnlineGameOptionsPage::BuildOptionList()
{
    m_count = 0;
    m_textIds[m_count] = 0x3bf;
    m_optionIds[m_count] = 0;
    m_count++;
    m_textIds[m_count] = 0x3be;
    m_optionIds[m_count] = 1;
    m_count++;
    int cat = 0;
    do {
        int id = cat + 2;
        if (cat != 7) {
            int i = 0;
            do {
                if (g_vehicleCategory[i] == cat && g_calculatedData.m_carUnlocked[i]) goto add;
                i++;
            } while (i < ONL_NUM_VEHICLE_CLASSES);
            continue;
        }
    add:
        int mode = m_mode;
        if (id != 8 || (mode != 0 && mode != 1)) {
            m_textIds[m_count] = g_categoryTextIds[id];
            m_optionIds[m_count] = id;
            m_count++;
        }
    } while (++cat < 7);
}
extern const float krItemTextCentreX[9];  // 0x00572104 the scale per item type

// Screen fields the open routine pokes (beyond the named ones in the class).
#define ONL_FLD(T, base, off) (*(T *)((char *)(base) + (off)))
// The lobby game record's fields as the open routine reads them.
#define ONL_GAME(T, game, off) (*(T *)((char *)(game) + (off)))

// The lobby game's track id: low dword at +0xC, high dword at +0x20.
static __forceinline CgsID OnlGameTrack(void *game)
{
    union { struct { unsigned lo, hi; } p; CgsID id; } u;
    u.p.lo = ONL_GAME(unsigned, game, 0xC);
    u.p.hi = ONL_GAME(unsigned, game, 0x20);
    return u.id;
}

// The lobby game's vehicle id: low dword at +0x24, high dword at +0x28.
static __forceinline CgsID OnlGameVehicle(void *game)
{
    union { struct { unsigned lo, hi; } p; CgsID id; } u;
    u.p.lo = ONL_GAME(unsigned, game, 0x24);
    u.p.hi = ONL_GAME(unsigned, game, 0x28);
    return u.id;
}

// The tail shared by the first-open paths: the picked track against the unlocked list, then the pick bar item.
static __forceinline void OpenScreenPickTail(CB3OnlineGameOptionsPage *screen)
{
    if (g_game.trackList.IsEnabled(*(CgsID *)&screen->m_pairs[screen->m_trackChoice])) {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(3, 1, krItemTextCentreX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(3, false);
    } else {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(3, screen->m_numLaps, krItemTextCentreX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(3, true);
    }
}
CgsID PickRandomTrackB();
CgsID __stdcall PickRandomTrackInRegion(int region);
void __stdcall SelectOnlineTrack(CB3OnlineGameOptionsPage *screen, CgsID id);

// FUNCTION: 0x000995f0 ?OpenOnlineGameOptions@@YG_NPAX0_N@Z
// Opens the options screen for the lobby game record `request`, whose earlier choices are selected again. `flag`
// picks one of two captions and starts from random choices instead. Returns true.
bool __stdcall OpenOnlineGameOptions(void *request, void *screenArg, bool flag)
{
    CB3OnlineGameOptionsPage *screen = (CB3OnlineGameOptionsPage *)screenArg;
    // SetCurrentScreen (frontend/screenmgr.h) written out: the title buffer is taken between its two halves. The four
    // stores must go through references.
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    unsigned short *title = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 3;
    void *&current = *(void **)&g_feFade.m_screen;
    bool &flag27F = g_feFade.m_startFlag;
    float &timer = g_feFade.m_timer;
    int &phase = g_feFade.m_phase;
    current = screen;
    flag27F = false;
    timer = 0.0f;
    phase = 2;
    ONL_FLD(unsigned short *, screen, 0xEC) = title;
    if (flag) {
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x417]);
        ONL_FLD(int, screen, 0xF8) = 0x2C4;
    } else {
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x8F]);
        ONL_FLD(int, screen, 0xF8) = 0x2AC;
    }
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x111, 3);
    g_widgetMgr.m_promptBar.Refresh();
    ONL_FLD(void *, screen, 0xF0) = request;
    screen->m_state = 0;
    screen->m_mode = ONL_GAME(int, request, 0x14);
    screen->m_numLaps = ONL_GAME(unsigned char, request, 0x1F);
    screen->m_infiniteBoost = ONL_GAME(char, request, 0x1A) == 1;
    screen->m_region = 0;
    screen->m_trackChoice = 0;
    ONL_FLD(int, screen, 0x1C0) = 0x2CB;
    *(CgsID *)&screen->m_pairs[0] = PickRandomTrackB();
    ONL_FLD(int, screen, 0x210) = 1;
    ONL_FLD(short, screen, 0x94) = 1;
    ONL_FLD(short, screen, 0x96) = 6;
    ONL_FLD(bool, screen, 0x98) = ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) > 6;
    ONL_FLD(bool, screen, 0x99) = ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) > 6;
    ONL_FLD(bool, screen, 0x9A) = ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) != 2;
    ONL_FLD(bool, screen, 0x9B) = ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) != 2;
    ONL_FLD(char, screen, 0x9C) = 0;
    if (ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) > 6)
        screen->m_mode = 4;
    if (ONL_GAME(int, ONL_FLD(void *, screen, 0xF0), 8) != 2) {
        if (screen->m_mode == 2 || screen->m_mode == 3)
            screen->m_mode = 0;
    }
    ONL_FLD(short, screen, 4) = 0;
    ONL_FLD(short, screen, 6) = 5;
    screen->BuildOptionList();
    screen->m_carClass = 0;
    screen->m_otherCarClass = 0;
    for (int i = 0; i < screen->m_count; i++) {
        if (screen->m_optionIds[i] == ONL_GAME(unsigned char, ONL_FLD(void *, screen, 0xF0), 0x1D))
            screen->m_carClass = i;
        if (screen->m_optionIds[i] == ONL_GAME(unsigned char, ONL_FLD(void *, screen, 0xF0), 0x19))
            screen->m_otherCarClass = i;
    }
    switch (screen->m_mode) {
    case 0:
        screen->SetupRaceOptions();
        break;
    case 1:
        screen->SetupRoadRageOptions();
        break;
    case 2:
    case 3:
    case 4:
        screen->SetupCrashOptions();
        break;
    }
    if (flag) {
        screen->m_trackChoice = 0;
        switch (screen->m_mode) {
        case 0:
        case 1:
            *(CgsID *)&screen->m_pairs[0] = PickRandomTrackB();
            OpenScreenPickTail(screen);
            break;
        case 2:
        case 3:
        case 4:
            *(CgsID *)((char *)screen + 0x218) = PickRandomCrashEvent();
            return true;
        }
    } else {
        switch (screen->m_mode) {
        case 0:
        case 1:
            if (screen->m_randomRegion) {
                if (screen->m_randomTrack)
                    *(CgsID *)&screen->m_pairs[0] = PickRandomTrackB();
                else
                    SelectOnlineTrack(screen, OnlGameTrack(ONL_FLD(void *, screen, 0xF0)));
            } else if (screen->m_randomTrack) {
                void *game = ONL_FLD(void *, screen, 0xF0);
                int region = GetTrackRegion(FindTrackIndex(OnlGameTrack(game)));
                CgsID pick;
                pick = PickRandomTrackInRegion(region);
                *(CgsID *)&screen->m_pairs[0] = pick;
                for (int i = 0; i < 4; i++) {
                    if (ONL_FLD(int, screen, 0xFC + i * 4) == g_game.trackList.GetRegion(*(CgsID *)&screen->m_pairs[0])) {
                        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
                        if (type != 0 && type != 6)
                            g_widgetMgr.m_vOptionsSelect.SetItem(1, i, krItemTextCentreX[type]);
                        screen->m_region = i;
                        break;
                    }
                }
                g_widgetMgr.m_vOptionsSelect.SetItemEnabled(1, true);
            } else {
                SelectOnlineTrack(screen, OnlGameTrack(ONL_FLD(void *, screen, 0xF0)));
            }
            OpenScreenPickTail(screen);
            break;
        case 2:
        case 3:
        case 4:
            if (screen->m_randomTrack)
                *(CgsID *)((char *)screen + 0x218) = PickRandomCrashEvent();
            else
                SelectOnlineTrack(screen, OnlGameVehicle(ONL_FLD(void *, screen, 0xF0)));
            break;
        }
    }
    return true;
}

// FUNCTION: 0x00099b20 ?Update@CB3OnlineGameOptionsPage@@
// The screen's update: hands the pad to the input routine for the current race type.
void CB3OnlineGameOptionsPage::Update()
{
    if (g_feFade.m_phase == 5) {
        switch (m_state) {
        case 1:
            if (m_mode == 1 || m_mode == 0)
                ChangeTrackOption();
            else
                ChangeCrashOption();
            break;
        case 0:
            if (m_mode == 1)
                UpdateRoadRageMenu();
            else if (m_mode == 0)
                UpdateRaceMenu();
            else
                UpdateCrashMenu();
            break;
        }
    }
}

// FUNCTION: 0x00099b90 ?UpdateRaceMenu@CB3OnlineGameOptionsPage@@
// Option list input (mode 0): accept stores the choice into the output block and fades out, back
// leaves, up/down move the cursor, left/right change the value (0x9A3A0).
// The accept part is OnlineScreenAccept written out: g_feFade.m_pad must be stored last. Same in 0x9A0D0.
void CB3OnlineGameOptionsPage::UpdateRaceMenu()
{
    if (g_game.input.MenuAccept(0)) {
        int mode = m_mode;
        if (!(m_disabled && mode >= 0 && mode <= m_maxDisabled && m_disabled[mode])) {
            m_randomRegion = m_region == 0;
            m_randomTrack = m_trackChoice == 0;
            m_sink->m_mode = mode;
            COptionPair pr = ((COptionPair *)m_pairs)[m_trackChoice];
            COptionSink *sink = m_sink;
            sink->SetPair(pr.a, pr.b);
            m_sink->OrHi(m_numLaps);
            m_sink->OrMid(m_optionIds[m_carClass]);
            m_sink->OrLang(g_language);
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        OnlineScreenBack(3);
        return;
    }
    int cmode = m_mode;
    if (!(m_disabled && cmode >= 0 && cmode <= m_maxDisabled && m_disabled[cmode])) {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (ItemLocked(m_list.pos))
        return;
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        ChangeTrackOption();
}

// FUNCTION: 0x00099e20 ?UpdateCrashMenu@CB3OnlineGameOptionsPage@@
// Option list input (modes 2-4): like 0x99B90, but the accept stores the picked event and that event's
// track; left/right change the value (0x9A8D0). The locals `ev` and `sink` must stay.
void CB3OnlineGameOptionsPage::UpdateCrashMenu()
{
    if (g_game.input.MenuAccept(0)) {
        int amode = m_mode;
        if (!(m_disabled && amode >= 0 && amode <= m_maxDisabled && m_disabled[amode])) {
            int mode = amode;
            m_randomRegion = false;
            m_randomTrack = m_trackChoice == 0;
            m_sink->m_mode = mode;
            COptionPair ev = ((COptionPair *)((char *)this + 0x218))[m_trackChoice];
            COptionSink *sink = m_sink;
            sink->m_24.a = ev.a;
            sink->m_24.b = ev.b;
            CgsID track = GetEventTrack(*(CgsID *)&((COptionPair *)((char *)this + 0x218))[m_trackChoice]);
            m_sink->SetPair((int)track, (int)(track >> 32));
            m_sink->OrHi(m_numLaps);
            m_sink->OrMid(m_optionIds[m_carClass]);
            m_sink->OrLang(g_language);
            // OnlineScreenAccept written out: the timer must be stored through a pointer.
            float *timer = &g_feFade.m_timer;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_pad = g_game.input.m_b38;
            *timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        OnlineScreenBack(3);
        return;
    }
    int mode = m_mode;
    if (!(m_disabled && mode >= 0 && mode <= m_maxDisabled && m_disabled[mode])) {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (ItemLocked(m_list.pos))
        return;
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        ChangeCrashOption();
}

// FUNCTION: 0x0009a0d0 ?UpdateRoadRageMenu@CB3OnlineGameOptionsPage@@
// Option list input (mode 1): like 0x99B90 with two more selection fields (m_otherCarClass, m_infiniteBoost) in the sink.
void CB3OnlineGameOptionsPage::UpdateRoadRageMenu()
{
    if (g_game.input.MenuAccept(0)) {
        int mode = m_mode;
        if (!(m_disabled && mode >= 0 && mode <= m_maxDisabled && m_disabled[mode])) {
            m_randomRegion = m_region == 0;
            m_randomTrack = m_trackChoice == 0;
            m_sink->m_mode = mode;
            COptionPair pr = ((COptionPair *)m_pairs)[m_trackChoice];
            m_sink->SetPair(pr.a, pr.b);
            m_sink->OrHi(m_numLaps);
            m_sink->OrMid(m_optionIds[m_carClass]);
            m_sink->OrMid18(m_optionIds[m_otherCarClass]);
            m_sink->OrLang(g_language);
            if (m_infiniteBoost == 1) {
                COptionSink *s = m_sink;
                s->b18[2] = 0;
                s->m_18 |= 0x10000;
            } else {
                m_sink->b18[2] = 0;
            }
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        OnlineScreenBack(3);
        return;
    }
    int cmode = m_mode;
    if (!(m_disabled && cmode >= 0 && cmode <= m_maxDisabled && m_disabled[cmode])) {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (ItemLocked(m_list.pos))
        return;
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        ChangeTrackOption();
}

extern const int g_raceTypeTextIds[];         // 0x00393758 (.rdata: text ids of the page-0 options)

extern CVec2 g_gameOptionsPanelPivot;               // 0x004A2F90 (0, 0) the panel pivot

struct SMenuRange                       // a number item's range: its value goes from min to max
{
    char min, step, max;
};

// COption::InitChoice (0x78D50) as the game inlines it into the menu builders.
static __forceinline void InitBodyChoice(SMenuBody *b, const unsigned short *title, void *items, unsigned char style, unsigned char disabled, int choices)
{
    b->title = title;
    b->items = items;
    b->style = style;
    b->kind = 4;
    b->m_disabled = disabled;
    b->m_choiceDisabled = choices;
    b->m_04 = 0;
}

// COption::InitRange (0x78D90) inlined: a range entry over min..max.
static __forceinline void InitBodyRange(SMenuBody *b, const SMenuRange *range, const unsigned short *title, unsigned char disabled, int choices)
{
    b->title = title;
    b->items = (void *)range;
    b->style = (unsigned char)(range->max - range->min);
    b->kind = 5;
    b->m_disabled = disabled;
    b->m_choiceDisabled = choices;
    b->m_04 = 0;
}

// Whether choice `mode` of a menu body is flagged disabled.
static __forceinline char BodyDisabled(const SMenuBody *b, int mode)
{
    if (b->m_choiceDisabled && mode >= 0 && mode <= b->style)
        return ((const char *)b->m_choiceDisabled)[mode];
    return 0;
}

// The same test with the table (and below also the mode) in locals. SetupRoadRageOptions needs all three forms.
static __forceinline char BodyDisabledT(const SMenuBody *b, int mode)
{
    const char *table = (const char *)b->m_choiceDisabled;
    if (table && mode >= 0 && mode <= b->style)
        return table[mode];
    return 0;
}

static __forceinline char BodyDisabledTM(const SMenuBody *b, int mode)
{
    const char *table = (const char *)b->m_choiceDisabled;
    int m = mode;
    if (table && m >= 0 && m <= b->style)
        return table[m];
    return 0;
}

// InitBodyChoice with an int count.
static __forceinline void InitBodyChoiceN(SMenuBody *b, const unsigned short *title, void *items, int count, unsigned char disabled, int choices)
{
    b->title = title;
    b->items = items;
    b->style = count;
    b->kind = 4;
    b->m_disabled = disabled;
    b->m_choiceDisabled = choices;
    b->m_04 = 0;
}

// An on/off entry (kind 6).
static __forceinline void InitBodyToggle(SMenuBody *b, const unsigned short *title, unsigned char disabled, int choices)
{
    b->title = title;
    b->items = 0;
    b->style = 0;
    b->kind = 6;
    b->m_disabled = disabled;
    b->m_choiceDisabled = choices;
    b->m_04 = 0;
}

// A text entry (kind 1): one line of text instead of a choice.
static __forceinline void InitBodyText(SMenuBody *b, const unsigned short *title, const unsigned short *text, unsigned char disabled, int choices)
{
    b->title = title;
    b->items = (void *)text;
    b->style = 1;
    b->kind = 1;
    b->m_disabled = disabled;
    b->m_choiceDisabled = choices;
    b->m_04 = 0;
}

// SProfileRecord::IsTrackOpen (0x1BCC0) inlined: an unknown track counts as open.
static __forceinline bool TrackIsOpen(CgsID id)
{
    int t = TrackIndexOf(id);
    if (t == -1)
        return true;
    return g_calculatedData.m_trackOpen[t];
}

extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)

// These two statements must stand in helpers of their own: written straight into ChangeTrackOption / ChangeCrashOption they change
// the code of functions called further down.
static __forceinline void OptionsSfx141440() { g_sfx.PlaySelect(); }
static __forceinline void PanelTextBoxOffset() { g_feTextBoxParams.offset = CVec2(0.0f, 0.0f); }

extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)
CgsID PickRandomTrackB();
CgsID __stdcall PickRandomTrackInRegion(int region);

// FUNCTION: 0x0009a3a0 ?ChangeTrackOption@CB3OnlineGameOptionsPage@@
// Left/right on one option of the track page (the row picked by m_list.pos, seven of them): steps the
// value with wrap-around, redraws the item and, on the first two rows, rebuilds the dependent track
// list. For a race type that cannot be chosen it shows the text box saying so and takes the select hint away.
// The `profile` local must come before `region`.
void CB3OnlineGameOptionsPage::ChangeTrackOption()
{
    int *sel;
    int hi;
    int lo;
    switch (m_list.pos) {
    case 0:
        sel = &m_mode;
        hi = 5;
        lo = 0;
        break;
    case 1:
        hi = *(int *)((char *)this + 0x11c);
        sel = &m_region;
        lo = 0;
        break;
    case 2:
        hi = *(int *)((char *)this + 0x210);
        sel = &m_trackChoice;
        lo = 0;
        break;
    case 3:
        lo = *(unsigned short *)((char *)this + 0x94);
        hi = *(unsigned short *)((char *)this + 0x96);
        sel = &m_numLaps;
        hi++;
        break;
    case 4:
        hi = m_count;
        sel = &m_carClass;
        lo = 0;
        break;
    case 5:
        hi = m_count;
        sel = &m_otherCarClass;
        lo = 0;
        break;
    case 6:
        sel = &m_infiniteBoost;
        hi = 2;
        lo = 0;
        break;
    default:
        return;
    }
    int old = *sel;
    if (g_game.input.MenuLeft(0)) {
        if (--*sel < lo)
            *sel = hi - 1;
    } else if (g_game.input.MenuRight(0)) {
        if (++*sel >= hi)
            *sel = lo;
    }
    if (*sel == old)
        return;
    if (m_list.pos != 0) {
        m_state = 0;
        OptionsSfx141440();
        if (m_list.pos == 6) {
            // SetSeparatorOn (0xF0CF0) expanded: only a separator item (type 6) takes the value.
            if (m_infiniteBoost == 1) {
                if (g_widgetMgr.m_vOptionsSelect.Items()[6].type == 6)
                    g_widgetMgr.m_vOptionsSelect.SetItem(6, 0, krItemTextCentreX[6]);
            } else {
                if (g_widgetMgr.m_vOptionsSelect.Items()[6].type == 6)
                    g_widgetMgr.m_vOptionsSelect.SetItem(6, 1, krItemTextCentreX[6]);
            }
        } else {
            g_widgetMgr.m_vOptionsSelect.SetItemOn(m_list.pos, *sel);
        }
    }
    if (m_list.pos == 0) {
        unsigned char page = *((unsigned char *)this + 0x700);
        m_state = 0;
        if (page != 0 && page != 1) {
            m_region = 0;
            m_trackChoice = 0;
            CgsID pick = PickRandomTrackB();
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
        }
        OptionsSfx141440();
        g_widgetMgr.m_vOptionsSelect.SetItemOn(m_list.pos, *sel);
        if (g_widgetMgr.m_text.m_active)
            g_widgetMgr.m_text.Release();
        switch (*sel) {
        case 0:
            SetupRaceOptions();
            break;
        case 1:
            SetupRoadRageOptions();
            break;
        case 2:
        case 3:
        case 4:
            SetupCrashOptions();
            break;
        }
    } else if (m_list.pos == 2) {
        goto rebuild;
    } else if (m_list.pos == 1) {
        m_trackChoice = 0;
        if (m_region == 0) {
            CgsID pick = PickRandomTrackB();
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
        } else {
            SProfileRecord *profile = g_profile;
            int region = *(int *)((char *)this + 0xfc + m_region * 4);
            CgsID pick = PickRandomTrackInRegion(region);
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
            for (int i = 0; i < g_game.trackList.count; i++) {
                CgsID id = g_game.trackList.ids[i];
                if (profile->IsTrackOpen(id) && g_game.trackList.GetRegion(id) == region) {
                    *(CgsID *)&m_pairs[*(int *)((char *)this + 0x210)] = id;
                    int t = FindTrackIndex(id);
                    int text = t > -1 ? g_optionTextIds[t] : 0x4e9;
                    *(int *)((char *)this + 0x1c0 + *(int *)((char *)this + 0x210) * 4) = text;
                    (*(int *)((char *)this + 0x210))++;
                }
            }
        }
    rebuild:
        switch (m_mode) {
        case 0:
            SetupRaceOptions();
            break;
        case 1:
            SetupRoadRageOptions();
            break;
        }
    }
    if (m_list.pos != 0)
        return;
    if (g_widgetMgr.m_text.m_active)
        g_widgetMgr.m_text.Release();
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (BodyDisabled((const SMenuBody *)((char *)this + 8), *sel)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) & ~0x10ULL;        w.SetPrompts(flags, 3);
        int textId = (*sel == 0 || *sel == 1) ? 0x2d0 : 0x2cf;
        // ShowTextPanel (frontend/textpanel.h) written out, as the compiler would not inline it here. The texture id
        // must be read twice: `root` for the panel, `texture` for the text.
        const unsigned short *text = g_textBank->strings[textId];
        float height = kHelpPanelSize.x - 16.0f;
        int root = g_feFade.m_texDict.m_textureId;
        {
            g_widgetMgr.m_text.m_active = true;
            g_widgetMgr.m_text.m_0B = false;
            int texture = g_feFade.m_texDict.m_textureId;
            PanelTextBoxOffset();
            g_feTextBoxParams.scale = 1.0f;
            g_feTextBoxParams.font = g_graphicsManager.m_font;
            g_feTextBoxParams.size = krHelpTextHeight;
            g_feTextBoxParams.a = -1;
            g_feTextBoxParams.b = -1;
            g_widgetMgr.m_text.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_text.m_layer + 1);
            g_widgetMgr.m_text.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(height, &kHelpPosition, &kHelpPivot, &g_feFade,
                                                                        text, &g_feTextBoxParams, 3, 0);
            g_widgetMgr.m_text.Raw<void *>(0x34) = 0;
        }
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, g_widgetMgr.m_text.m_layer);
        g_widgetMgr.m_text.Raw<void *>(0x34) = panel;
        panel->SetupPanelEx(&kHelpPanelAnchor, &g_gameOptionsPanelPivot, &kHelpPanelSize, 0x11b, 0);
        return;
    }
    unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) | 0x10;    w.SetPrompts(flags, 3);
}
CgsID PickRandomTrackB();

// FUNCTION: 0x0009a8d0 ?ChangeCrashOption@CB3OnlineGameOptionsPage@@
// Left/right on one option of the event page (modes 2-4, four rows): as ChangeTrackOption, but on the second row the
// value 0 ("random") rolls a new random event.
void CB3OnlineGameOptionsPage::ChangeCrashOption()
{
    int *sel;
    int hi;
    int lo;
    switch (m_list.pos) {
    case 0:
        sel = &m_mode;
        hi = 5;
        lo = 0;
        break;
    case 1:
        hi = *(int *)((char *)this + 0x6e0);
        sel = &m_trackChoice;
        lo = 0;
        break;
    case 2:
        sel = &m_numLaps;
        lo = *(unsigned short *)((char *)this + 0x94);
        hi = *(unsigned short *)((char *)this + 0x96);
        hi++;
        break;
    case 3:
        hi = m_count;
        sel = &m_carClass;
        lo = 0;
        break;
    default:
        return;
    }
    int old = *sel;
    if (g_game.input.MenuLeft(0)) {
        if (--*sel < lo)
            *sel = hi - 1;
    } else if (g_game.input.MenuRight(0)) {
        if (++*sel >= hi)
            *sel = lo;
    }
    if (*sel == old)
        return;
    if (m_list.pos != 0) {
        m_state = 0;
        OptionsSfx141440();
        g_widgetMgr.m_vOptionsSelect.SetItemOn(m_list.pos, *sel);
    }
    if (m_list.pos == 0) {
        unsigned char page = *((unsigned char *)this + 0x700);
        m_state = 0;
        if (page == 0 || page == 1) {
            m_region = 0;
            m_trackChoice = 0;
            CgsID pick = PickRandomTrackB();
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
        }
        OptionsSfx141440();
        g_widgetMgr.m_vOptionsSelect.SetItemOn(m_list.pos, *sel);
        if (g_widgetMgr.m_text.m_active)
            g_widgetMgr.m_text.Release();
        switch (*sel) {
        case 0:
            SetupRaceOptions();
            break;
        case 1:
            SetupRoadRageOptions();
            break;
        case 2:
        case 3:
        case 4:
            SetupCrashOptions();
            break;
        }
    } else if (m_list.pos == 1 && *sel == 0) {
        CgsID pick = PickRandomCrashEvent();
        ((COptionPair *)((char *)this + 0x218))->a = (int)pick;
        ((COptionPair *)((char *)this + 0x218))->b = (int)(pick >> 32);
    }
    if (m_list.pos != 0)
        return;
    if (g_widgetMgr.m_text.m_active)
        g_widgetMgr.m_text.Release();
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (BodyDisabled((const SMenuBody *)((char *)this + 8), *sel)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) & ~0x10ULL;        w.SetPrompts(flags, 3);
        int textId = (*sel == 0 || *sel == 1) ? 0x2d0 : 0x2cf;
        // ShowTextPanel written out, as in ChangeTrackOption.
        const unsigned short *text = g_textBank->strings[textId];
        float height = kHelpPanelSize.x - 16.0f;
        int root = g_feFade.m_texDict.m_textureId;
        {
            g_widgetMgr.m_text.m_active = true;
            g_widgetMgr.m_text.m_0B = false;
            int texture = g_feFade.m_texDict.m_textureId;
            PanelTextBoxOffset();
            g_feTextBoxParams.scale = 1.0f;
            g_feTextBoxParams.font = g_graphicsManager.m_font;
            g_feTextBoxParams.size = krHelpTextHeight;
            g_feTextBoxParams.a = -1;
            g_feTextBoxParams.b = -1;
            g_widgetMgr.m_text.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_text.m_layer + 1);
            g_widgetMgr.m_text.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(height, &kHelpPosition, &kHelpPivot, &g_feFade,
                                                                        text, &g_feTextBoxParams, 3, 0);
            g_widgetMgr.m_text.Raw<void *>(0x34) = 0;
        }
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, g_widgetMgr.m_text.m_layer);
        g_widgetMgr.m_text.Raw<void *>(0x34) = panel;
        panel->SetupPanelEx(&kHelpPanelAnchor, &g_gameOptionsPanelPivot, &kHelpPanelSize, 0x11b, 0);
        return;
    }
    unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) | 0x10;    w.SetPrompts(flags, 3);
}

// FUNCTION: 0x0009ac40
// Picks a random track id among the listed tracks that are in the list and open in the profile
// (the same selection as PickRandomTrackA 0x79BF0, without the enabled/name filters).
CgsID PickRandomTrackB()
{
    CgsID id;
    int count = 0;
    int i;
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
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
        if (t == -1 || g_calculatedData.m_trackOpen[t])
            count++;
    }
    int pick = g_feRandom.Int() % count;
    int n = 0;
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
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
            if (pick == n)
                break;
            n++;
        }
    }
    return id;
}

// FUNCTION: 0x0009adb0
// Same as PickRandomTrackB but only counts/picks tracks of the given region.
CgsID __stdcall PickRandomTrackInRegion(int region)
{
    CgsID id;
    int count = 0;
    int i;
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        if (TrackIdRegion(id) == region) {
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
                    f = j;
                    break;
                }
            }
            if (f >= 0) {
                int t = -1;
                for (int j = 0; j < kNumTrackVariants; j++) {
                    if (g_trackVariants[j] == id) {
                        t = j;
                        break;
                    }
                }
                if (t == -1 || g_calculatedData.m_trackOpen[t])
                    count++;
            }
        }
    }
    int pick = g_feRandom.Int() % count;
    int n = 0;
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        if (TrackIdRegion(id) == region) {
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
                    f = j;
                    break;
                }
            }
            if (f >= 0) {
                int t = -1;
                for (int j = 0; j < kNumTrackVariants; j++) {
                    if (g_trackVariants[j] == id) {
                        t = j;
                        break;
                    }
                }
                if (t == -1 || g_calculatedData.m_trackOpen[t]) {
                    if (pick == n)
                        break;
                    n++;
                }
            }
        }
    }
    return id;
}

// FUNCTION: 0x0009afe0 ?SetupRaceOptions@CB3OnlineGameOptionsPage@@
// Rebuilds the five-row option menu of the track page (mode 0): the region list (one entry per region that
// has an open track, at +0xFC / +0x10C, count +0x11C), the header and the five bodies, then redraws the item
// values and sets the hint.
// The row and body 0 must be written through one pointer (`p + 8`) and read through another (`body`), here and in
// the two builders below.
void CB3OnlineGameOptionsPage::SetupRaceOptions()
{
    CONV_STACK_THIS();
    char *p = (char *)this;
    *(int *)(p + 0xfc) = 3;
    *(int *)(p + 0x10c) = 0x2cb;
    *(int *)(p + 0x11c) = 1;
    for (int region = 0; region < 3; region++) {
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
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
                if (TrackIdRegion(id) == region) {
                    *(int *)(p + 0xfc + *(int *)(p + 0x11c) * 4) = region;
                    int text;
                    switch (region) {
                    case 0: text = 0x2cc; break;
                    case 1: text = 0x2cd; break;
                    case 2: text = 0x2ce; break;
                    default: text = 0; break;
                    }
                    *(int *)(p + 0x10c + *(int *)(p + 0x11c) * 4) = text;
                    (*(int *)(p + 0x11c))++;
                    break;
                }
            }
        }
    }
    SMenuHeader *header = (SMenuHeader *)(p + 4);
    unsigned short n = m_list.pos;
    if (n >= 5) {
        header->columns = 5;
        header->count = 4;
    } else {
        header->columns = 5;
        header->count = n;
    }
    SMenuBody *body = (SMenuBody *)(p + 8);
    InitBodyChoice((SMenuBody *)(p + 8), g_textBank->strings[0x2b9], (void *)g_raceTypeTextIds, 5, 0, (int)(p + 0x98));
    InitBodyChoice((SMenuBody *)(p + 0x1c), g_textBank->strings[0x2ad], p + 0x10c, *(int *)(p + 0x11c), BodyDisabled((SMenuBody *)(p + 8), m_mode), 0);
    if (*(int *)(p + 0x210) > 1)
        InitBodyChoice((SMenuBody *)(p + 0x30), g_textBank->strings[0x2ba], p + 0x1c0, *(int *)(p + 0x210), BodyDisabled(body, m_mode), 0);
    else
        InitBodyChoice((SMenuBody *)(p + 0x30), g_textBank->strings[0x2ba], p + 0x1c0, *(int *)(p + 0x210), 1, 0);
    InitBodyRange((SMenuBody *)(p + 0x44), (const SMenuRange *)(p + 0x94), g_textBank->strings[0x2bc], BodyDisabled(body, m_mode), 0);
    BuildOptionList();
    InitBodyChoiceN((SMenuBody *)(p + 0x58), g_textBank->strings[0x2be], p + 0xa0, m_count, BodyDisabled(body, m_mode), 0);
    if (g_widgetMgr.m_vOptionsSelect.m_active)
        g_widgetMgr.m_vOptionsSelect.Release();
    g_widgetMgr.m_vOptionsSelect.OpenList(header, 240.0f, body);
    if (m_carClass >= m_count)
        m_carClass = 0;
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_mode, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, m_region, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[2].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(2, m_trackChoice, krItemTextCentreX[type]);
    if (g_game.trackList.IsEnabled(*(CgsID *)&m_pairs[m_trackChoice])) {
        type = g_widgetMgr.m_vOptionsSelect.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(3, 1, krItemTextCentreX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(3, false);
    } else {
        type = g_widgetMgr.m_vOptionsSelect.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(3, m_numLaps, krItemTextCentreX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(3, !BodyDisabled(body, m_mode));
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[4].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(4, m_carClass, krItemTextCentreX[type]);
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags & ~0x10ULL, 3);
    } else {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags | 0x10, 3);
    }
}

// FUNCTION: 0x0009b530 ?SetupRoadRageOptions@CB3OnlineGameOptionsPage@@
// Rebuilds the seven-row option menu of the track page (mode 1; region list as in 0x9AFE0, then the header and
// the seven bodies, the item values and the hint). The column count must be stored in both arms.
void CB3OnlineGameOptionsPage::SetupRoadRageOptions()
{
    char *p = (char *)this;
    *(int *)(p + 0xfc) = 3;
    *(int *)(p + 0x10c) = 0x2cb;
    *(int *)(p + 0x11c) = 1;
    for (int region = 0; region < 3; region++) {
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            if (IdListIndexOf(&g_game.trackList, id) < 0)
                continue;
            if (TrackIsOpen(id)) {
                if (TrackIdRegion(id) == region) {
                    *(int *)(p + 0xfc + *(int *)(p + 0x11c) * 4) = region;
                    int text;
                    switch (region) {
                    case 0: text = 0x2cc; break;
                    case 1: text = 0x2cd; break;
                    case 2: text = 0x2ce; break;
                    default: text = 0; break;
                    }
                    *(int *)(p + 0x10c + *(int *)(p + 0x11c) * 4) = text;
                    (*(int *)(p + 0x11c))++;
                    break;
                }
            }
        }
    }
    SMenuHeader *header = (SMenuHeader *)(p + 4);
    unsigned short n = m_list.pos;
    if (n >= 7) {
        header->columns = 7;
        header->count = 6;
    } else {
        header->columns = 7;
        header->count = n;
    }
    SMenuBody *body = (SMenuBody *)(p + 8);
    InitBodyChoice((SMenuBody *)(p + 8), g_textBank->strings[0x2b9], (void *)g_raceTypeTextIds, 5, 0, (int)(p + 0x98));
    InitBodyChoice((SMenuBody *)(p + 0x1c), g_textBank->strings[0x2ad], p + 0x10c, *(int *)(p + 0x11c), BodyDisabled((SMenuBody *)(p + 8), m_mode), 0);
    if (*(int *)(p + 0x210) > 1)
        InitBodyChoice((SMenuBody *)(p + 0x30), g_textBank->strings[0x2ba], p + 0x1c0, *(int *)(p + 0x210), BodyDisabled(body, m_mode), 0);
    else
        InitBodyChoice((SMenuBody *)(p + 0x30), g_textBank->strings[0x2ba], p + 0x1c0, *(int *)(p + 0x210), 1, 0);
    InitBodyRange((SMenuBody *)(p + 0x44), (const SMenuRange *)(p + 0x94), g_textBank->strings[0x2bc], BodyDisabled(body, m_mode), 0);
    BuildOptionList();
    InitBodyChoiceN((SMenuBody *)(p + 0x58), g_textBank->strings[0x2bf], p + 0xa0, m_count, BodyDisabledTM(body, m_mode), 0);
    InitBodyChoiceN((SMenuBody *)(p + 0x6c), g_textBank->strings[0x2c0], p + 0xa0, m_count, BodyDisabledT(body, m_mode), 0);
    InitBodyToggle((SMenuBody *)(p + 0x80), g_textBank->strings[0x2c3], BodyDisabledT(body, m_mode), 0);
    if (g_widgetMgr.m_vOptionsSelect.m_active)
        g_widgetMgr.m_vOptionsSelect.Release();
    g_widgetMgr.m_vOptionsSelect.OpenList(header, 240.0f, body);
    if (m_carClass >= m_count)
        m_carClass = 0;
    if (m_otherCarClass >= m_count)
        m_otherCarClass = 0;
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_mode, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, m_region, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[2].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(2, m_trackChoice, krItemTextCentreX[type]);
    if (g_game.trackList.IsEnabled(*(CgsID *)&m_pairs[m_trackChoice])) {
        type = g_widgetMgr.m_vOptionsSelect.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(3, 1, krItemTextCentreX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(3, false);
    } else {
        type = g_widgetMgr.m_vOptionsSelect.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(3, m_numLaps, krItemTextCentreX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(3, !BodyDisabledTM(body, m_mode));
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[4].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(4, m_carClass, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[5].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(5, m_otherCarClass, krItemTextCentreX[type]);
    if (m_infiniteBoost == 1) {
        if (g_widgetMgr.m_vOptionsSelect.Items()[6].type == 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(6, 0, krItemTextCentreX[6]);
    } else {
        if (g_widgetMgr.m_vOptionsSelect.Items()[6].type == 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(6, 1, krItemTextCentreX[6]);
    }
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags & ~0x10ULL, 3);
    } else {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags | 0x10, 3);
    }
}

// FUNCTION: 0x0009bba0 ?SetupCrashOptions@CB3OnlineGameOptionsPage@@
// Rebuilds the four-row option menu of the event page (modes 2-4): the table of unlocked events, the
// header and the four bodies, then redraws the item values and sets the hint for the current mode.
// The column count must be stored in both arms.
void CB3OnlineGameOptionsPage::SetupCrashOptions()
{
    char *p = (char *)this;
    bool mode2 = false;
    if (m_mode == 2)
        mode2 = true;
    *(int *)(p + 0x548) = 0x2cb;
    CgsID first = PickRandomCrashEvent();
    ((COptionPair *)(p + 0x218))->a = (int)first;
    ((COptionPair *)(p + 0x218))->b = (int)(first >> 32);
    *(int *)(p + 0x6e0) = 1;
    int i = 0;
    do {
        if (IsLocked(i))
            continue;
        ((CgsID *)(p + 0x218))[*(int *)(p + 0x6e0)] = g_crashEventIds[i];
        *(int *)(p + 0x548 + *(int *)(p + 0x6e0) * 4) = i >= 0 ? 0x5ad + i : 0x47b;
        (*(int *)(p + 0x6e0))++;
    } while (++i < 100);
    SMenuHeader *header = (SMenuHeader *)(p + 4);
    unsigned short n = m_list.pos;
    if (n >= 4) {
        header->columns = 4;
        header->count = 3;
    } else {
        header->columns = 4;
        header->count = n;
    }
    SMenuBody *body = (SMenuBody *)(p + 8);
    InitBodyChoice((SMenuBody *)(p + 8), g_textBank->strings[0x2b9], (void *)g_raceTypeTextIds, 5, 0, (int)(p + 0x98));
    InitBodyChoice((SMenuBody *)(p + 0x1c), g_textBank->strings[0x2bb], p + 0x548, *(int *)(p + 0x6e0), BodyDisabled((SMenuBody *)(p + 8), m_mode), 0);
    SMenuBody *body3 = (SMenuBody *)(p + 0x30);
    if (mode2) {
        InitBodyText(body3, g_textBank->strings[0x2bd], g_textBank->strings[0x3a7], 1, 0);
    } else {
        InitBodyRange((SMenuBody *)(p + 0x30), (const SMenuRange *)(p + 0x94), g_textBank->strings[0x2bd], BodyDisabled(body, m_mode), 0);
    }
    BuildOptionList();
    InitBodyChoiceN((SMenuBody *)(p + 0x44), g_textBank->strings[0x2be], p + 0xa0, m_count, BodyDisabled(body, m_mode), 0);
    if (g_widgetMgr.m_vOptionsSelect.m_active)
        g_widgetMgr.m_vOptionsSelect.Release();
    g_widgetMgr.m_vOptionsSelect.OpenList(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_mode, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, m_trackChoice, krItemTextCentreX[type]);
    if (!mode2) {
        type = g_widgetMgr.m_vOptionsSelect.Items()[2].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(2, m_numLaps, krItemTextCentreX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[3].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(3, m_carClass, krItemTextCentreX[type]);
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags & ~0x10ULL, 3);
    } else {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags | 0x10, 3);
    }
}

// CIdList::IsEnabled (0x1575A0) inlined: an absent ID counts as enabled.
static __forceinline bool IdListIsEnabled(const CIdList *list, CgsID id)
{
    for (int i = 0; i < list->count; i++) {
        if (list->ids[i] == id)
            return list->enabled[i] != 0;
    }
    return true;
}

// The text id of a track variant (0x4E9 for an unknown one).
static __forceinline int TrackTextId(CgsID id)
{
    int t = TrackIndexOf(id);
    return t > -1 ? g_optionTextIds[t] : 0x4e9;
}

// BodyDisabled over a bool table: the byte is passed on without a test.
static __forceinline bool RowDisabled(const SMenuBody *b, int mode)
{
    if (b->m_choiceDisabled && mode >= 0 && mode <= b->style)
        return ((const bool *)b->m_choiceDisabled)[mode];
    return false;
}

// FUNCTION: 0x0009bf20 ?SelectOnlineTrack@@YGXPAVCB3OnlineGameOptionsPage@@_K@Z
// Selects the screen's entries for one id. In modes 0/1 it is a track: finds the track's region (m_region), then
// rebuilds the list of listed, open tracks of that region (ids at +0x120, text ids at +0x1c0, count at +0x210) and
// selects the entry holding `id`. In the other modes it is an event, looked up in the table at +0x218 (count +0x6e0).
void __stdcall SelectOnlineTrack(CB3OnlineGameOptionsPage *screen, CgsID id)
{
    char *p = (char *)screen;
    if (screen->m_mode != 0 && screen->m_mode != 1) {
        for (int i = 1; i < *(int *)(p + 0x6e0); i++) {
            if (((CgsID *)(p + 0x218))[i] == id) {
                unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
                if (type != 0 && type != 6)
                    g_widgetMgr.m_vOptionsSelect.SetItem(1, i, krItemTextCentreX[type]);
                screen->m_trackChoice = i;
                return;
            }
        }
        return;
    }
    for (int k = 0; k < 4; k++) {
        // ONLY-MATCHING: the id's low half is read from memory in every round.
        union { struct { unsigned lo, hi; } half; CgsID id; } key;
        key.half.lo = *(MATCH_VOLATILE unsigned *)&id;
        key.half.hi = ((unsigned *)&id)[1];
        if (*(int *)(p + 0xfc + k * 4) == TrackIdRegion(key.id)) {
            unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[1].type;
            if (type != 0 && type != 6)
                g_widgetMgr.m_vOptionsSelect.SetItem(1, k, krItemTextCentreX[type]);
            screen->m_region = k;
            break;
        }
    }
    int region = *(int *)(p + 0xfc + screen->m_region * 4);
    *(int *)(p + 0x210) = 1;
    // Must be a do-while, not a `for`.
    int track = 0;
    if (g_game.trackList.count > 0) {
        do {
            CgsID tid = g_game.trackList.ids[track];
            if (IdListIndexOf(&g_game.trackList, tid) < 0)
                continue;
            if (TrackIsOpen(tid)) {
                if (TrackIdRegion(tid) == region) {
                    ((CgsID *)(p + 0x120))[*(int *)(p + 0x210)] = tid;
                    int text = TrackTextId(tid);
                    *(int *)(p + 0x1c0 + *(int *)(p + 0x210) * 4) = text;
                    (*(int *)(p + 0x210))++;
                }
            }
        } while (++track < g_game.trackList.count);
    }
    InitBodyChoice((SMenuBody *)(p + 0x30), g_textBank->strings[0x2ba], p + 0x1c0, *(int *)(p + 0x210), BodyDisabledT((const SMenuBody *)(p + 8), screen->m_mode), 0);
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(2, true);
    for (int i = 1; i < *(int *)(p + 0x210); i++) {
        if (*(CgsID *)&screen->m_pairs[i] == id) {
            unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[2].type;
            if (type != 0 && type != 6)
                g_widgetMgr.m_vOptionsSelect.SetItem(2, i, krItemTextCentreX[type]);
            screen->m_trackChoice = i;
            break;
        }
    }
    if (IdListIsEnabled(&g_game.trackList, id)) {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(3, 1, krItemTextCentreX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(3, RowDisabled((const SMenuBody *)(p + 8), screen->m_mode));
    } else {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(3, screen->m_numLaps, krItemTextCentreX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(3, true);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_gameOptionsPanelPivot(0.0f, 0.0f);                           // 0x004A2F90
// ==== end of data ====
