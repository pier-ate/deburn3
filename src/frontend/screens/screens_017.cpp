// Front-end screens (config/tu_split.csv tu 214, 0x7CF30-0x7E660, .CRT$XCU segment 200: headers
// H1 H2 H3 H5 H4 H6). Only a few small members are decompiled so far.
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screens_017.h"
#include "frontend/widgetmgr.h"
#include "frontend/fescreen.h"
#include "frontend/screens_016.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "game/savegame.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "game/raceobj.h"
#include "score/scoremessage.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "frontend/menuflow.h"
#include <string.h>

// The fixed profile blocks the loader refreshes (see savegame.cpp): g_vehicleUnlocked is the
// first byte of g_records.
struct SRecordHead { char data[0x162]; };
extern bool g_profileCopyB[];  // 0x0044D4B8
#define g_recordsShown IN_OBJECT(g_profileCopyB, 0, SRecordHead *)  // 0x0044D4B8

extern int g_saveSpaceNeeded;           // 0x0044CB14 (profile block)
extern int g_saveSpaceFree;             // 0x0044CB18
void ShowPrompt6Off();                  // 0x00080170 (screens_019)
void HideHintWidget();                  // 0x00080270 (screens_019)

#define PROFILE_PROMPT(IDX)     g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[IDX], 1, 0);     if (g_widgetMgr.m_w0D80.m_active)         g_widgetMgr.m_w0D80.Release();     g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);     return;
// FUNCTION: 0x0007d8b0
// Opens the prompt for a profile/save menu state (mode=EDI, screen=ESI): the hint widget text and
// the prompt box for each of the 16 modes.
__declspec(noinline) void FeProfileMenuSetup(int mode, C_vt_003ABEF4 *screen)
{
    int &state = *(int *)((char *)screen + 4);
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    int value;
    switch (mode) {
    case 1:
        PROFILE_PROMPT(0x2310 / 4)
    case 6:
        PROFILE_PROMPT(0x22F0 / 4)
    case 10:
        PROFILE_PROMPT(0x218 / 4)
    case 7:
        PROFILE_PROMPT(0x22F4 / 4)
    case 0:
        g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x2304 / 4], 0, 0);
        HideHintWidget();
        return;
    case 3:
        g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x2300 / 4], 0, 0);
        HideHintWidget();
        return;
    case 4:
        g_widgetMgr.m_w68F0.Func_D0890(false, 2, g_textBank->strings[0x22EC / 4], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
        *((char *)&g_menuFlow + 0x4D1) = 0;
        *((char *)&g_menuFlow + 0x4D2) = 0;
        return;
    case 5:
        g_widgetMgr.m_w68F0.Func_D0890(false, 2, g_textBank->strings[0x22B8 / 4], 0, 0);
    case 12:
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
        return;
    case 8:
        PROFILE_PROMPT(0x22F8 / 4)
    case 9:
        g_saveSpaceFree = g_saveDevice.m_freeClusters;
        value = g_saveSpaceNeeded - g_saveSpaceFree;
        FormatInt(&value, *(UTF16 **)((char *)screen + 0xC), g_textBank->strings[0x214 / 4]);
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, *(const unsigned short **)((char *)screen + 0xC), 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
        return;
    case 14:
        g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x220 / 4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        if (state == 0x12)
            g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
        else
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
        return;
    case 15:
        g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x22E0 / 4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        if (state == 0x12) {
            g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
            return;
        }
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
        return;
    default:
        return;
    }
}

// FUNCTION: 0x0007dbd0 ?FeProfileMenuKey@@YAXPAVC_vt_003ABEF4@@H@Z
// (formerly not matching: esc272 matched it by writing case 6/0x34's state=9 through the screen pointer instead of the `state` reference. Older notes: score 6 (esc261: case 6/0x34 reads the slot byte in the store expression, no local: DL like the game, 14 -> 6; left: our load is scheduled after the state=9 store, the game's before it; with the store statement first the load is first too but the g_options store then precedes the state store (6); a `char slot` local gives the right order but AL (14); `(char)SProfileScreenView::m_1c` read same 6). Before: score 14 (was 42; esc260 from ddc): only the case 6/0x34 slot byte goes through AL where the game uses DL (one byte shorter store, so later branch offsets shift by 1). The arms end in `break` rather than `return`: that, with the driver's 14 constant-key call sites, lets the compiler cross-jump state 5's copy of the 0x31 block into case 0's, the game's `jmp 0x7dc09`. Tried for DL (ddc + esc260): no local (DL, but the load moves below the state store), unsigned char/bool local, an int local narrowed at the store, statement orders, mode first. Older notes: tried: goto into the 0x31 label (compiler moves the shared block to the end and hoists state=2), goto to a shared close-prompt label for state 6/0x32, separate vs grouped 0x32/0x36-0x39 arms (dword table needs separate), mode local for the EDI constant; esc106: switch(key) form for case 5, `state = key - 0x2F`, case 5 falling into case 0 / goto to the case-0 key switch (score 42: jump threaded but the check is laid out before the dispatch, not after case 0); ours DOES cross-jump case 6/0x32's partial tail into the 0x31 block, only the whole-block copy stays; fixed: slot byte loaded before the state=9/0xF stores (B33/B38); hk3_34: state 5 check before the dispatch (prefilter) 145, state 5 as its own case before case 0 or as a switch with goto state0 both 42 = best; the game's state-5 `cmp 0x31; jne; jmp 0x7dc09` sits after the state-0 switch and needs the shared 0x31 block, still unsolved; best score 42)
// Profile/save menu key handler (key=EAX, screen=ECX; called with g_screenMgr.m_s1810 from
// 0x68620): a two-level switch on the screen's state and the key, moving to the next state, opening
// the prompt boxes and calling the state setup (0x7D8B0).
void FeProfileMenuKey(C_vt_003ABEF4 *screen, int key)
{
    int &state = *(int *)((char *)screen + 4);
    int mode = 0x10;
    switch (state) {
    case 0:
        switch (key) {
        case 0x31:
            state = 2;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            break;
        case 0x2E:
            ShowPrompt6Off();
            state = 5;
            break;
        case 0x32:
            state = 5;
            ShowPrompt6Off();
            break;
        case 0x36:
        case 0x37:
        case 0x38:
        case 0x39:
            state = 5;
            ShowPrompt6Off();
            break;
        case 0x2F: {
            state = 3;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_saveSpaceFree = g_saveDevice.m_freeClusters;
            int missing = g_saveSpaceNeeded - g_saveDevice.m_freeClusters;
            FormatInt(&missing, *(UTF16 **)((char *)screen + 0xC), g_textBank->strings[0x85]);
            g_widgetMgr.m_w68F0.Func_D0890(false, 1, *(UTF16 **)((char *)screen + 0xC), 1, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
            break;
        }
        case 0x3A:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x88], 1, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            if (state == 0x12)
                g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
            else
                g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
            state = mode;
            break;
        case 0x33:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            state = mode;
            break;
        }
        break;
    case 5:
        switch (key) {
        case 0x31:
            state = 2;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            break;
        }
        break;
    case 2:
        switch (key) {
        case 0x30:
        case 0x32:
            mode = 0;
            state = mode;
            FeProfileMenuSetup(mode, screen);
            StartLoad();
        }
        break;
    case 6:
        switch (key) {
        case 0x35:
            state = 7;
            break;
        case 0x34: {
            // written through the screen pointer, not the `state` reference: the reference's
            // store is scheduled before the slot-byte load, this one after it (esc272)
            *(int *)((char *)screen + 4) = 9;
            ((char *)&g_options)[0x3F] = *((char *)screen + 0x1C);
            mode = 5;
            FeProfileMenuSetup(mode, screen);
            break;
        }
        case 0x32:
            state = 0xD;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            break;
        }
        break;
    case 0xE:
        switch (key) {
        case 0x3C:
            state = 6;
            mode = 3;
            FeProfileMenuSetup(mode, screen);
            SwitchSaveFlow();
            break;
        case 0x3B: {
            char slot = *((char *)screen + 0x1C);
            state = 0xF;
            ((char *)&g_options)[0x3F] = slot;
            mode = 0xC;
            FeProfileMenuSetup(mode, screen);
            break;
        }
        }
        break;
    case 3:
    case 0xC:
    case 0xD:
    case 0x10:
        if (key == 0x31) {
            mode = 2;
            state = mode;
            FeProfileMenuSetup(mode, screen);
        }
        break;
    }
}

// FUNCTION: 0x0007d880
// Reloads the profile and the unlock tables after the saves were reset.
void C_vt_003ABEF4::Slot1()
{
    ResetSaveFlows();
    ApplyProfile(g_profile);
    memcpy(&g_recordsShown, g_vehicleUnlocked, sizeof(g_recordsShown));
}

// FUNCTION: 0x0007dee0 (harness MATCH since p386; old note: the original pushes ebx right after the first compare (before the jne); ours pushes it only around the Func_D0890 call; everything else matches; tried: nested ifs, early returns, box reference local, ebx stand-in shapes)
void FeProfileNameEntered(C_vt_003ABEF4 *screen)
{
    int &state = *(int *)((char *)screen + 4);
    if (state != 0x11)
        return;
    const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
    if (WStrLen(name) == 0)
        return;
    WStrNCpy(g_profile->name, name, 9);
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    state = 0xA;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
}

// FUNCTION: 0x0007dfa0
// Confirm on the profile-name screen (screen=EAX, called with g_screenMgr.m_s1810 from 0x68620):
// in state 0x11 it either leaves the screen (profile reset) or goes back to the normal state 1.
void FeProfileNameConfirm(C_vt_003ABEF4 *screen)
{
    int &state = *(int *)((char *)screen + 4);
    if (state != 0x11)
        return;
    if (*(bool *)((char *)&g_game + 0x2D09C)) {
        g_fe_557A68 = 3;
        g_feScreenPhase = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        PlayFeStartSound();
    } else {
        state = 1;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8C4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
    }
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x0007e0d0
// Starts the save-delete screen (screen=ESI; called with g_screenMgr.m_s17D8 from 0x68980): makes
// it current, opens its widgets, in state 0 (normal) or 1 (g_game+0x2D09C set: starts the delete).
bool FeDeleteScreenStart(C_vt_003AC0B0 *screen)
{
    SSimpleScreenView *view = (SSimpleScreenView *)screen;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x192]);
    unsigned short *text = g_feTextHeap;
    g_feTextHeap += 0x100;
    view->text = text;
    if (!*(bool *)((char *)&g_game + 0x2D09C)) {
        view->state = 0;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8C4], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
        g_widgetMgr.m_w0A7C.Refresh();
        return true;
    }
    view->state = 1;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    StartDelete();
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

#include "game/input.h"
#include "audio/sfxplayer.h"
#include "frontend/loadscreen.h"                    // FeStartScreenForward (0x63A80)
void FeStartScreenBack(CFeFade *fade, int result, bool flag);   // 0x63B00 (fade=EAX, result=ECX, flag=DL)
void CheckSaveFlow();                               // 0x18AC0

// Shows the name keyboard (states 1 and 10 of the screen below).
static __forceinline void FeProfileShowKeyboard(int &state)
{
    CB3OnScreenKeyboardComponent &kb = g_widgetMgr.m_w0F40;
    state = 0x11;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    kb.Func_CDDD0(true, 0);
    kb.Func_D0120(0x27E);
    kb.SetText(g_profile->name, true);
    kb.Raw<int>(0x320C) = 9;
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x104, 0xF);
}

// Moves the screen to a new state with its timer cleared and opens that state's prompt.
static __forceinline void FeProfileEnterState(C_vt_003ABEF4 *screen, int mode, int newState)
{
    *(int *)((char *)screen + 4) = newState;
    *(float *)((char *)screen + 0x20) = 0.0f;
    FeProfileMenuSetup(mode, screen);
}

// FUNCTION: 0x0007cf30 ?Slot0@C_vt_003ABEF4@@ (h2l MATCH 79 -> 0: the B block of states 5 / 11 / 12 / 16 written twice (any split in two copies matches, four copies 259). `mov edx,3` before `push this` and `mov ebx,this; xor cl,cl` before the last push are what a block merged from two identical copies looks like. SUPERSEDED history: f43b 91 -> 79: states 6 / 7 add g_timeStep through the member expression `*(float *)((char *)this + 0x20)` instead of the `timer` reference local (a float local of the member, a pointer local and a dt local stay at 91); left: the state-5 / state-10 call set-up order below. Was score 91 (f10d: at the state-5 site the game also sets Func_D0890's registers before its LAST push (push c, b, text; mov ebx,this; xor cl,cl; push a) where ours and the matched 0x7DEE0 push everything first: both calls of that block have their last three / two set-up instructions reversed, so it is one property of the block, not of Func_D4700; tried f10d: the prompts widget through a reference local (150: Release turns into a virtual call), a forceinline (flags, c) helper for Release + Func_D4700 at both sites (91, no change);esc382, analysis only: the cross-jump needs `mov edx,imm` (D4700's c) BEFORE `push this` at every Func_D4700 site, as the game has here; ours always pushes this first, so the two tails differ by the mov edx and do not merge; the game itself orders them either way elsewhere (0x646A0: push this, then mov edx,esi), so it is a scheduling choice, not the stand-in's convention; tried: the driver's D4700 stand-in using this before c (91, no change); next: the real 0xD4700 body (C_vt_003AB5D0) in the driver; was 1157; esc260 ported ddc's body and its harness: the real CInput query bodies, keyboard/sfx/save stand-ins in screens_017.slot0.cpp). Left, scheduling only: the game cross-jumps state 10's prompt-bar call into state 5's (mov edx before push this in both, jmp into the shared push this; call D4700; call 141480 tail), sets the state-5 D0890's EBX/CL before the last push, and loads g_timeStep first (movss [g_timeStep]; addss [timer], as 0x6FDA0 does too); `g_timeStep + timer`, `+=` and a dt local all give ours timer first. The back-to-menu cases and the three save slots are written out one by one on purpose: those duplicate zero stores give the game's zero in EBX (ddc))
// Per-frame update of the DRIVER DETAILS / NEW PROFILE screen (vtable 0x3ABEF4 slot 0, this=ECX),
// only while the front end is in phase 5. State 0x11 is the name keyboard (g_widgetMgr.m_w0F40):
// the pad moves its cursor and A presses the key under it. Every other state polls the message
// box (m_w68F0) and acts on the chosen item: 0 = the first item, 1 = the second, 2/3 = back,
// 9..11 = save slot 0..2, 12 = B. State 6 counts the save time, 7 waits 1 s then shows the
// result (mode 4).
void C_vt_003ABEF4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    int &state = *(int *)((char *)this + 4);
    int &slot = *(int *)((char *)this + 8);
    int &savedAutosave = *(int *)((char *)this + 0x1C);
    float &timer = *(float *)((char *)this + 0x20);
    CB3OnScreenKeyboardComponent &kb = g_widgetMgr.m_w0F40;
    if (state == 0x11) {
        if (g_game.input.MenuLeft(0)) {
            kb.Func_CE080();
            g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
            return;
        }
        if (g_game.input.MenuRight(0)) {
            kb.Func_CE140();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            kb.Func_CE200();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            kb.Func_CE250();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            kb.Func_CF2E0(kb.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            kb.Func_CDF80();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_sfx.PlayKbSelect();
            kb.SelectPage2();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                kb.SelectPage3();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                kb.SelectPage4();
                return;
            }
        }
        return;
    }

    switch (g_widgetMgr.m_w68F0.Func_D1660(0, true)) {
    case 12:                            // B
        switch (state) {
        case 1:
            g_fe_557A68 = 3;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            PlayFeBackSound();
            break;
        case 5:
        case 11:
        case 12:
            state = 0xA;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
            g_sfx.Func_141480();
            break;
        case 16:                        // the same block again: the two copies are merged after scheduling (h2l)
            state = 0xA;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
            g_sfx.Func_141480();
            break;
        case 10:
            FeProfileShowKeyboard(state);
            g_sfx.Func_141480();
            break;
        }
        break;
    case 0:
        switch (state) {
        case 1:                         // start a new profile: the name keyboard
            g_sfx.Func_141440();
            ResetProfile(g_profile);
            FeProfileShowKeyboard(state);
            break;
        case 10:                        // "save your profile?" YES: pick a save slot
            state = 0;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
            HideHintWidget();
            StartLoad();
            break;
        case 11:                        // "autosave will be disabled" YES: leave without saving
            g_options.autosave = false;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            if (*(bool *)((char *)&g_game + 0x2D09C)) {
                g_fe_557A68 = 4;
                g_feScreenPhase = 3;
                PlayFeStartSound();
            } else {
                g_fe_557A68 = 3;
                g_feScreenPhase = 3;
                PlayFeStartSound();
            }
            break;
        case 13:
            state = 0xE;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            CheckSaveFlow();
            break;
        case 12:                        // overwrite confirmed: save into the slot
            state = 6;
            timer = 0.0f;
            savedAutosave = (signed char)g_options.autosave;
            g_options.autosave = true;
            g_saveJob.StartSlot(slot, g_profile->name, 1);
            FeProfileMenuSetup(3, this);
            break;
        }
        break;
    case 1:
        switch (state) {
        case 1:
            FeStartScreenForward(&g_feFade, 3, false);
            break;
        case 10:
            state = 0xB;
            FeProfileMenuSetup(7, this);
            break;
        case 11:
            state = 0xA;
            FeProfileMenuSetup(6, this);
            break;
        case 12:                        // the back-to-menu cases are written out one by one on purpose:
            state = 0;                      // those duplicate zero stores give the game's zero in EBX (ddc)
            FeProfileMenuSetup(0, this);    // the state first, as 0x7D61F does (h18d)
            StartLoad();
            break;
        case 13:
            state = 0;
            FeProfileMenuSetup(0, this);
            StartLoad();
            break;
        }
        break;
    case 2:
        switch (state) {
        case 8:
            if (*(bool *)((char *)&g_game + 0x2D09C))
                FeStartScreenForward(&g_feFade, 4, false);
            else
                FeStartScreenBack(&g_feFade, 3, false);
            break;
        case 9:
            FeProfileMenuSetup(0, this);
            state = 0;
            StartLoad();
            break;
        case 15:
            FeProfileMenuSetup(0, this);
            state = 0;
            StartLoad();
            break;
        case 16:
            FeStartScreenBack(&g_feFade, 3, false);
            break;
        }
        break;
    case 3:
        if (state == 0x10) {
            state = 0;
            FeProfileMenuSetup(0, this);
            StartLoad();
        }
        break;
    case 9:                             // save slots 0..2, written out per slot (constant slot numbers)
        if (state == 5) {
            if (g_saveGame.m_slots[0].profile.empty) {
                state = 6;
                timer = 0.0f;
                savedAutosave = (signed char)g_options.autosave;
                g_options.autosave = true;
                g_saveJob.StartSlot(0, g_profile->name, 1);
                FeProfileMenuSetup(3, this);
            } else {
                slot = 0;
                state = 0xC;
                FeProfileMenuSetup(8, this);
            }
        }
        break;
    case 10:
        if (state == 5) {
            if (g_saveGame.m_slots[1].profile.empty) {
                state = 6;
                timer = 0.0f;
                savedAutosave = (signed char)g_options.autosave;
                g_options.autosave = true;
                g_saveJob.StartSlot(1, g_profile->name, 1);
                FeProfileMenuSetup(3, this);
            } else {
                slot = 1;
                state = 0xC;
                FeProfileMenuSetup(8, this);
            }
        }
        break;
    case 11:
        if (state == 5) {
            if (g_saveGame.m_slots[2].profile.empty) {
                state = 6;
                timer = 0.0f;
                savedAutosave = (signed char)g_options.autosave;
                g_options.autosave = true;
                g_saveJob.StartSlot(2, g_profile->name, 1);
                FeProfileMenuSetup(3, this);
            } else {
                slot = 2;
                state = 0xC;
                FeProfileMenuSetup(8, this);
            }
        }
        break;
    }

    switch (state) {
    // f43b: the sum through the member expression, not the `timer` reference local: the game loads g_timeStep
    // first (`movss xmm0,[g_timeStep]; addss xmm0,[esi+0x20]`); through the reference ours loads the member first
    // for either written order.
    case 6:
        *(float *)((char *)this + 0x20) = g_timeStep + *(float *)((char *)this + 0x20);
        break;
    case 7:
        *(float *)((char *)this + 0x20) = g_timeStep + *(float *)((char *)this + 0x20);
        if (timer > 1.0f)
            FeProfileEnterState(this, 4, 8);
        break;
    }
}

#include "audio/sfxplayer.h"
void __stdcall LoadGame(int slot, int *loaded);     // 0x18910 (savegame.cpp; slot=ESI under LTCG)

// Shows the "loading" message box and starts the slave delete/load flow (states 0, 8, 9 below).
static __forceinline void FeLoadProfileBusy(int &state)
{
    state = 1;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    StartDelete();
}

// Leaves the LOAD PROFILE screen forward (result r) with the start sound.
static __forceinline void FeLoadProfileExit(int r)
{
    g_fe_557A68 = r;
    g_feScreenPhase = 3;
    g_feFlag_55927F = false;
    g_feScreenTimer = g_fe_557838;
    PlayFeStartSound();
}

// Loads profile slot `slot` and shows the "profile loaded" box (state 4 -> 6).
static __forceinline void FeLoadProfileSlot(int &state, int slot)
{
    if (state == 4) {
        LoadGame(slot, (int *)&g_saveJob);
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 2, g_textBank->strings[0xB9], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
        state = 6;
        g_sfx.Func_141440();
    }
}

// FUNCTION: 0x0007e230 ?Slot0@C_vt_003AC0B0@@
// Per-frame update of the LOAD PROFILE screen (vtable 0x3AC0B0 slot 0, this=ECX; menu-flow state
// C_vt_003AC200), only in front-end phase 5: polls the message box and acts on the choice.
// 9..11 = profile slot 0..2 (in state 4: LoadGame, "profile loaded" box, state 6); 0/3/4 in states
// 0/8/9 restart the load flow; 1/2 leave forward (2 in state 6: result 4 after a profile reset);
// 12 = B leaves back.
void C_vt_003AC0B0::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    int &state = *(int *)((char *)this + 4);
    int choice = g_widgetMgr.m_w68F0.Func_D1660(0, true);
    switch (choice) {
    case 12:
        switch (state) {
        case 0:
        case 2:
        case 4:
        case 8:
            g_fe_557A68 = 3;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            PlayFeBackSound();
            break;
        }
        break;
    case 9:
        FeLoadProfileSlot(state, 0);
        break;
    case 10:
        FeLoadProfileSlot(state, 1);
        break;
    case 11:
        FeLoadProfileSlot(state, 2);
        break;
    case 0:
        if (state == 0) {
            FeLoadProfileBusy(state);
            g_sfx.Func_141440();
        }
        break;
    case 1:
        if (state == 0)
            FeLoadProfileExit(3);
        break;
    case 2:
        switch (state) {
        case 2:
            FeLoadProfileExit(3);
            break;
        case 6:
            if (*(bool *)((char *)&g_game + 0x2D09C))
                FeLoadProfileExit(4);
            else
                FeLoadProfileExit(3);
            break;
        case 8:
            FeLoadProfileExit(3);
            break;
        }
        break;
    case 3:
        if (state == 8) {
            FeLoadProfileBusy(state);
            g_sfx.Func_141440();
        }
        break;
    case 4:
        if (state == 9)
            FeLoadProfileBusy(state);
        break;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_saveSpaceFree;                                     // 0x0044CB18
// ==== end of data ====
