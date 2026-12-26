// Front-end screens (config/tu_split.csv tu 178, 0x717B0-0x722C0: headers H1 H2 H3 H5 H4 H6 H7).
// Only small pieces are decompiled so far.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 190 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants190(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4E0.h"      // FeLobbyPageTextId (0xBCEF0)
#include "frontend/felobby.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB4C0.h"
#include "camera/cartables.h"
#include "game/raceobj.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SWStrArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

// esc694: g_feLobby 0x5560F0 IS g_widgetMgr.m_w61C0 (0x54FF30 + 0x61C0). This TU uses both views in one
// function (Slot0 0x71AF0), and two extern names are two objects in the whole-program link (one game address
// mapped to two of ours), so the lobby view goes through the widget manager here.
#define g_feLobby (*(CFeLobby *)&g_widgetMgr.m_w61C0)

#define g_gameMode IN_OBJECT(g_eventRequest, 0x4, int *)  // 0x00463AF4
#define g_fe_463AFC IN_OBJECT(g_eventRequest, 0xc, int *)  // 0x00463AFC
extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_fe_463C63 IN_OBJECT(g_eventRequest, 0x173, unsigned char *)  // 0x00463C63
#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[][18])  // 0x004CFAD4 (g_game+0x28934), 0x24 bytes per player
void FormatOneString(UTF16 *dst, const UTF16 *fmt, const UTF16 *const *arg);   // 0x72290 (below)
// esc66 (esc44 wrapper): called straight from the aligned bodies of Slot0 0x71AF0 and OpenCarShow 0x717B0,
// FeVehicleIndexInClass 0xBCA70's callee CIdList::CountOfClass 0x1574A0 lost EBX in the final link.
// h15d: the id by const reference (both words read next to the call as in the game; by value OpenCarShow scored 32, not 8).
static __forceinline int CarShowIndexInClass(const CgsID &id)
{
    return FeVehicleIndexInClass(id, false);
}
// esc527: the same wrapper with the SlotCar call inside it, so the `push 0` comes before the call
// (Slot0 0x71AF0: push 0 / mov ecx,0x5560F0 / call SlotCar / push edx / push eax).
static __forceinline int CarShowSlotIndexInClass(int slot)
{
    return FeVehicleIndexInClass(g_feLobby.SlotCar(slot), false);
}
static __forceinline void CarShowFillList(int cls, int mode, int sel, int n, bool f264, bool f265, int extra)
{
    g_widgetMgr.m_w61C0.Func_BD5E0(cls, mode, sel, n, f264, f265, extra);
}
static __forceinline void CarShowPageForward() { g_widgetMgr.m_w61C0.BeginPageForward(); }
static __forceinline void CarShowPageBack() { g_widgetMgr.m_w61C0.BeginPageBack(); }

#include "frontend/C_vt_003AB578.h"

#include "frontend/flowscreens.h"
#include "assets/idlist.h"
#include "frontend/feheap.h"
#include "audio/soundmgr.h"             // g_soundMgr.m_musicMode 0x00411BE4 (set to 4 when a car screen opens; f42o)
void __fastcall FeSetScreenHeader(int mode, CgsID id);

// esc59 (esc44 wrapper): OpenCarShow holds an aligned object, and a direct call from it into
// FeSetScreenHeader 0x71F30 took EBX away as a parameter register below it (R11/esc57), moving WStrFormat
// 0x1B2FF0's arg4 off EBX and costing FormatOneString 0x72290 its match (p559). Called through this wrapper
// (no aligned object) the subtree keeps its conventions.
static __forceinline void CallSetScreenHeader(int mode, CgsID id)
{
    FeSetScreenHeader(mode, id);
}

// g7: the backdrop colour copy. The game calls CVec4::operator= (0x116A0) out of line at 0x717b0's copy; written
// in OpenCarShow's own body the operator's aligned temporary made OpenCarShow an aligned holder (esc570), which put
// CB3CarViewComponent::Func_BFCB0 0xBFCB0's `this` (EBX in the game) on the stack in the whole-program link. The
// call-free helper keeps the temporary out of the body (the moviegains.cpp CopyVec4 form, esc254).
#pragma inline_depth(0)
static inline void CarShowCopyVec4(CVec4 &dst, const CVec4 &src) { dst = src; }
#pragma inline_depth()

// The car-show screen's fields OpenCarShow writes (C_vt_003AC044 in screenmgr.h names only +0x10 and +0x35).
struct CCarShowState
{
    void *vptr;                         // +0x00
    int m_04;
    int m_08;
    int m_0C;
    CgsID m_owner;                     // +0x10 the lobby car shown (0 = none)
    int m_18;
    int m_class;                        // +0x1C car class (9 = the event's car)
    int m_shownClass;                   // +0x20
    int m_shownIndex;                   // +0x24 index in the class
    int m_28;
    int m_flags;                        // +0x2C prompt flags
    int m_pageBase;                     // +0x30
    bool m_one;                         // +0x34
    bool m_35;                          // +0x35 the help text is stale
    char m_36[2];
};

// w49z 118 -> 90: the three field stores of the prologue in the order class, owner, one (the game's loads: owner.hi -> ESI, owner.lo -> EAX,
// one -> CL, shade -> EDI; the old order one, class, owner homed them in ECX/EDX/AL and put the helpMode zero in a register) and
// `int helpMode = 0` declared before `s->m_35 = true` (the game's `mov [esp+0x14],0` before the [ebx+0x35] store). Tried: owner,
// one, class (118); owner, class, one (99); m_layers[layer+1] store first (82 by row count but the stores' order is then wrong:
// the game stores +2 first); a second m_layer read (98); class/index loaded before the stores (131). Left (90): the layer block
// (game movsx into ECX, `lea esi,[ecx+2]; lea eax,[ecx+1]` both before the table reload, ours EAX / `lea ecx,[eax+2]` / `inc eax`);
// FeVehicleIndexInClass(owner) after the class stores (game lo in ECX, then the stores, then hi in EAX, `push 0` after the loads;
// ours hi first, `push 0` first); the Func_BD5E0 argument registers; and `mov al,1` between the last cmp and je: the game returns
// true in AL, no caller reads it (0x66B62, 0x6E046 pop and ret), but flow_019.drv.cpp (not ours to edit) defines a void stand-in
// with this signature, so include/frontend/flowscreens.h cannot change to bool without breaking that harness.
// w49ak 90 -> 80: the layer indices as two locals read from m_layer (`lo = m_layer + 1`, `hi = m_layer + 2`, declared before the fader
// stores, as C_vt_003ABE6C / flow_003 write them): movsx goes to ECX as in the game. Left: the game keeps hi in ESI (`lea esi,[ecx+2];
// lea eax,[ecx+1]`, the table load into ECX BEFORE the m_64 store, `shl esi,4` just before its store); ours `lea eax,[ecx+1]; add ecx,2`,
// table in EDX after the m_64 store, `shl ecx,4` early (declaration order of lo/hi and `layer+2` first: same code). Tried, no gain:
// `CgsID id = s->m_owner` for the CarShowIndexInClass call (the game loads the lo word into ECX before the class stores, hi after, `push 0`
// after both; ours hi first, `push 0` first: unchanged). The Func_BD5E0 loads: the game reads m_class AFTER the `mov [ebx+0x24],idx`
// store, ours hoists it above the idx pushes.
// The first entry of the list's shown page.
static __forceinline int CarShowPageBase()
{
    if (g_feLobby.m_234 == 4 && (g_feLobby.m_state == 3 || g_feLobby.m_state == 4))
        return *(int *)((char *)&g_widgetMgr.m_w61C0 + 0x24C);   // 0x55633C
    return g_widgetMgr.m_w61C0.m_count;                         // 0x556338
}

// The car the view shows (0 = none) and its lobby slot.
static __forceinline void CarShowSetCar(CgsID id, int slot)
{
    g_widgetMgr.m_w60C0.m_vehicle = id;
    g_widgetMgr.m_w60C0.m_a0 = (char)slot;
    g_widgetMgr.m_w60C0.m_e8 = 0;
}

// FUNCTION: 0x000717b0 OpenCarShow
// h15d 32 -> MATCH: the id passed to CarShowIndexInClass by const reference (32 -> 8), the class stored through one chained
// assignment (8 -> 6), CB3CarViewComponent::Open called whole in each arm instead of once with a flag local (-> 0).
// History (the "Left" lists below are all solved): h13d 80 -> 37: the page base and the shown car set by two inlined helpers, the fader's
// layer indices read before its stores, the shown class stored first, the list's index read back from the member (~870 forms
// climbed). w49z 90; w49w 371 -> 118, 237 insns = the game's: the harness conventions are the game's now (w49t), so the
// body was re-tuned: CarShowFillList gets isTeam / flag plain (the `!= 0` made setne/test pairs the game does not have: 371 -> 318);
// the screen's fields through a file-local CCarShowState overlay instead of `int &` references into one raw pointer (the
// references alias, so VC re-read cls / owner after every store; members let it forward: 180 -> 120); the owner tests read
// the stored member (s->m_owner, the game's [ebx+0x10]) not the parameter (318 -> 299); the cls != 9 arm before the cls == 9
// arm (299 -> 226); flags stored as two constants (`if (one) flags = 0x4000001; else ..`) then `|=` in an if/else (not `?:`: the
// game's hoisted `mov esi,4` is reused by the final g_soundMgr.m_musicMode test); `notOwner` = false in the owner arm, true in the others
// (the game's `xor cl,cl` / `mov cl,1`, no test/sete). Left (118): register homes in the prologue (the game reads owner.hi
// into ESI first and keeps shade in EDI, ours reads `one` first); the helpMode zero store (game imm, ours the shared zero
// register); the Func_BD5E0 argument loads (the game loads cls after the shownIndex store, ours hoists it); FeVehicleIndexInClass(owner)
// reads lo first in the game; the `mov al,1` return value (the game returns true, the header says void: not changeable from here).
// Tried and dropped: top/mid index locals for the layer block (same), helpMode declared first (130). Older f8a (431): the Open block as 0x72600's lo/hi
// form is also 431 and gives `lea eax,[ecx+1]; add ecx,2`; the game has `lea esi,[ecx+2]; lea eax,[ecx+1]`. The MVP draft's template is CExtrasCredits::Show 0x80BD0.
// The car-show screen (g_screenMgr+0x2B8): becomes the current screen, sets up the backdrop fader, the
// header, the car list (CB3CarouselComponent::Func_BD5E0) and the car stats; `owner` (a lobby car) picks the
// class from the car, otherwise `shade` is the class (9 = the event's car, given by `car`).
bool __stdcall OpenCarShow(CCarShowView *screen, int shade, CgsID owner, bool isTeam, bool flag, bool one,
                           CgsID car, int colour)
{
    SetCurrentScreen(screen);
    CCarShowState *s = (CCarShowState *)screen;
    s->m_class = shade;
    s->m_owner = owner;
    int helpMode = 0;
    s->m_35 = true;
    s->m_one = one;
    CallSetScreenHeader(shade, owner);
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 0xB;
    fader.m_fade = -1.0f;               // b3x: 0x71867 stores +0x5C (0x54FF8C) before +0x60
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    g_widgetMgr.m_w0000.m_handle = 0;
    CarShowCopyVec4(*(CVec4 *)((char *)&g_widgetMgr.m_w0000 + 0x10), ((const CVec4 *)&g_feFade)[0x11]);   // 0x557990
    g_widgetMgr.m_w0000.FadeTo(-1.0f);
    g_widgetMgr.m_w0000.Func_BA1C0(-1.0f);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0D08.Func_C9F50();
    if (s->m_owner != 0) {
        s->m_shownClass = s->m_class = GetVehicleClass(s->m_owner);
        s->m_shownIndex = CarShowIndexInClass(s->m_owner);
        CarShowFillList(s->m_shownClass, s->m_class, s->m_shownIndex, s->m_shownIndex, isTeam, flag, colour);
        g_widgetMgr.m_w60C0.Func_BFCB0(false, false);
    } else if (s->m_class != 9) {
        helpMode = 3;
        if (s->m_shownClass != s->m_class) {
            s->m_shownClass = s->m_class;
            s->m_shownIndex = 0;
        }
        CarShowFillList(s->m_shownClass, s->m_class, -1, s->m_shownIndex, isTeam, flag, colour);
        g_widgetMgr.m_w60C0.Func_BFCB0(false, true);
    } else {
        helpMode = 0xF;
        if (car != 0) {
            s->m_shownClass = GetVehicleClass(car);
            s->m_shownIndex = CarShowIndexInClass(car);
        }
        CarShowFillList(s->m_shownClass, 9, -1, s->m_shownIndex, isTeam, flag, colour);
        g_widgetMgr.m_w60C0.Func_BFCB0(false, true);
    }
    g_widgetMgr.m_w6428.Open(s->m_owner != 0);
    s->m_pageBase = CarShowPageBase();
    int sel = g_feLobby.m_selected;
    CgsID slotCar = g_feLobby.SlotCar(sel);
    if (slotCar != 0) {
        CarShowSetCar(slotCar, g_feLobby.SlotIndex(sel));
    } else {
        CarShowSetCar(0, 0);
    }
    g_widgetMgr.m_w60C0.m_ec = 0.0f;
    s->m_08 = 0;
    s->m_0C = 0;
    s->m_28 = 0;
    if (s->m_one)
        s->m_flags = 0x4000001;
    else
        s->m_flags = 0x4000000;
    if (s->m_owner != 0)
        s->m_flags |= 0x10;
    else
        s->m_flags |= 4;
    if (shade == 9 || owner == 0)
        s->m_flags |= 0x100;
    g_widgetMgr.m_w0D80.Func_D4700(PromptMask(s->m_flags, 0), helpMode);
    if (g_soundMgr.m_musicMode != 4)
        g_soundMgr.m_musicMode = 4;
    return true;
}

// Layout of the lobby screen (C_vt_003AC044) as 0x71AF0 uses it.
struct SLobbyScreenView
{
    char             m_00[8];
    unsigned __int64 slotCar;           // +0x08 the car at the cursor
    unsigned __int64 id;                // +0x10
    int              player;            // +0x18 (0 or -1: any pad; the low byte is the pad index)
    char             m_1c[4];
    int              page;              // +0x20
    int              vehicleIndex;      // +0x24
    int              slotIndex;         // +0x28
    char             m_2c[4];
    int              count;             // +0x30
    bool             canBack;           // +0x34
};

// FUNCTION: 0x00071af0 ?Slot0@C_vt_003AC044@@UAEXXZ (matched esc527: the pad index is an int passed as (char); the SlotCar call inside the FeVehicleIndexInClass wrapper (its `push 0` before the SlotCar call) with the real body in the harness; the A68/flag/timer/phase stores in the game's order; `count <= 0` returns; the harness lays g_feLobby at g_widgetMgr+0x61C0 as in the game)
// The lobby screen's per-frame step: back leaves (remembering the page and vehicle), accept picks the
// car under the cursor, the d-pad moves the cursor, steps or pages the list.
void C_vt_003AC044::Slot0()
{
    CONV_ALIGN_NEED();
    SLobbyScreenView *s = (SLobbyScreenView *)this;
    int player = 0;
    if (g_feFade.m_phase != 5)
        return;
    if (!g_game.input.ActivePadsConnected())
        return;
    if (s->player != 0)
        player = -1;
    if (s->canBack && g_game.input.MenuBack((char)player)) {
        if (g_widgetMgr.m_w61C0.EntryFlag(g_feLobby.m_selected)) {
            s->page = g_widgetMgr.m_w61C0.m_page;
            s->vehicleIndex = CarShowSlotIndexInClass(g_feLobby.m_selected);
        }
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            bool enabled = g_sfx.m_enabled;
            g_sfx.m_backStarted = true;
            if (enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (s->count <= 0)                  // esc527 behaviour fix: no entries = no cursor input (0x71C20 jle to the epilogue)
        return;
    {
        Func_720B0();
        if (g_game.input.MenuAccept((char)s->player)) {
            s->slotCar = g_feLobby.SlotCar(g_feLobby.m_selected);
            s->slotIndex = g_feLobby.SlotIndex(g_feLobby.m_selected);
            if (s->slotCar != 0) {
                int sel = g_feLobby.m_selected;
                if (s->id != 0 || g_widgetMgr.m_w61C0.EntryFlag(sel)) {
                    if (g_widgetMgr.m_w61C0.EntryFlag(sel)) {
                        s->page = g_widgetMgr.m_w61C0.m_page;
                        s->vehicleIndex = CarShowSlotIndexInClass(g_feLobby.m_selected);
                    }
                    g_feFade.m_result = 0;
                    g_feFade.m_startFlag = false;
                    g_feFade.m_timer = g_feFadeDuration;
                    g_feFade.m_phase = 3;
                    g_feFade.m_pad = g_game.input.m_b38;
                    if (!g_sfx.m_started) {
                        bool enabled = g_sfx.m_enabled;
                        g_sfx.m_started = true;
                        if (enabled)
                            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
                        else
                            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
                    }
                    return;
                }
            }
        }
    }
    int moved = -1;
    if (g_game.input.MenuUp((char)s->player) && g_widgetMgr.m_w61C0.CanStepBack()) {
        g_widgetMgr.m_w61C0.BeginStepBack();
        moved = g_feLobby.m_selected;
        g_sfx.Func_141400();
    }
    if (g_game.input.MenuDown((char)s->player) && g_widgetMgr.m_w61C0.CanStepForward()) {
        g_widgetMgr.m_w61C0.BeginStepForward();
        moved = g_feLobby.m_selected;
        g_sfx.Func_141400();
    }
    if (g_game.input.MenuLeft((char)s->player) && g_widgetMgr.m_w61C0.CanPageBack()) {
        CarShowPageBack();
        moved = g_feLobby.m_selected;
        g_sfx.Func_141400();
    }
    if (g_game.input.MenuRight((char)s->player) && g_widgetMgr.m_w61C0.CanPageForward()) {
        CarShowPageForward();
        moved = g_feLobby.m_selected;
        g_sfx.Func_141400();
    }
    if (g_game.input.MenuPressed19((char)s->player) && FeLobbyCursorHasVariants()) {
        int sel = g_feLobby.m_selected;
        g_feLobby.NextVariant();
        g_widgetMgr.m_w60C0.SetSlotFlag(g_feLobby.SlotIndex(sel));
        g_sfx.Func_142450();
    }
    if (moved >= 0) {
        unsigned __int64 car = g_feLobby.SlotCar(moved);
        if (car != 0 && g_widgetMgr.m_w61C0.EntryFlag(moved))
            g_widgetMgr.m_w60C0.SetSelection(car, g_feLobby.SlotIndex(moved));
        else
            g_widgetMgr.m_w60C0.SetSelection(0, 0);
    }
}

// FUNCTION: 0x00071f10
// Closing the car-show screen (vtable slot 1): releases the car stats widget and the lobby target.
void C_vt_003AC044::Slot1()
{
    g_widgetMgr.m_w60C0.Release();
    g_widgetMgr.m_w6428.Release();
}

// FUNCTION: 0x00071f30 ?FeSetScreenHeader@@YIXH_K@Z
// f40b: matched by FormatOneString's parameter DECLARATION order (dst, fmt, arg). The callee's registers are the
// same for every order (arg EAX, fmt ECX, dst EDX), but the caller's set-up follows the declaration order: with
// (dst, arg, fmt) / (arg, dst, fmt) the fmt load took EAX and was copied to ECX after the heap store (30-36);
// (fmt, dst, arg) matches too, (fmt, arg, dst) scores 6, (arg, fmt, dst) 36.
// Sets the page header text (widget g_widgetMgr+0xA98, style 0xE) for the screen opened with `mode`
// and `id` (Show 0x717B0 stores both): a lobby page title when an id is given, else a per-mode text.
void __fastcall FeSetScreenHeader(int mode, CgsID id)
{
    switch (g_gameMode) {
    case 0:
    {
        int textId = 0x16A;
        if (id != 0)
            textId = FeLobbyPageTextId(mode);
        else if (mode != 9) {
            switch (mode) {
            case 0: textId = 0xA7F; break;
            case 1: textId = 0xA80; break;
            case 2: textId = 0xA81; break;
            case 3: textId = 0xA82; break;
            case 4: textId = 0xA83; break;
            case 5: textId = 0xA84; break;
            case 6: textId = 0xA85; break;
            }
        }
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[textId]);
        break;
    }
    case 2:
        if (g_fe_463AFC == 4) {
            if (g_fe_463C63) {
                g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x16A]);    // [bank+0x5A8] at 0x71F4D (was 0x1EA, "From The Ashes")
            } else {
                const UTF16 *arg = g_textBank->strings[0x2F4 + g_eventRequest.m_30];
                const UTF16 *fmt = g_textBank->strings[0x9CE];
                UTF16 *dst = g_feFade.m_strings.m_next;
                g_feFade.m_strings.m_next += 0x29;
                FormatOneString(dst, fmt, &arg);
                g_widgetMgr.m_w0A98.SetText(0xE, dst);
            }
        } else {
            const UTF16 *fmt = g_textBank->strings[0x9CE];
            UTF16 *dst = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x29;
            SWStrArg a;
            a.buf[0] = 0;
            a.text = g_playerNames[g_eventRequest.m_30 % 2];
            WStrFormat(dst, fmt, a.text ? a.text : a.buf, 0, 0, 0);
            g_widgetMgr.m_w0A98.SetText(0xE, dst);
        }
        break;
    default:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x16A]);    // "SELECT CAR": mov edx,[ecx+0x5A8] (0x71F50); was 0x1EA
        break;
    }
}

// FUNCTION: 0x000720b0
// f42i 106 -> MATCH: the cursor entry's flag is read as `m_entriesX[m_w61C0.m_pos]` in EACH arm (the game loads
// m_pos inside both arms, `mov edx,[0x556334]` twice: EntryFlag 0xBEAE0 expanded with the member as its argument),
// not through a `sel` local loaded once above the test. The one hoisted load held ECX across the arms, which moved
// the m_id pair to EDX:EBX and cost `flags` its register (it sat on the stack, frame 0x14 for the game's 0xc);
// esc506's "flags spilled" was this. Earlier: the 0x100 bit test as `flags == 0` first, the compare `mask == next`.
// Refreshes the prompt-button overlay (g_widgetMgr+0xD80) for the lobby list cursor: the arrow, page and
// accept bits of its flag mask and the help text under the cursor; nothing while the lobby is busy.
void C_vt_003AC044::Func_720B0()
{
    if (g_widgetMgr.m_w61C0.m_state != 0) {
        m_35 = true;
        return;
    }
    if (m_35) {
        if (m_id == 0) {
            g_widgetMgr.m_w0D08.Release();
            int sel = g_widgetMgr.m_w61C0.m_pos;
            if (!g_widgetMgr.m_w61C0.EntryFlag(sel)) {
                int car = FindCarIndex(((CFeLobby *)&g_widgetMgr.m_w61C0)->SlotCar(sel));
                int textId = car > -1 ? g_carNameIds[car] : 0x4EA;
                g_widgetMgr.m_w0D08.SetHelpOne(g_textBank->strings[textId], 0, krPopupTop);
            } else {
                g_widgetMgr.m_w0D08.Func_C9F50();
            }
        }
        m_35 = false;
    }
    CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
    unsigned __int64 mask = w.Raw<unsigned __int64>(0x10);
    int old = w.Raw<int>(0x18);
    int flags = 0;
    if (g_widgetMgr.m_w61C0.m_state == 0) {
        if (g_widgetMgr.m_w61C0.m_pos < g_widgetMgr.m_w61C0.m_count - 1)
            flags = 2;
        if (g_widgetMgr.m_w61C0.m_pos > 0)
            flags |= 1;
    }
    if (g_widgetMgr.m_w61C0.CanPageForward())
        flags |= 8;
    if (g_widgetMgr.m_w61C0.m_mode == 9 && g_widgetMgr.m_w61C0.m_state == 0 && g_widgetMgr.m_w61C0.m_page > 0)
        flags |= 4;
    unsigned __int64 next = mask;
    if (FeLobbyCursorHasVariants())
        next |= 0x4000000;
    else
        next &= ~0x4000000ui64;
    if (m_id == 0) {
        // EntryFlag(m_pos) expanded: m_pos is read in each arm (no `sel` local: see the note above)
        unsigned char flag;
        if (g_widgetMgr.m_w61C0.m_234 == 4 && (g_widgetMgr.m_w61C0.m_state == 3 || g_widgetMgr.m_w61C0.m_state == 4))
            flag = g_widgetMgr.m_w61C0.m_entriesB[g_widgetMgr.m_w61C0.m_pos].flag;
        else
            flag = g_widgetMgr.m_w61C0.m_entriesA[g_widgetMgr.m_w61C0.m_pos].flag;
        if (!flag) {
            next &= ~0x14ui64;
            goto flagsDone;
        }
    }
    if (m_id != 0)
        next |= 0x10;
    else
        next |= 4;
flagsDone:
    if (flags == 0)
        next &= ~0x100ui64;
    else
        next |= 0x100;
    if (mask == next && old == flags)
        return;
    if (w.m_active)
        w.Release();
    w.Func_D4700(next, flags);
}

// FUNCTION: 0x00072290
// Formats `fmt` with one string argument (*arg, or an empty string when it is null) into dst.
void FormatOneString(UTF16 *dst, const UTF16 *fmt, const UTF16 *const *arg)
{
    SWStrArg a;
    a.buf[0] = 0;
    a.text = *arg;
    WStrFormat(dst, fmt, a.text ? a.text : a.buf, 0, 0, 0);
}
