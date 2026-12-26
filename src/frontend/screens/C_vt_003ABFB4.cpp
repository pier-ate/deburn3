// Front-end screen C_vt_003ABFB4 (config/tu_split.csv tu 219, 0x809D0-0x80DE0, no .CRT$XCU
// segment; g_screenMgr+0xFF8): a menu with a < name > selector (the C_vt_003AB568 widget at
// g_widgetMgr+0x6EF0) that cycles through tracks or vehicles, and a list widget (+0x5B58) that is
// rebuilt for the shown entry.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 221 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants221(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/flowscreens.h"       // CExtrasCredits
#include "frontend/felobby.h"           // g_feLobby
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // RawAt
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/C_vt_003AB568.h"
#include "gamemodes/modec.h"
#include "core/textbank.h"

// ---- screens_020.cpp until q2x (tools/filemerge.py) ----
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C

// The detail screen's two stored choices (+0x04 mode, +0x08 index into the list).
// MERGE ITEM: name them in CDetailView (flowscreens.h).
static inline int &DetailMode(CDetailView *s) { return ((int *)s)[1]; }
static inline int &DetailIndex(CDetailView *s) { return ((int *)s)[2]; }

// Sets the preview widget up for the id the list widget has selected (tracks, vehicles or nothing).
static __forceinline void PickSetup(int first)
{
    int lo, hi;
    switch (g_widgetMgr.m_w6EF0.m_mode) {
    case 1:
    case 2: {
        int idx = g_widgetMgr.m_w6EF0.m_index;
        lo = ((int *)g_widgetMgr.m_w6EF0.m_vehicles)[idx * 2];
        hi = ((int *)g_widgetMgr.m_w6EF0.m_vehicles)[idx * 2 + 1];
        break;
    }
    default:
        lo = 0;
        hi = 0;
        break;
    case 0: {
        int idx = g_widgetMgr.m_w6EF0.m_index;
        lo = ((int *)g_widgetMgr.m_w6EF0.m_tracks)[idx * 2];
        hi = ((int *)g_widgetMgr.m_w6EF0.m_tracks)[idx * 2 + 1];
        break;
    }
    }
    g_widgetMgr.m_w5B58.Setup(first, lo, hi, 0, 1, 0);
}

// FUNCTION: 0x00080730 OpenDetail
// Opens the detail screen for a choice: mode 0 = tracks, 1 and 2 = vehicles. Fills the list widget
// with the id picked in the list widget (tracks, vehicles or nothing) and shows its caption.
bool __stdcall OpenDetail(CDetailView *screen, int a, int b)
{
    SetCurrentScreen(screen);
    int style = 12;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w6EF0.Init(a, b, 0);
    DetailMode(screen) = a;
    DetailIndex(screen) = b;
    switch (a) {
    case 1:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0xA40 / 4]);
        break;
    case 2:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0xA74 / 4]);
        break;
    case 0:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x3278 / 4]);
        style = 15;
        break;
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x101, style);
    // matching: the flag is read from a by-value copy of the pick widget (the copy itself is optimised
    // away); reading g_widgetMgr.m_w5B58.m_active directly, or into a bool local, scores 11 (screen and
    // a swap their home registers)
    C_vt_003AB520 pick = g_widgetMgr.m_w5B58;
    if (pick.m_active != 0)
        g_widgetMgr.m_w5B58.Release();
    switch (DetailMode(screen)) {
    case 2:
        PickSetup(2);
        return true;
    case 1:
        PickSetup(1);
        return true;
    case 0:
        PickSetup(0);
        break;
    }
    return true;
}
// ---- end of it ----

// m8w (as C_vt_003AC044.cpp, esc694): g_feLobby 0x5560F0 IS g_widgetMgr.m_w61C0. Show uses both views, and two extern
// names are two objects in the whole-program link, so the lobby view goes through the widget manager here.
#define g_feLobby (*(CFeLobby *)&g_widgetMgr.m_w61C0)

// FUNCTION: 0x000809d0 ?Slot0@C_vt_003ABFB4@@UAEXXZ
// Per-frame update (phase 5 only): back leaves, left/right step the selector and rebuild the list
// for the screen's mode (+0x04), up/down move the list's highlight.
void C_vt_003ABFB4::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    CgsID id;
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_phase = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuLeft(0)) {
        if (g_widgetMgr.m_w5B58.m_active)
            g_widgetMgr.m_w5B58.Release();
        if (--g_widgetMgr.m_w6EF0.m_index < 0)
            g_widgetMgr.m_w6EF0.m_index = g_widgetMgr.m_w6EF0.m_count - 1;
        id = g_widgetMgr.m_w6EF0.Refresh();
    } else if (g_game.input.MenuRight(0)) {
        if (g_widgetMgr.m_w5B58.m_active)
            g_widgetMgr.m_w5B58.Release();
        id = g_widgetMgr.m_w6EF0.Next();
    } else {
        if (g_game.input.MenuUp(0)) {
            g_widgetMgr.m_w5B58.SelectPrev();
            return;
        }
        if (g_game.input.MenuDown(0))
            g_widgetMgr.m_w5B58.SelectNext();
        return;
    }
    switch (RawAt<int>(this, 4)) {
    case 2:
        g_widgetMgr.m_w5B58.Setup(2, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_w5B58, 0x64), 0, 0);
        break;
    case 1:
        g_widgetMgr.m_w5B58.Setup(1, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_w5B58, 0x64), 0, 0);
        break;
    case 0:
        g_widgetMgr.m_w5B58.Setup(0, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_w5B58, 0x64), 0, 0);
        break;
    }
}

// FUNCTION: 0x00080BB0 ?Slot1@C_vt_003ABFB4@@UAEXXZ
// Releases the list widget again if it is active (tail jump to its Release).
void C_vt_003ABFB4::Slot1()
{
    if (g_widgetMgr.m_w5B58.m_active)
        g_widgetMgr.m_w5B58.Release();
}

// esc66 (esc44 wrapper): called straight from Show's aligned body, Func_BD5E0 0xBD5E0's callee
// CIdList::CountOfClass 0x1574A0 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline void CreditsFillList()
{
    g_widgetMgr.m_w61C0.Func_BD5E0(0, 9, -1, 0, true, true, 0);
}

// The fields of C_vt_003ABF5C that Show writes.
struct CExtrasCreditsState
{
    void *vptr;                         // +0x00
    int   m_pageBase;                   // +0x04 first entry of the shown page
    int   m_08, m_0C;
    bool  m_10;                         // +0x10
};

// The first entry of the lobby list's shown page: +0x24C in the in-race states, +0x248 (the count) otherwise.
static __forceinline int CreditsPageBase()
{
    if (g_feLobby.m_234 == 4 && (g_feLobby.m_state == 3 || g_feLobby.m_state == 4))
        return RawAt<int>(&g_feLobby, 0x24C);
    return RawAt<int>(&g_feLobby, 0x248);
}

// The game calls CVec4's operator= (0x116A0) out of line here.
#pragma inline_depth(0)
static __forceinline void CreditsCopyTint(CVec4 &dst, const CVec4 &src) { dst = src; }
#pragma inline_depth()

// The car the view shows.
static __forceinline void CreditsSetCar(CgsID car, int index)
{
    g_widgetMgr.m_w60C0.m_vehicle = car;
    g_widgetMgr.m_w60C0.m_a0 = (char)index;
    g_widgetMgr.m_w60C0.m_e8 = 0;
}

// FUNCTION: 0x00080BD0 ?Show@CExtrasCredits@@
// m8w 16 -> MATCH: a BLOCK_BORDER BEHIND the two mode stores (alone 8): the stores sank because the block ran on to the
// next call; with the layer read behind the current-screen store (0x89DC0's order) and `hi` in equal arms: 0.
// History before the match (m2c 16 unchanged: the 0x55927F and phase
// stores volatile with m_active or m_0B volatile 6, only `shl ecx,4` then stands one row off; not kept. i1d first harness build 159 -> 16: SetCurrentScreen,
// operator= out of line, the page base and the car set-up as inlined helpers. Left: the clears of 0x55927F and the phase
// store stand among the widget's stores in ours, in front of them in the game. k2s 16 kept, about 60 forms: every order
// of SetCurrentScreen's stores, AssignRef on any of them or on the widget's, an inlined open helper: all 16; the shared
// OpenBackground (backgroundopen.h) 52, the layer read later or once 39-84. k4s, not kept: the 0x55927F, phase and
// m_active stores all volatile 6 (then only `shl ecx,4` stands one row late), any two of them 8, one 16)
// The credits screen of the extras menu (g_screenMgr+0x1078, 0x55A408): becomes the current screen, shows
// the title and lobby widgets and fills in the selected lobby slot's car.
bool CExtrasCredits::Show()
{
    CExtrasCreditsState *s = (CExtrasCreditsState *)this;
    // SetCurrentScreen(this), written out: the backdrop's layer is read in the middle of it.
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    int layer = g_widgetMgr.m_w0000.m_layer;
    int lo = layer + 1;
    int hi = lo ? layer + 2 : layer + 2;        // matching: the equal arms emit nothing (`add ecx,2` one row up)
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    // CB3BackgroundComponent::Open (0xB9620), mode 11, expanded.
    g_widgetMgr.m_w0000.m_64 = g_feFade.m_19fd;
    g_widgetMgr.m_w0000.m_active = true;
    g_widgetMgr.m_w0000.m_0B = false;
    g_widgetMgr.m_w0000.m_style = 0xB;
    g_widgetMgr.m_w0000.m_fade = -1.0f;
    g_widgetMgr.m_w0000.m_fadeTime = -1.0f;
    g_widgetMgr.m_w0000.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    BLOCK_BORDER(b80bd0)        // matching: no instruction; the screen's stores above keep their place in front of the backdrop's
    g_widgetMgr.m_w0000.m_handle = 0;
    CreditsCopyTint(RawAt<CVec4>(&g_widgetMgr.m_w0000, 0x10), g_feFade.m_white);
    g_widgetMgr.m_w0000.FadeTo(-1.0f);
    g_widgetMgr.m_w0000.Func_BA1C0(-1.0f);
    g_widgetMgr.m_w0D80.Func_D4700(0x101, 0xF);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1B3]);
    CreditsFillList();
    g_widgetMgr.m_w60C0.Func_BFCB0(false, true);     // 0xBFCB0 (ebx=this, al, cl): name unknown
    g_widgetMgr.m_w0D08.Func_C9F50();
    s->m_10 = true;
    s->m_pageBase = CreditsPageBase();
    int sel = g_feLobby.m_selected;
    CgsID car = g_feLobby.SlotCar(sel);
    if (car != 0)
        CreditsSetCar(car, g_feLobby.SlotIndex(sel));
    else
        CreditsSetCar(0, 0);
    g_widgetMgr.m_w60C0.m_ec = 0.0f;
    s->m_08 = 0;
    s->m_0C = 0;
    return true;
}
