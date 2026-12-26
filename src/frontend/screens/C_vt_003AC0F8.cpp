// Front-end screen C_vt_003AC0F8 (g_screenMgr+0x2A08) and the option-entry initialisers its menus
// share (config/tu_split.csv tu 203, 0x78D50-0x7A02F; no .CRT$XCU segment). The screen's Slot0
// is at 0x79320. Not yet decompiled here: 0x78DD0 (1360 bytes), 0x79360, 0x79590, 0x79720,
// 0x79880, 0x79A00, 0x79B20, 0x79BF0, 0x79DB0, 0x79FF0.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 207 of config/xcu/header_profiles.csv).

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
#include "frontend/online/screens_C_vt_003ABF34.h"   // g_onlinePlayers
#include "frontend/p17_fe.h"                         // CScreenView2A08 (0x78DD0)
#include "assets/trackregion.h"                      // TrackIdRegion

// FUNCTION: 0x00078d50
void COption::InitChoice(int textId, const void *choices, char count, char b, int c)
{
    label = g_textBank->strings[textId];
    m_08 = choices;
    this->count = count;
    kind = OPTION_CHOICE;
    m_0e = b;
    m_10 = c;
    m_04 = 0;
}

// FUNCTION: 0x00078d90
void COption::InitRange(const COptionRange *range, int textId, char b, int c)
{
    label = g_textBank->strings[textId];
    m_08 = range;
    count = range->max - range->min;
    kind = OPTION_RANGE;
    m_0e = b;
    m_10 = c;
    m_04 = 0;
}

CgsID PickRandomTrackA();
CgsID __stdcall PickRandomTrackAInRegion(int region);
extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)

// ---- 0x78DD0 (placed here: it uses the helpers above). The screen g_screenMgr.m_s2A08 (the "view"
// CScreenView2A08 in p17_fe.h is the game's own name for this object; callers are in flow_018).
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

// TrackAvailable with CIdList::IsEnabled / Find and FindTrackIndex written out, as 0x78DD0 has them inlined
// (esc251: decompdecomp's form).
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

// TrackIdRegion (assets/trackregion.h) with the 13-byte name buffer: the header's name[16] makes 0x78DD0's frame 8 bigger.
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

// FUNCTION: 0x00078dd0 ?Func_78DD0@CScreenView2A08@@QAE_NH@Z
// h15d 17 -> 0: both inlined name buffers are 13 bytes (15; one alone changes nothing), and each track loop has its own
// counter (0). The older notes' "8 bytes that follow the convention" were the buffers' rounding.
// (Older history: esc629: the unused frame dword comes from the
// first (vehicle) do-while: without the loop the frame is the game's 0x28, and dropping only the `text` store (one register
// less in the loop) also gives 0x28, while every text form (ternary, if/else, inline Txt helper, no i<0 arm) and a
// two-dword CgsID copy keep 0x30: a spill home reserved under register pressure and never used, so the source differs in
// what the loop keeps live (0 in ESI, 1 in EDX, 0x2CB in EDI across it), not in the loop body; esc582: 17, the unused dword is at
// [esp+0xc] (frame +0); the CgsIDToString/PickRandomTrackA DIFF conv lines are probe noise (same bodies); no change
// from a `mode` copy, an outer CgsID id, no screen local; text as a ternary / if-else 26, switch stores 100, v as an
// if 78; replacing TrackListEnabled / IdListIndexOf / TrackIndexOf by calls keeps the 17 slot rows; permuter 600 s; esc251: 610 -> 17 with decompdecomp's body (TrackAvailableInl: CIdList::IsEnabled/Find and the variant search written out; FindTrackIndex as an inline j loop; region/t declared once for both loops; the text id as an if) and the driver escaping g_feFade.m_screen/55927F/timer/phase (41 without it). esc291: only the frame is left: the game's 0x28 frame (3 pushes) holds region at +0x0, t at +0x4 and the two 16-byte name buffers at +0x8/+0x18 (four inlined CgsIDToString buffers share them); ours is 0x30 with an unused dword at +0x0 (region +0x8, buffers +0xC/+0x1C, then 4 bytes of rounding): some 4-byte local keeps a slot it never uses; no change from region/t declaration order or placement (top, after i, for-scoped region), a `CgsID *pid` copy, `const CgsID &id` (187), no id local (142), for-scoped t (25). Older note: logic follows the disassembly; this arrives on the stack (the game has this=EBX direct, value=EAX, no `and esp`) so the whole frame and every home differ; tried: unrolled for vs do-while (rolled, 651 -> 615 diff lines), TrackAvailable forceinline helper)
// esc669: 17, no change: the vehicle loop's counter shared with `region` or with `t` (one variable for both
// loops), and `text` as one function-scope variable for both loops (alone or with either sharing): identical code.
// f4d: 17 kept (58 variants). Two separate facts about the frame. (1) Slot ORDER: the game has region at +0 and t at
// +4; ours has t at +4 and region at +8. With one block-scoped counter per track loop (`for (int t1 ..)` in the
// region loop, `for (int t2 ..)` in the else arm, either or both) the two counters share one slot BEHIND region
// (region +4, t +8), the game's relative order; scored 25 only because all rows then sit 4 higher, so the function-
// scope `t` stays until (2) is solved. (2) The extra 8 bytes (dword at +0, 4 at the top): esc629's "0x28" variants (no
// vehicle loop, no text store, no id copy) are NOT the game's frame: each also changes the convention to `this` on the
// stack (`push ebx; mov ebx,[esp+0x30]`, ret 4), 4 pushes + 0x28. Every variant that keeps this=EBX has 0x30: text
// before the copy, IsLocked written out, continue form, list-Add member helper (68), SId2 struct / memcpy / local
// CgsID copy, `this` instead of `p`, no `screen` local, a `mode` copy, other constants at each store after the loop
// (the 0 / 1 / 0x2CB register constants are not it), no region loop, no else arm, no switch, no variant search, the
// driver passing a global like the game's caller 0x6C8B0. So the 8 bytes follow the register-`this` convention
// itself, not a local of this body. Untested (needs p17_fe.h + flow_018): the function as a non-member / static
// member taking the view pointer.
// Sets the screen up (this=EBX, value=EAX = the mode): lists the unlocked cars, one random track per
// region (US, EU, AS) and the tracks of the chosen region, then builds the menu for the mode.
bool CScreenView2A08::Func_78DD0(int value)
{
    char *p = (char *)this;
#define F(T, off) (*(T *)(p + (off)))
    F(int, 0x20) = value;
    if (g_feFade.m_screen == g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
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
    F(CgsID, 0x1E8) = PickRandomUnlocked();
    F(int, 0x6B0) = 1;
    int i = 0;
    do {        // rolled in the game (a do-while keeps the loop from unrolling)
        if (!IsLocked(i)) {
            F(CgsID, 0x1E8 + F(int, 0x6B0) * 8) = g_vehicleIds[i];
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
    C_vt_003AC0F8 *screen = (C_vt_003AC0F8 *)this;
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
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x111, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    F(int, 0x6C4) = 0;
    return true;
#undef F
}

// FUNCTION: 0x00079320
// Slot 0: while the screen is idle, run the mode's update (0 and 1 are the two modes).
void C_vt_003AC0F8::Slot0()
{
    CONV_ALIGN_NEED();
    if (g_feFade.m_phase == 5) {
        switch (m_mode) {
        case 0:
            Func_79360();
            break;
        case 1:
            Func_79590();
            break;
        }
    }
}

// FUNCTION: 0x00079360 ?Func_79360@C_vt_003AC0F8@@
// Mode 0 of the screen (this=EDI): accept picks the highlighted entry (an event list for modes 2
// and 3, a plain list otherwise) and leaves with a sound, back leaves with the back sound, up/down
// move the selection (+0x24 of the +0x26 entries) and left/right call the other handler.
void C_vt_003AC0F8::Func_79360()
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
        g_feFade.m_timer = g_fe_557838;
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
        g_feFade.m_timer = g_fe_557838;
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
        g_sfx.Func_141400();
        return;
    }
    if (g_game.input.MenuDown(0) && (int)*selected + 1 < (int)*count) {
        (*selected)++;
        g_sfx.Func_141400();
        return;
    }
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        Func_79590();
}

extern float g_fe_572104[];             // 0x00572104 the scale per item type

// COption::InitChoice / InitRange as the game inlines them into the menu builders below.
static __forceinline void InitChoiceInl(COption *o, const unsigned short *label, const void *choices, char count, char b, int c)
{
    o->label = label;
    o->m_08 = choices;
    o->count = count;
    o->kind = OPTION_CHOICE;
    o->m_0e = b;
    o->m_10 = c;
    o->m_04 = 0;
}

static __forceinline void InitRangeInl(COption *o, const COptionRange *range, const unsigned short *label, char b, int c)
{
    o->label = label;
    o->m_08 = range;
    o->count = range->max - range->min;
    o->kind = OPTION_RANGE;
    o->m_0e = b;
    o->m_10 = c;
    o->m_04 = 0;
}

static const int kVariantMode0[3]  = { 0, 1, 3 };       // 0x3900E0
static const int kVariantMode1[2]  = { 0, 1 };          // 0x3900EC
static const int kVariantMode23[1] = { 2 };             // 0x3900F4

template <class T> static inline T &At79590(void *base, int offset) { return *(T *)((char *)base + offset); }

// FUNCTION: 0x00079590 ?Func_79590@C_vt_003AC0F8@@
// The `profile` local must come before `region`: IsTrackOpen never uses its `this`, so the game keeps only a dead
// load and spill of g_profile in front of the random pick (h2l / h4l).
// Left/right on the selected row of the event-setup screen (this on the stack, ret 4): changes the
// row's value (wrapping), refreshes its item and, for the track row, rebuilds the track list.
void C_vt_003AC0F8::Func_79590()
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
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[row].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(row, *cur, g_fe_572104[type]);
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
        g_widgetMgr.m_w0B9C.SetItemEnabled(1, At79590<int>(p, 0x1E0) > 1);
        type = g_widgetMgr.m_w0B9C.Items()[1].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(1, At79590<int>(p, 0x6B8), g_fe_572104[type]);
    }
}

// FUNCTION: 0x00079880
// The second option is initialised by a whole InitChoice in each arm (m_0e 0 or 1): that keeps the game's
// jle diamond; a single conditional m_0e store is if-converted to setle (esc49_setcc).
// Sets the three-column options menu up (header, three options) and applies the three items' values.
void C_vt_003AC0F8::ShowMenuThreeCols(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x14A]);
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
    g_widgetMgr.m_w0B9C.Func_EF170(header, g_k398CC0,(const SMenuBody *)(p + 0x28));
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_w0B9C.SetItem(1, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6c0);
        g_widgetMgr.m_w0B9C.SetItem(2, on, g_fe_572104[type]);
    }
}

// FUNCTION: 0x00079a00
// The two-column variant of ShowMenuThreeCols (no third option, two items).
void C_vt_003AC0F8::ShowMenuTwoCols(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x14B]);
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
    g_widgetMgr.m_w0B9C.Func_EF170(header, g_k398CC0,(const SMenuBody *)(p + 0x28));
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_w0B9C.SetItem(1, on, g_fe_572104[type]);
    }
}

// FUNCTION: 0x00079b20
// The one-column variant of ShowMenuThreeCols for modes 2 and 3 (header text 0x14D, or 0x14E in mode 3):
// a single choice option, one item. Caller 0x78DD0 passes count 0.
void C_vt_003AC0F8::ShowMenuOneCol(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    switch (*(int *)(p + 0x20)) {
    case 2:
        goto plain;
    case 3:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x14E]);
        break;
    default:
    plain:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x14D]);
        break;
    }
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 1;
    InitChoiceInl((COption *)(p + 0x28), g_textBank->strings[0x2BB], p + 0x518, p[0x6b0], 0, 0);
    g_widgetMgr.m_w0B9C.Func_EF170(header, g_k398CC0,(const SMenuBody *)(p + 0x28));
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6bc);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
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
    count = 0;      // the pick counter reuses count: two variables would swap its stack slot with i (esc46)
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

// The region of a track id (CIdList::GetRegion 0x157630, first letter of its name) is TrackIdRegion in
// assets/trackregion.h (esc167 replaced this TU's private copy).

// FUNCTION: 0x00079db0
// Same as PickRandomTrackA but only counts/picks tracks of the given region.
// Callers 0x790E4, 0x79732. Returns the id in EDX:EAX (this-less, ret 4).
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
    count = 0;      // the pick counter reuses count: two variables would swap its stack slot with i (esc46)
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k398CC0 = 240.0f;                   // 0x00398CC0
extern const int g_optionTextIds[36] = {                 // 0x0039ED70
    1316, 1317, 1318, 1319, 1314, 1315, 1324, 1325, 1320, 1321, 1322, 1323, 1326, 1327, 1328, 1329, 1332, 1333, 1330,
    1331, 1338, 1339, 1340, 1341, 1334, 1335, 1336, 1337, 1346, 1347, 1344, 1345, 1342, 1343, 1348, 1349,
};
// ==== end of data ====
