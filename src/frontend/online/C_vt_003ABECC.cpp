// Online screen C_vt_003ABECC (config/tu_split.csv tu 256, 0x99510-0x9C330; no .CRT$XCU segment).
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
#include "frontend/online/screens_C_vt_003ABECC.h"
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
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "frontend/online/lobbyflow.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "camera/tracktables.h"
#include "frontend/textpanel.h"
#include "assets/trackregion.h"         // TrackIdRegion
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 256 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const int g_fe_393758[5] = { 709, 712, 714, 710, 713 }; // 0x00393758
extern const int g_categoryTextIds[9] = { 959, 958, 350, 351, 352, 353, 354, 355, 356 }; // 0x0039376C
const float krHelpTextHeight = 26.0f;

const CVec2 kHelpPosition(320.0f, 352.0f);                              // 0x004052F0
const CVec2 kHelpPivot(0.5f, 0.5f);                                     // 0x004052F8
const CVec2 kHelpPanelAnchor(64.0f, 304.0f);                            // 0x00405300
const CVec2 kHelpPanelSize(512.0f, 96.0f);                              // 0x00405308

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants256(float r) { return r * krPopupWidth; }

// FUNCTION: 0x00099510 ?BuildOptionList@COnlineScreen3ABECC@@
// Builds the list of selectable categories: two fixed entries, then every vehicle category (2-8)
// that has at least one unlocked vehicle (category 8 is hidden in modes 0 and 1).
void COnlineScreen3ABECC::BuildOptionList()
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
static __forceinline void OpenScreenPickTail(COnlineScreen3ABECC *screen)
{
    if (g_game.trackList.IsEnabled(*(CgsID *)&screen->m_pairs[screen->m_6ec])) {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, 1, krItemTextCentreX[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, false);
    } else {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, screen->m_6f0, krItemTextCentreX[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, true);
    }
}
CgsID PickRandomTrackB();
CgsID __stdcall PickRandomTrackInRegion(int region);
void __stdcall Func_9BF20(COnlineScreen3ABECC *screen, CgsID id);

// FUNCTION: 0x000995f0 ?OpenOnlineScreen995F0@@YG_NPAX0_N@Z
// i2o 292 -> MATCH: `break` (not `return true`) after the two pick tails and the last Func_9BF20 call, the region search as a
// plain for loop with the hit inside, both ids built from their two dwords, the screen globals stored through references.
// Opens the online game-setup screen for the lobby game record `request` (EAX); `screen` and `flag` are on the
// stack (ret 8). flag: host / join caption and result code. Returns true.
bool __stdcall OpenOnlineScreen995F0(void *request, void *screenArg, bool flag)
{
    COnlineScreen3ABECC *screen = (COnlineScreen3ABECC *)screenArg;
    // SetCurrentScreen (frontend/screenmgr.h) written out: the title buffer is taken between its two halves, and the
    // four stores go through references, which keeps them in this order in front of the title store (i2o).
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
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
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x417]);
        ONL_FLD(int, screen, 0xF8) = 0x2C4;
    } else {
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x8F]);
        ONL_FLD(int, screen, 0xF8) = 0x2AC;
    }
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x111, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    ONL_FLD(void *, screen, 0xF0) = request;
    screen->m_f4 = 0;
    screen->m_mode = ONL_GAME(int, request, 0x14);
    screen->m_6f0 = ONL_GAME(unsigned char, request, 0x1F);
    screen->m_6fc = ONL_GAME(char, request, 0x1A) == 1;
    screen->m_6e8 = 0;
    screen->m_6ec = 0;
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
    screen->m_6f4 = 0;
    screen->m_6f8 = 0;
    for (int i = 0; i < screen->m_count; i++) {
        if (screen->m_optionIds[i] == ONL_GAME(unsigned char, ONL_FLD(void *, screen, 0xF0), 0x1D))
            screen->m_6f4 = i;
        if (screen->m_optionIds[i] == ONL_GAME(unsigned char, ONL_FLD(void *, screen, 0xF0), 0x19))
            screen->m_6f8 = i;
    }
    switch (screen->m_mode) {
    case 0:
        screen->Func_9AFE0();
        break;
    case 1:
        screen->Func_9B530();
        break;
    case 2:
    case 3:
    case 4:
        screen->Func_9BBA0();
        break;
    }
    if (flag) {
        screen->m_6ec = 0;
        switch (screen->m_mode) {
        case 0:
        case 1:
            *(CgsID *)&screen->m_pairs[0] = PickRandomTrackB();
            OpenScreenPickTail(screen);
            break;
        case 2:
        case 3:
        case 4:
            *(CgsID *)((char *)screen + 0x218) = PickRandomUnlocked();
            return true;
        }
    } else {
        switch (screen->m_mode) {
        case 0:
        case 1:
            if (screen->m_701) {
                if (screen->m_702)
                    *(CgsID *)&screen->m_pairs[0] = PickRandomTrackB();
                else
                    Func_9BF20(screen, OnlGameTrack(ONL_FLD(void *, screen, 0xF0)));
            } else if (screen->m_702) {
                void *game = ONL_FLD(void *, screen, 0xF0);
                int region = GetTrackRegion(FindTrackIndex(OnlGameTrack(game)));
                CgsID pick;
                pick = PickRandomTrackInRegion(region);
                *(CgsID *)&screen->m_pairs[0] = pick;
                for (int i = 0; i < 4; i++) {
                    if (ONL_FLD(int, screen, 0xFC + i * 4) == g_game.trackList.GetRegion(*(CgsID *)&screen->m_pairs[0])) {
                        unsigned char type = g_widgetMgr.m_w0B9C.Items()[1].type;
                        if (type != 0 && type != 6)
                            g_widgetMgr.m_w0B9C.SetItem(1, i, krItemTextCentreX[type]);
                        screen->m_6e8 = i;
                        break;
                    }
                }
                g_widgetMgr.m_w0B9C.SetItemEnabled(1, true);
            } else {
                Func_9BF20(screen, OnlGameTrack(ONL_FLD(void *, screen, 0xF0)));
            }
            OpenScreenPickTail(screen);
            break;
        case 2:
        case 3:
        case 4:
            if (screen->m_702)
                *(CgsID *)((char *)screen + 0x218) = PickRandomUnlocked();
            else
                Func_9BF20(screen, OnlGameVehicle(ONL_FLD(void *, screen, 0xF0)));
            break;
        }
    }
    return true;
}

// FUNCTION: 0x00099b20 ?Slot0@COnlineScreen3ABECC@@
void COnlineScreen3ABECC::Slot0()
{
    if (g_feFade.m_phase == 5) {
        switch (m_f4) {
        case 1:
            if (m_mode == 1 || m_mode == 0)
                Func_9A3A0();
            else
                Func_9A8D0();
            break;
        case 0:
            if (m_mode == 1)
                Func_9A0D0();
            else if (m_mode == 0)
                Func_99B90();
            else
                Func_99E20();
            break;
        }
    }
}

// FUNCTION: 0x00099b90 ?Func_99B90@COnlineScreen3ABECC@@
// The accept tail is written out with the g_feFade.m_pad store after the timer/phase stores (OnlineScreenAccept's
// order gives the store before them); same in 0x9A0D0.
// Option list input (mode 0): accept stores the choice into the output block and fades out, back
// leaves, up/down move the cursor, left/right open the value picker 0x9A3A0.
void COnlineScreen3ABECC::Func_99B90()
{
    if (g_game.input.MenuAccept(0)) {
        int mode = m_mode;
        if (!(m_disabled && mode >= 0 && mode <= m_maxDisabled && m_disabled[mode])) {
            m_701 = m_6e8 == 0;
            m_702 = m_6ec == 0;
            m_sink->m_14 = mode;
            COptionPair pr = ((COptionPair *)m_pairs)[m_6ec];
            COptionSink *sink = m_sink;
            sink->SetPair(pr.a, pr.b);
            m_sink->OrHi(m_6f0);
            m_sink->OrMid(m_optionIds[m_6f4]);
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
        Func_9A3A0();
}

// FUNCTION: 0x00099e20 ?Func_99E20@COnlineScreen3ABECC@@
// The pair copy goes through a COptionPair ev local + COptionSink *sink local; the timer store in the
// accept tail through a float* local (esc138).
// Option list input (the other modes): like 0x99B90, but the accept stores a second pair table and the
// event track of the picked entry; left/right open the picker 0x9A8D0.
void COnlineScreen3ABECC::Func_99E20()
{
    if (g_game.input.MenuAccept(0)) {
        int amode = m_mode;
        if (!(m_disabled && amode >= 0 && amode <= m_maxDisabled && m_disabled[amode])) {
            int mode = amode;
            m_701 = false;
            m_702 = m_6ec == 0;
            m_sink->m_14 = mode;
            COptionPair ev = ((COptionPair *)((char *)this + 0x218))[m_6ec];
            COptionSink *sink = m_sink;
            sink->m_24.a = ev.a;
            sink->m_24.b = ev.b;
            CgsID track = GetEventTrack(*(CgsID *)&((COptionPair *)((char *)this + 0x218))[m_6ec]);
            m_sink->SetPair((int)track, (int)(track >> 32));
            m_sink->OrHi(m_6f0);
            m_sink->OrMid(m_optionIds[m_6f4]);
            m_sink->OrLang(g_language);
            // OnlineScreenAccept written out, the timer stored through a pointer local: that keeps
            // the g_feFadeDuration load below OrMid's byte store (esc138).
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
        Func_9A8D0();
}

// FUNCTION: 0x0009a0d0 ?Func_9A0D0@COnlineScreen3ABECC@@
// Option list input (mode 1): like 0x99B90 with two more selection fields (m_6f8, m_6fc) in the sink.
void COnlineScreen3ABECC::Func_9A0D0()
{
    if (g_game.input.MenuAccept(0)) {
        int mode = m_mode;
        if (!(m_disabled && mode >= 0 && mode <= m_maxDisabled && m_disabled[mode])) {
            m_701 = m_6e8 == 0;
            m_702 = m_6ec == 0;
            m_sink->m_14 = mode;
            COptionPair pr = ((COptionPair *)m_pairs)[m_6ec];
            m_sink->SetPair(pr.a, pr.b);
            m_sink->OrHi(m_6f0);
            m_sink->OrMid(m_optionIds[m_6f4]);
            m_sink->OrMid18(m_optionIds[m_6f8]);
            m_sink->OrLang(g_language);
            if (m_6fc == 1) {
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
        Func_9A3A0();
}

extern const int g_fe_393758[];         // 0x00393758 (.rdata: text ids of the page-0 options)

// Whether item `mode` of a menu body is flagged disabled (inlined at each use).
// esc153: the game passes 0x405300 as the panel anchor (ESI) and 0x405308 as its size (ECX), box height =
// size.x - 16 (the same pair as 0x98BC0's 0x405180/0x405188).
extern CVec2 g_fe_4A2F90;               // 0x004A2F90 (0, 0) the panel pivot (esc153: not 0x4A3000)

struct SMenuRange                       // a number item's range: its value goes from min to max
{
    char min, step, max;
};

// COption::InitChoice (0x78D50) as the game inlines it into the menu builders (cf. C_vt_003ABF1C).
static __forceinline void InitBodyChoice(SMenuBody *b, const unsigned short *title, void *items, unsigned char style, unsigned char disabled, int choices)
{
    b->title = title;
    b->items = items;
    b->style = style;
    b->kind = 4;
    b->m_0e = disabled;
    b->m_10 = choices;
    b->m_04 = 0;
}

// COption::InitRange (0x78D90) inlined: a range entry over min..max.
static __forceinline void InitBodyRange(SMenuBody *b, const SMenuRange *range, const unsigned short *title, unsigned char disabled, int choices)
{
    b->title = title;
    b->items = (void *)range;
    b->style = (unsigned char)(range->max - range->min);
    b->kind = 5;
    b->m_0e = disabled;
    b->m_10 = choices;
    b->m_04 = 0;
}

static __forceinline char BodyDisabled(const SMenuBody *b, int mode)
{
    if (b->m_10 && mode >= 0 && mode <= b->style)
        return ((const char *)b->m_10)[mode];
    return 0;
}

// The same test with the table (and the mode) in locals: only the base / index order of the last load differs
// (i2o, Func_9B530 4 -> MATCH).
static __forceinline char BodyDisabledT(const SMenuBody *b, int mode)
{
    const char *table = (const char *)b->m_10;
    if (table && mode >= 0 && mode <= b->style)
        return table[mode];
    return 0;
}

static __forceinline char BodyDisabledTM(const SMenuBody *b, int mode)
{
    const char *table = (const char *)b->m_10;
    int m = mode;
    if (table && m >= 0 && m <= b->style)
        return table[m];
    return 0;
}

// InitBodyChoice with an int count (the dword load of m_count in the game).
static __forceinline void InitBodyChoiceN(SMenuBody *b, const unsigned short *title, void *items, int count, unsigned char disabled, int choices)
{
    b->title = title;
    b->items = items;
    b->style = count;
    b->kind = 4;
    b->m_0e = disabled;
    b->m_10 = choices;
    b->m_04 = 0;
}

// An on/off entry (kind 6).
static __forceinline void InitBodyToggle(SMenuBody *b, const unsigned short *title, unsigned char disabled, int choices)
{
    b->title = title;
    b->items = 0;
    b->style = 0;
    b->kind = 6;
    b->m_0e = disabled;
    b->m_10 = choices;
    b->m_04 = 0;
}

// A text entry (kind 1): one line of text instead of a choice.
static __forceinline void InitBodyText(SMenuBody *b, const unsigned short *title, const unsigned short *text, unsigned char disabled, int choices)
{
    b->title = title;
    b->items = (void *)text;
    b->style = 1;
    b->kind = 1;
    b->m_0e = disabled;
    b->m_10 = choices;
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

// esc575: Func_9A3A0 and Func_9A8D0 sit under aligned callers; their direct g_sfx calls carried the aligned context
// down to FindSound 0x1C9E50 (EBX param lost in the whole-program link; ltcgfull sublink audioengine + C_vt_003AD188 +
// C_vt_003ABECC). A call written in a forceinline helper carries none (esc500).
static __forceinline void OptionsSfx141440() { g_sfx.Func_141440(); }
// esc602: the CVec2 temporary in a call-free inline helper (R11). Written in Func_9A3A0/Func_9A8D0's bodies it made
// them aligned-class callers of Func_D5DA0, and AddHint 0xD3F30 / Func_D45E0 0xD45E0 lost their EBX `this` for the
// whole program (keep-ddmin round 4 named this object; sublink with the helper: both EBX = game). Same as
// OnlineEnterWait's WaitTextBoxOffset (C_vt_003ABE34).
static __forceinline void PanelTextBoxOffset() { g_feTextBoxParams.offset = CVec2(0.0f, 0.0f); }

extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)
CgsID PickRandomTrackB();
CgsID __stdcall PickRandomTrackInRegion(int region);

// FUNCTION: 0x0009a3a0 ?Func_9A3A0@COnlineScreen3ABECC@@
// The `profile` local comes before `region`, as in 0x79590: IsTrackOpen never uses its `this`, so only a dead load and
// spill of g_profile is left of it (h2l / h4l).
// Left/right on one option column of page 1 (the column picked by m_list.pos, seven of them): steps the
// value with wrap-around, redraws the item and, on the first two columns, rebuilds the dependent track
// list, then shows the matching description text box and the select/disabled hint.
void COnlineScreen3ABECC::Func_9A3A0()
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
        sel = &m_6e8;
        lo = 0;
        break;
    case 2:
        hi = *(int *)((char *)this + 0x210);
        sel = &m_6ec;
        lo = 0;
        break;
    case 3:
        lo = *(unsigned short *)((char *)this + 0x94);
        hi = *(unsigned short *)((char *)this + 0x96);
        sel = &m_6f0;
        hi++;
        break;
    case 4:
        hi = m_count;
        sel = &m_6f4;
        lo = 0;
        break;
    case 5:
        hi = m_count;
        sel = &m_6f8;
        lo = 0;
        break;
    case 6:
        sel = &m_6fc;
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
        m_f4 = 0;
        OptionsSfx141440();
        if (m_list.pos == 6) {
            // SetSeparatorOn (0xF0CF0) expanded: only a separator item (type 6) takes the value.
            if (m_6fc == 1) {
                if (g_widgetMgr.m_w0B9C.Items()[6].type == 6)
                    g_widgetMgr.m_w0B9C.SetItem(6, 0, krItemTextCentreX[6]);
            } else {
                if (g_widgetMgr.m_w0B9C.Items()[6].type == 6)
                    g_widgetMgr.m_w0B9C.SetItem(6, 1, krItemTextCentreX[6]);
            }
        } else {
            g_widgetMgr.m_w0B9C.SetItemOn(m_list.pos, *sel);
        }
    }
    if (m_list.pos == 0) {
        unsigned char page = *((unsigned char *)this + 0x700);
        m_f4 = 0;
        if (page != 0 && page != 1) {
            m_6e8 = 0;
            m_6ec = 0;
            CgsID pick = PickRandomTrackB();
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
        }
        OptionsSfx141440();
        g_widgetMgr.m_w0B9C.SetItemOn(m_list.pos, *sel);
        if (g_widgetMgr.m_w4A30.m_active)
            g_widgetMgr.m_w4A30.Release();
        switch (*sel) {
        case 0:
            Func_9AFE0();
            break;
        case 1:
            Func_9B530();
            break;
        case 2:
        case 3:
        case 4:
            Func_9BBA0();
            break;
        }
    } else if (m_list.pos == 2) {
        goto rebuild;
    } else if (m_list.pos == 1) {
        m_6ec = 0;
        if (m_6e8 == 0) {
            CgsID pick = PickRandomTrackB();
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
        } else {
            SProfileRecord *profile = g_profile;
            int region = *(int *)((char *)this + 0xfc + m_6e8 * 4);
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
            Func_9AFE0();
            break;
        case 1:
            Func_9B530();
            break;
        }
    }
    if (m_list.pos != 0)
        return;
    if (g_widgetMgr.m_w4A30.m_active)
        g_widgetMgr.m_w4A30.Release();
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled((const SMenuBody *)((char *)this + 8), *sel)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) & ~0x10ULL;        w.Func_D5DA0(flags, 3);
        int textId = (*sel == 0 || *sel == 1) ? 0x2d0 : 0x2cf;
        // ShowTextPanel (frontend/textpanel.h) written out: the header inline is declined here (esc153: called
        // out of line, 186 vs 223 instructions).
        // esc153: the texture is read twice (ShowTextPanel's root for the panel, BuildText's for the box): the
        // copy `mov ebx,ecx` keeps the panel's in EBX and the text takes EDI.
        const unsigned short *text = g_textBank->strings[textId];
        float height = kHelpPanelSize.x - 16.0f;
        int root = g_feFade.m_texDict.m_textureId;
        {
            g_widgetMgr.m_w4A30.m_active = true;
            g_widgetMgr.m_w4A30.m_0B = false;
            int texture = g_feFade.m_texDict.m_textureId;
            PanelTextBoxOffset();
            g_feTextBoxParams.scale = 1.0f;
            g_feTextBoxParams.font = g_graphicsManager.m_font;
            g_feTextBoxParams.size = krHelpTextHeight;
            g_feTextBoxParams.a = -1;
            g_feTextBoxParams.b = -1;
            g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer + 1);
            g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(height, &kHelpPosition, &kHelpPivot, &g_feFade,
                                                                        text, &g_feTextBoxParams, 3, 0);
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
        }
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, g_widgetMgr.m_w4A30.m_layer);
        g_widgetMgr.m_w4A30.Raw<void *>(0x34) = panel;
        panel->SetupPanelEx(&kHelpPanelAnchor, &g_fe_4A2F90, &kHelpPanelSize, 0x11b, 0);
        return;
    }
    unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) | 0x10;    w.Func_D5DA0(flags, 3);
}
CgsID PickRandomTrackB();

// FUNCTION: 0x0009a8d0 ?Func_9A8D0@COnlineScreen3ABECC@@
// (esc153: MATCH from the written-out ShowTextPanel reading the texture twice (root for the panel, then BuildText's
// own read for the box: `mov ecx,[tex]; mov ebx,ecx`), SetupTextBox through the m_30 member, the anchor/size
// statics swapped to the game's 0x405300 anchor / 0x405308 size, pivot 0x4A2F90, and case 2 taking sel first)
// Left/right on one option column (the page picked by m_list.pos): steps the value with wrap-around,
// redraws the item and (on the first column) re-rolls the dependent pair, then shows the matching
// description text box and the select/disabled hint.
void COnlineScreen3ABECC::Func_9A8D0()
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
        sel = &m_6ec;
        lo = 0;
        break;
    case 2:
        sel = &m_6f0;
        lo = *(unsigned short *)((char *)this + 0x94);
        hi = *(unsigned short *)((char *)this + 0x96);
        hi++;
        break;
    case 3:
        hi = m_count;
        sel = &m_6f4;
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
        m_f4 = 0;
        OptionsSfx141440();
        g_widgetMgr.m_w0B9C.SetItemOn(m_list.pos, *sel);
    }
    if (m_list.pos == 0) {
        unsigned char page = *((unsigned char *)this + 0x700);
        m_f4 = 0;
        if (page == 0 || page == 1) {
            m_6e8 = 0;
            m_6ec = 0;
            CgsID pick = PickRandomTrackB();
            m_pairs[0].a = (int)pick;
            m_pairs[0].b = (int)(pick >> 32);
            *(int *)((char *)this + 0x210) = 1;
        }
        OptionsSfx141440();
        g_widgetMgr.m_w0B9C.SetItemOn(m_list.pos, *sel);
        if (g_widgetMgr.m_w4A30.m_active)
            g_widgetMgr.m_w4A30.Release();
        switch (*sel) {
        case 0:
            Func_9AFE0();
            break;
        case 1:
            Func_9B530();
            break;
        case 2:
        case 3:
        case 4:
            Func_9BBA0();
            break;
        }
    } else if (m_list.pos == 1 && *sel == 0) {
        CgsID pick = PickRandomUnlocked();
        ((COptionPair *)((char *)this + 0x218))->a = (int)pick;
        ((COptionPair *)((char *)this + 0x218))->b = (int)(pick >> 32);
    }
    if (m_list.pos != 0)
        return;
    if (g_widgetMgr.m_w4A30.m_active)
        g_widgetMgr.m_w4A30.Release();
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled((const SMenuBody *)((char *)this + 8), *sel)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) & ~0x10ULL;        w.Func_D5DA0(flags, 3);
        int textId = (*sel == 0 || *sel == 1) ? 0x2d0 : 0x2cf;
        // ShowTextPanel (frontend/textpanel.h) written out: the header inline is declined here (esc153: called
        // out of line, 186 vs 223 instructions).
        const unsigned short *text = g_textBank->strings[textId];
        float height = kHelpPanelSize.x - 16.0f;
        int root = g_feFade.m_texDict.m_textureId;
        {
            g_widgetMgr.m_w4A30.m_active = true;
            g_widgetMgr.m_w4A30.m_0B = false;
            int texture = g_feFade.m_texDict.m_textureId;
            PanelTextBoxOffset();
            g_feTextBoxParams.scale = 1.0f;
            g_feTextBoxParams.font = g_graphicsManager.m_font;
            g_feTextBoxParams.size = krHelpTextHeight;
            g_feTextBoxParams.a = -1;
            g_feTextBoxParams.b = -1;
            g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(texture, g_widgetMgr.m_w4A30.m_layer + 1);
            g_widgetMgr.m_w4A30.Raw<CFeSpriteDef *>(0x30)->SetupTextBox(height, &kHelpPosition, &kHelpPivot, &g_feFade,
                                                                        text, &g_feTextBoxParams, 3, 0);
            g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
        }
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, g_widgetMgr.m_w4A30.m_layer);
        g_widgetMgr.m_w4A30.Raw<void *>(0x34) = panel;
        panel->SetupPanelEx(&kHelpPanelAnchor, &g_fe_4A2F90, &kHelpPanelSize, 0x11b, 0);
        return;
    }
    unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) | 0x10;    w.Func_D5DA0(flags, 3);
}

// FUNCTION: 0x0009ac40
// Picks a random track id among the listed tracks that are in the list and open in the profile
// (the same selection as PickRandomTrackA 0x79BF0, without the enabled/name filters).
// Callers 0x6D801, 0x8CB6F, 0x8D1CE, 0x99714, 0x9985B, 0x99947 ... Returns the id in EDX:EAX.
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

// The region of a track id (CIdList::GetRegion 0x157630, first letter of its name) is TrackIdRegion in
// assets/trackregion.h (esc167 replaced this TU's private copy).

// FUNCTION: 0x0009adb0
// Same as PickRandomTrackB but only counts/picks tracks of the given region.
// Callers 0x6D820, 0x8CB9B, 0x8D1FA, 0x99981, 0x9A61C. Returns the id in EDX:EAX (this-less, ret 4).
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

// FUNCTION: 0x0009afe0 ?Func_9AFE0@COnlineScreen3ABECC@@
// i2o 76 -> MATCH: the row and body 0 are read through one base (m_list / p + 8) and written through another (header /
// body), so VC neither drops the unchanged row's store nor forwards the stored style; SetItemEnabled once per arm.
// Rebuilds the five-column option menu of the track page (mode 0 of the first column): the region list
// (one entry per region that has an open track, at +0xFC / +0x10C, count +0x11C), the header and the five
// bodies, then redraws the item values and sets the hint. Called from 0x995F0, 0x9A8D0 and 0x9AA39.
void COnlineScreen3ABECC::Func_9AFE0()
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
    InitBodyChoice((SMenuBody *)(p + 8), g_textBank->strings[0x2b9], (void *)g_fe_393758, 5, 0, (int)(p + 0x98));
    InitBodyChoice((SMenuBody *)(p + 0x1c), g_textBank->strings[0x2ad], p + 0x10c, *(int *)(p + 0x11c), BodyDisabled((SMenuBody *)(p + 8), m_mode), 0);
    if (*(int *)(p + 0x210) > 1)
        InitBodyChoice((SMenuBody *)(p + 0x30), g_textBank->strings[0x2ba], p + 0x1c0, *(int *)(p + 0x210), BodyDisabled(body, m_mode), 0);
    else
        InitBodyChoice((SMenuBody *)(p + 0x30), g_textBank->strings[0x2ba], p + 0x1c0, *(int *)(p + 0x210), 1, 0);
    InitBodyRange((SMenuBody *)(p + 0x44), (const SMenuRange *)(p + 0x94), g_textBank->strings[0x2bc], BodyDisabled(body, m_mode), 0);
    BuildOptionList();
    InitBodyChoiceN((SMenuBody *)(p + 0x58), g_textBank->strings[0x2be], p + 0xa0, m_count, BodyDisabled(body, m_mode), 0);
    if (g_widgetMgr.m_w0B9C.m_active)
        g_widgetMgr.m_w0B9C.Release();
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    if (m_6f4 >= m_count)
        m_6f4 = 0;
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(0, m_mode, krItemTextCentreX[type]);
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(1, m_6e8, krItemTextCentreX[type]);
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(2, m_6ec, krItemTextCentreX[type]);
    if (g_game.trackList.IsEnabled(*(CgsID *)&m_pairs[m_6ec])) {
        type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, 1, krItemTextCentreX[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, false);
    } else {
        type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, m_6f0, krItemTextCentreX[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, !BodyDisabled(body, m_mode));
    }
    type = g_widgetMgr.m_w0B9C.Items()[4].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(4, m_6f4, krItemTextCentreX[type]);
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags & ~0x10ULL, 3);
    } else {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags | 0x10, 3);
    }
}

// FUNCTION: 0x0009b530 ?Func_9B530@COnlineScreen3ABECC@@
// i2o 131 -> MATCH: the ID search and the open test through the inlined list helpers (the zero then takes ESI and the
// loops re-read count), row 0 written through `p + 8` and read back through `body` (no forwarding of its style), the column
// count stored in both arms of the clamp (keeps 7 in ECX), SetItemEnabled once per arm.
// Rebuilds the seven-column option menu of the track page (region list as in 0x9AFE0, then the header and
// the seven bodies, the item values and the hint). Called from 0x995F0, 0x9A3A0 and 0x9A8D0.
void COnlineScreen3ABECC::Func_9B530()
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
    InitBodyChoice((SMenuBody *)(p + 8), g_textBank->strings[0x2b9], (void *)g_fe_393758, 5, 0, (int)(p + 0x98));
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
    if (g_widgetMgr.m_w0B9C.m_active)
        g_widgetMgr.m_w0B9C.Release();
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    if (m_6f4 >= m_count)
        m_6f4 = 0;
    if (m_6f8 >= m_count)
        m_6f8 = 0;
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(0, m_mode, krItemTextCentreX[type]);
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(1, m_6e8, krItemTextCentreX[type]);
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(2, m_6ec, krItemTextCentreX[type]);
    if (g_game.trackList.IsEnabled(*(CgsID *)&m_pairs[m_6ec])) {
        type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, 1, krItemTextCentreX[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, false);
    } else {
        type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, m_6f0, krItemTextCentreX[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, !BodyDisabledTM(body, m_mode));
    }
    type = g_widgetMgr.m_w0B9C.Items()[4].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(4, m_6f4, krItemTextCentreX[type]);
    type = g_widgetMgr.m_w0B9C.Items()[5].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(5, m_6f8, krItemTextCentreX[type]);
    if (m_6fc == 1) {
        if (g_widgetMgr.m_w0B9C.Items()[6].type == 6)
            g_widgetMgr.m_w0B9C.SetItem(6, 0, krItemTextCentreX[6]);
    } else {
        if (g_widgetMgr.m_w0B9C.Items()[6].type == 6)
            g_widgetMgr.m_w0B9C.SetItem(6, 1, krItemTextCentreX[6]);
    }
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags & ~0x10ULL, 3);
    } else {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags | 0x10, 3);
    }
}

// FUNCTION: 0x0009bba0 ?Func_9BBA0@COnlineScreen3ABECC@@
// i2o 121 -> MATCH: the bodies as in 0x9AFE0, the column count stored in both arms of the row clamp (that third use
// keeps the 4 in ECX), the vehicle id copied as one CgsID.
// Rebuilds the four-column option menu of the vehicle page (modes 2-4): the unlocked-vehicle table, the
// header and the four bodies, then redraws the item values and sets the hint for the current mode.
void COnlineScreen3ABECC::Func_9BBA0()
{
    char *p = (char *)this;
    bool mode2 = false;
    if (m_mode == 2)
        mode2 = true;
    *(int *)(p + 0x548) = 0x2cb;
    CgsID first = PickRandomUnlocked();
    ((COptionPair *)(p + 0x218))->a = (int)first;
    ((COptionPair *)(p + 0x218))->b = (int)(first >> 32);
    *(int *)(p + 0x6e0) = 1;
    int i = 0;
    do {
        if (IsLocked(i))
            continue;
        ((CgsID *)(p + 0x218))[*(int *)(p + 0x6e0)] = g_vehicleIds[i];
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
    InitBodyChoice((SMenuBody *)(p + 8), g_textBank->strings[0x2b9], (void *)g_fe_393758, 5, 0, (int)(p + 0x98));
    InitBodyChoice((SMenuBody *)(p + 0x1c), g_textBank->strings[0x2bb], p + 0x548, *(int *)(p + 0x6e0), BodyDisabled((SMenuBody *)(p + 8), m_mode), 0);
    SMenuBody *body3 = (SMenuBody *)(p + 0x30);
    if (mode2) {
        InitBodyText(body3, g_textBank->strings[0x2bd], g_textBank->strings[0x3a7], 1, 0);
    } else {
        InitBodyRange((SMenuBody *)(p + 0x30), (const SMenuRange *)(p + 0x94), g_textBank->strings[0x2bd], BodyDisabled(body, m_mode), 0);
    }
    BuildOptionList();
    InitBodyChoiceN((SMenuBody *)(p + 0x44), g_textBank->strings[0x2be], p + 0xa0, m_count, BodyDisabled(body, m_mode), 0);
    if (g_widgetMgr.m_w0B9C.m_active)
        g_widgetMgr.m_w0B9C.Release();
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(0, m_mode, krItemTextCentreX[type]);
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(1, m_6ec, krItemTextCentreX[type]);
    if (!mode2) {
        type = g_widgetMgr.m_w0B9C.Items()[2].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(2, m_6f0, krItemTextCentreX[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[3].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(3, m_6f4, krItemTextCentreX[type]);
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags & ~0x10ULL, 3);
    } else {
        unsigned __int64 flags = w.Raw<unsigned __int64>(0x10);        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Func_D4700(flags | 0x10, 3);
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
    if (b->m_10 && mode >= 0 && mode <= b->style)
        return ((const bool *)b->m_10)[mode];
    return false;
}

// m4p (2): id compare helpers, equal arms and loop heads, 19 forms, 2-45.
// m10l (2): the id copied out with memcpy, whole or by halves 2; compared as two ints 45; operands swapped 44; 8 forms.
// m17s (14 forms, 2 holds): dead sums and compares of the id, the id through equal arms 2; volatile halves 46-94.
// FUNCTION: 0x0009bf20 ?Func_9BF20@@YGXPAVCOnlineScreen3ABECC@@_K@Z (MATCH m50x 2 -> 0, 30 builds: a volatile read of the id's low half in the region loop, see there. The rest is history. i2o 214 -> 2: every search through the inlined list helpers, bottom-tested track loop, bool table. Left: before the last loop the game loads id's low half (EBX) first, ours the high half (EDI); 100 compare / helper forms neutral. Before that, w34b:the game's tail is CIdList::IsEnabled expanded (`return enabled[i] != 0` in the find loop, `return true` when absent: setne al / test al,al / je, no `idx < 0` test); writing it that way (forceinline helper or a bool flag) gives the tail's shape but moves the zero into EBX and the track loop's i/count into registers: 214 -> 258, reverted; `list[i]` instead of the walked pointer in the first loop 233. Older: esc424: the harness's conv DIFF on CgsIDToString 0x1AECC0 (ours regs[edx ebx edi]) is a false positive: our real body reads EDX/EBX after __aulldvrm, which returns the remainder in EBX:ECX; not a stand-in lever. In the track loop the game loads tid (esi/ebx) before the count and does not pad the inner find loop's head (ours: count first, `jmp` over a pad into the loop). Older: path-2 loop: the game loads count first and computes the pair pointer after the id loads, and the track loop's count reload / loop entry differ (ours hoists the count load and jumps into the find loop); tried: pointer walks, CgsID compare, hoisted tid/i, guard+do-while (worse))
// m13l (2, unchanged): left is the load of id's high half two rows early. Copies of id by halves / memcpy, inline compare
// helpers, const references, nested equal arms 2; a volatile low half swaps EBX / EDI (6), a shifted key 63.
// w55b (214 unchanged; its score is mostly branch-offset rows): `g_game.trackList.Find(tid) < 0` for the find loop
// calls CIdList::Find out of line (331, the game expands the loop); the head difference of the track loop is that
// ours keeps i/count in registers across the back edge (jumps into the loop after the reloads) where the game
// reloads both from [esp+0x2c] / [0x4d3004] at the loop head.
// Selects the screen's entries for one track id: in modes 0/1 the region slot (m_6e8) that matches the track's
// region, then rebuilds the list of listed, open tracks of that region (pairs at +0x120, text ids at +0x1c0,
// count at +0x210) and re-selects the entry holding `id`; in the other modes it only finds `id` in the pair table
// at +0x218 (count +0x6e0). Callers 0x99a0e, 0x99acd (OpenOnlineScreen995F0), ret 0xc.
void __stdcall Func_9BF20(COnlineScreen3ABECC *screen, CgsID id)
{
    char *p = (char *)screen;
    if (screen->m_mode != 0 && screen->m_mode != 1) {
        for (int i = 1; i < *(int *)(p + 0x6e0); i++) {
            if (((CgsID *)(p + 0x218))[i] == id) {
                unsigned char type = g_widgetMgr.m_w0B9C.Items()[1].type;
                if (type != 0 && type != 6)
                    g_widgetMgr.m_w0B9C.SetItem(1, i, krItemTextCentreX[type]);
                screen->m_6ec = i;
                return;
            }
        }
        return;
    }
    for (int k = 0; k < 4; k++) {
        // m50x: only needed for the match: the id's low half read from memory in every round. The last part of the function then loads that half
        // for itself and only the high half is split off this loop's value, which puts the low half first in front of the last loop.
        union { struct { unsigned lo, hi; } half; CgsID id; } key;
        key.half.lo = *(MATCH_VOLATILE unsigned *)&id;
        key.half.hi = ((unsigned *)&id)[1];
        if (*(int *)(p + 0xfc + k * 4) == TrackIdRegion(key.id)) {
            unsigned char type = g_widgetMgr.m_w0B9C.Items()[1].type;
            if (type != 0 && type != 6)
                g_widgetMgr.m_w0B9C.SetItem(1, k, krItemTextCentreX[type]);
            screen->m_6e8 = k;
            break;
        }
    }
    int region = *(int *)(p + 0xfc + screen->m_6e8 * 4);
    *(int *)(p + 0x210) = 1;
    // The game's loop is bottom-tested with both the index and the count reloaded at its head (i2o: a `for` keeps them
    // in registers across the back edge).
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
    g_widgetMgr.m_w0B9C.SetItemEnabled(2, true);
    for (int i = 1; i < *(int *)(p + 0x210); i++) {
        if (*(CgsID *)&screen->m_pairs[i] == id) {
            unsigned char type = g_widgetMgr.m_w0B9C.Items()[2].type;
            if (type != 0 && type != 6)
                g_widgetMgr.m_w0B9C.SetItem(2, i, krItemTextCentreX[type]);
            screen->m_6ec = i;
            break;
        }
    }
    if (IdListIsEnabled(&g_game.trackList, id)) {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, 1, krItemTextCentreX[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, RowDisabled((const SMenuBody *)(p + 8), screen->m_mode));
    } else {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, screen->m_6f0, krItemTextCentreX[type]);
        g_widgetMgr.m_w0B9C.SetItemEnabled(3, true);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_fe_4A2F90(0.0f, 0.0f);                           // 0x004A2F90
// ==== end of data ====
