// Front-end screens C_vt_003ABE5C, C_vt_003ABF54 and C_vt_003AC09C (config/tu_split.csv tu 216,
// 0x7E660-0x80290, .CRT$XCU segment 200..207: headers H1 H2 H3 H5 H4 H6). The TU also holds the
// folded Slot1 of C_vt_003AC0E8 (0x7F9C0), whose own methods are at 0x70BF0.
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "game/savegame.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "audio/sfxplayer.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include <stdio.h>
#include "score/scoremessage.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "frontend/loadscreen.h"                // FeStartScreenForward (0x63A80)
#include "frontend/online/screens_C_vt_003ABE34.h"      // FeStartScreenBack (0x63B00)
#include "audio/soundmgr.h"

// The screen objects touched below (two state words after the vtable).
struct SScreenState
{
    void *vtbl;
    int   state;                        // +0x04
    int   sub;                          // +0x08
};


// The name typed on the on-screen keyboard (0x553F44, owned by widgetmgr.cpp).

// The save-flow object at 0x55AB74 (0x7FFE0's this).
struct SNameEntryFlow
{
    void   *vtbl;
    bool    m_04;                       // +0x04
    char    pad05[3];
    int     sub;                        // +0x08
    int     slot;                       // +0x0C
    unsigned short *text;               // +0x10 (g_feFade.m_strings.m_next block, 0x100 characters)
    unsigned short *rows[3];            // +0x14 (blocks of 0x12 characters)
    int     m_20;                       // +0x20 the previous g_options+0x3F
    float   m_24;                       // +0x24
};

// 0x7F040 (this=ESI): opens the name-entry screen (keyboard and message box widgets).
bool OpenNameEntry(SNameEntryFlow *s);

// 0x7FFE0 (this=ESI): the typed name is confirmed; stores it and starts saving.
void ConfirmNameEntry(SNameEntryFlow *s);

// 0x80270: hides the hint widget again (tail jump to its Release).
void HideHintWidget();

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SNumberArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

// FUNCTION: 0x0007f9c0
// Slot 1 of C_vt_003AC0E8 (vtable 0x3AC0E8): just resets the save flows (a tail jump).
void C_vt_003AC0E8::Slot1()
{
    ResetSaveFlows();
}

// FUNCTION: 0x0007e960
// Opens the screen with the message box widget and the title text.
bool C_vt_003ABE5C::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w68F0.Func_D0890(false, 5, 0, 0, 0);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1B0]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// FUNCTION: 0x0007e8a0
// Replaces the message box with prompt 6 (style on) and puts the hint widget back to 0x105.
void ShowPrompt6On()
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(true, 6, 0, 0, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
}

// FUNCTION: 0x0007e900
// Formats *value as "%u" through a UTF-16 argument slot into dst with the format `fmt`.
void FormatUnsigned(const unsigned *value, UTF16 *dst, const UTF16 *fmt)
{
    char text[32];
    SNumberArg arg;
    arg.text = 0;
    sprintf(text, "%u", *value);
    Utf8ToUnicode(text, arg.buf, 30);
    WStrFormat(dst, fmt, arg.text ? arg.text : arg.buf, 0, 0, 0);
}

// FUNCTION: 0x0007e660
// (state 2: keys 0x30/0x32 are two full case bodies the compiler tail-merges; one shared body schedules the call set-up differently)
// Key handling of the save-delete prompt flow (s = the object at 0x55AB68, s->sub = its message
// buffer): each state shows its message box and hint, and advances to the next state.
void SaveMenuKey(SScreenState *s, int key)
{
    switch (s->state) {
    case 1:
        switch (key) {
        case 0x2E:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x2F:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x32:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x37:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x38:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x39:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x3A:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x88], 1, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
            s->state = 8;
            return;
        case 0x36:
            if (g_saveDevice.m_error != 1) {
                if (g_widgetMgr.m_w68F0.m_active)
                    g_widgetMgr.m_w68F0.Release();
                g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x87], 1, 0);
                if (g_widgetMgr.m_w0D80.m_active)
                    g_widgetMgr.m_w0D80.Release();
                g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
                s->state = 8;
                return;
            }
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, (UTF16 *)s->sub, g_textBank->strings[0x84]);
            }
            g_widgetMgr.m_w68F0.Func_D0890(false, 2, (const UTF16 *)s->sub, 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x11, 3);
            s->state = 2;
            return;
        case 0x33:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            s->state = 8;
            return;
        case 0x31:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, (UTF16 *)s->sub, g_textBank->strings[0x84]);
            }
            g_widgetMgr.m_w68F0.Func_D0890(false, 2, (const UTF16 *)s->sub, 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x11, 3);
            s->state = 2;
            return;
        }
        return;
    case 2:
        switch (key) {
        case 0x30:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            s->state = 1;
            StartDelete();
            return;
        case 0x32:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            s->state = 1;
            StartDelete();
            return;
        }
        return;
    case 4:
    case 8:
        if (key == 0x31) {
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, (UTF16 *)s->sub, g_textBank->strings[0x84]);
            }
            g_widgetMgr.m_w68F0.Func_D0890(false, 2, (const UTF16 *)s->sub, 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x11, 3);
            s->state = 2;
        }
        return;
    }
}

// FUNCTION: 0x0007f9d0
// (matched in esc88 once the harness Release 0xD5AD0 stand-in became a leaf that never writes ECX:
// case 5 pushes the hint widget address from ECX kept across the call.)
// Shows the message box (and hint) for save-flow `kind` (0..15): the text from the text bank, the
// space shortfall formatted in for kind 2; most kinds end with the hint at 0x109.
void ShowSaveMessage(SNameEntryFlow *s, int kind)
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    switch (kind) {
    case 3:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x86], 1, 0);
        break;
    case 0:
        g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
        HideHintWidget();
        return;
    case 4:
        g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C0], 0, 0);
        HideHintWidget();
        return;
    case 5:
        g_widgetMgr.m_w68F0.Func_D0890(false, 2, g_textBank->strings[0x8BB], 0, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
        return;
    case 6:
        g_widgetMgr.m_w68F0.Func_D0890(false, 2, g_textBank->strings[0x8AE], 0, 0);
    case 9:
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
        return;
    case 10:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BE], 1, 0);
        break;
    case 2: {
        g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
        int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
        FormatInt(&missing, s->text, g_textBank->strings[0x85]);
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, s->text, 1, 0);
        break;
    }
    case 11:
        g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x88], 1, 0);
        break;
    case 14:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
        return;
    case 15:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BD], 1, 0);
        break;
    case 13:
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0xC00], 1, 0);
        break;
    default:
        return;
    }
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
}

// FUNCTION: 0x0007ec80 ?Slot0@C_vt_003AC09C@@UAEXXZ
// The game merges the left/right cue tails at the FIRST copy (the CE140 arm jumps back): one if / else if
// chain with no `return` in the arms (esc108 rule; esc109).
// The page menu of the name-entry keyboard (screen phase 5): the d-pad moves the page cursor,
// accept selects, the page buttons switch pages and back leaves the screen.
void C_vt_003AC09C::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    if (g_game.input.MenuLeft(0)) {
        g_widgetMgr.m_w0F40.Func_CE080();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        g_widgetMgr.m_w0F40.Func_CE140();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        g_widgetMgr.m_w0F40.Func_CE200();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuDown(0)) {
        g_widgetMgr.m_w0F40.Func_CE250();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuAccept(0)) {
        CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
        w.Func_CF2E0(w.m_page);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed12(0)) {
        g_widgetMgr.m_w0F40.Func_CDF80();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed13(0)) {
        g_sfx.PlayKbSelect();
        g_widgetMgr.m_w0F40.SelectPage2();
    } else {
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[14].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_w0F40.SelectPage3();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[15].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_w0F40.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            Func_7EF80();
        }
    }
}

// FUNCTION: 0x0007ee90
// Stores the typed name (when there is one) in the profile, hides the keyboard and leaves the screen.
void C_vt_003AC09C::Func_7EE90()
{
    unsigned length = 0;
    while (g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4)[length] != 0)
        length++;
    if (length == 0)
        return;
    WStrNCpy(g_profile->name, g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), 9);
    PlayFeStartSound();
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    g_feFade.m_result = 3;
    g_feFade.m_phase = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_fe_557838;
    PlayFeStartSound();
}

// FUNCTION: 0x0007ef80
// Backs out of the name entry: the back cue, the keyboard hidden, the screen left.
void C_vt_003AC09C::Func_7EF80()
{
    PlayFeBackSound();
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    g_feFade.m_result = 3;
    g_feFade.m_phase = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_fe_557838;
    PlayFeStartSound();
}

// 0x80170: replaces the message box with prompt 6 (style off).
void ShowPrompt6Off();
void ShowHintForKind(int kind);         // 0x801D0
void ScreenFinishLoadStep(SScreenState *s);     // 0x800C0 (s=EAX)
void CheckSaveFlow();                   // 0x18AC0
#define g_fe_4D423D IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D

// FUNCTION: 0x0007f1e0 ?Slot0@C_vt_003ABF54@@UAEXXZ
// g5: the two volatile reads of g_timeStep keep the game's load order (global first, M5) now that Func_CF2E0 takes the
// page by value; 38 other forms of the sums and the call leave 1 or 2 of them swapped (6-12).
// i3s 87 -> MATCH: the shared keyboard block stands in result 0 case 12 and once more in full in result 11; result 10
// tests `!empty` first and leaves with `break`; result 9 stores the slot in each arm, so the test comes first.
// Older attempts (h4l 93 -> 87: the state is stored before m_24 in case 6. Tried: results 9-11 through one inlined ChooseSlot / PickSlot helper with `empty` as its argument (100-346), full copies of the keyboard block in some or all arms (133-346), the keyboard through a reference (105), `empty` read first in result 9 (106). f33a 93 unchanged, 12 layouts of results 9-11: the game's order is head 10, test, keyboard block, `jmp end`, head 11 (`jmp test`), then the shared "slot in use" block falling into the end; ours head 10, `jmp test`, head 11, test. Finding: result 11 written as a FULL copy of result 10 with NO `empty` variable (`s->slot = 2; if (slots[2].empty) {..} else {..}`) still gives `mov al,[empty]` + one merged `cmp al,bl` test, so the game's AL is VC's own cross-jump temporary, not evidence of a source variable (but VC then keeps result 11's copy and moves head 10 in front of it: 150 / 151; with the keyboard block also copied into result 9 and result 0 case 12: 169, into one of them: 267 / 286). The "in use" block as a label after result 11 (switch end, inside result 11's if, or between the cases) with `if (!empty) goto full`: 161 (VC copies the test into result 11); result 11 testing itself: 140 / 159. Not kept. Also open: the game loads g_timeStep first in both `m_24` sums, result 9's slot store after the compare, `mov ecx,this` before `mov al,1` / `push` at the keyboard calls. t10 96 -> 93 (harness/frontend/screens/screens_019.kb.cpp: the Func_D0860 stand-in had textId on the stack, ret 0x14; the game has it in EDX, ret 0x10: a first call `D0860Regs(0, textId)` to a PIN_FUNC'd __fastcall sink homes it in EDX); w32e 96 unchanged: the remaining rows are 1-byte jump-displacement ripples from ONE layout difference: the game lays result 9/10's `have` block out right after the shared `test`, then result 11's block (`cmp sub,4; jne; mov al,[slot2 empty]; mov [ebp+0xc],2; jmp test`, 0x7F683), then the shared else block (0x7F69A); ours puts result 11's block BEFORE `test` and result 10's `jmp`s over it; written with case 11 before case 10 (label `test:` in case 10, goto from case 11): 155 (result 10's block moves before the test instead), reverted; also textId EDX at 0xD0860 (esc537/esc590 class); esc537: the Func_D0860 stand-in (screens_019.kb.cpp) with the text looked up into a local first: textId still pushed (96); without its four CONV_STACKs two args go to EAX/ECX and textId still not EDX (104); both reverted; esc420 193 -> 96: the shared tails the game keeps at their first copy are written out in full in the later arms (result 3's close tail 193 -> 164, result 2 case 13's FeStartScreenBack 164 -> 100: a goto makes one block that ours places after its last user; a full copy is cross-jumped to the first copy as in the game), Func_D0860 stand-in = the game's wrapper body (this=EBX) 100 -> 96 (textId still on the stack/EAX, game EDX). Left: result 11 jumps back to result 10's test in the game; ours lays the test after result 11 (full test+have+else copy in result 11: 153; `if (empty) goto have;` + else copy: 310); s->m_24 add operand order (swapping the source operands: no change). Before esc420: block layout only: frame, state-0xE cue handler and results 12/0 match instruction for instruction; the game keeps the first copy of the shared tails (0x7F691 close block in result 0 case 15, 0x7F7E0 keyboard block in result 10) and jumps back to them from the later arms, ours emits the one merged copy after the last user; tried: goto labels into result 0 case 15 and result 10, fallthrough case 16 into 15)
// Slot 0 of C_vt_003ABF54 (the save-flow screen, also the object at 0x55AB74): in state 0xE the
// keyboard page menu; otherwise the message box's result (0..12) moves the save flow on.
void C_vt_003ABF54::Slot0()
{
    SNameEntryFlow *s = (SNameEntryFlow *)this;
    if (g_feFade.m_phase != 5)
        return;
    if (s->sub == 0xE) {
        if (g_game.input.MenuLeft(0)) {
            g_widgetMgr.m_w0F40.Func_CE080();
            g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
            return;
        }
        if (g_game.input.MenuRight(0)) {
            g_widgetMgr.m_w0F40.Func_CE140();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            g_widgetMgr.m_w0F40.Func_CE200();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            g_widgetMgr.m_w0F40.Func_CE250();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
            w.Func_CF2E0(w.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            g_widgetMgr.m_w0F40.Func_CDF80();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_sfx.PlayKbSelect();
            g_widgetMgr.m_w0F40.SelectPage2();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[14].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_w0F40.SelectPage3();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool hit = false;
            if (p)
                hit = p->menu.rep[15].pressed != 0;
            if (hit) {
                g_sfx.PlayKbSelect();
                g_widgetMgr.m_w0F40.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            ScreenFinishLoadStep((SScreenState *)s);
        }
        return;
    }
    switch (g_widgetMgr.m_w68F0.Func_D1660(0, true)) {
    case 12:
        switch (s->sub) {
        case 9:
        case 12:
            s->sub = 0;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
            HideHintWidget();
            StartLoad();
            g_sfx.Func_141480();
            break;
        case 2:
        case 4:
        case 13:
            if (!g_fe_4D423D)
                goto back;
            s->sub = 0x10;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
            break;
        case 17:
            s->sub = 0x10;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BC], 1, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
            g_sfx.Func_141480();
            break;
        case 15:
            goto back;
        }
        break;
    case 0:
        switch (s->sub) {
        case 9:
            s->sub = 10;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            CheckSaveFlow();
            g_sfx.Func_141440();
            break;
        case 12:
        have:
            s->sub = 0xE;
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
            g_widgetMgr.m_w0F40.Func_D0120(0x27E);
            g_widgetMgr.m_w0F40.SetText(g_profile->name, true);
            g_widgetMgr.m_w0F40.Raw<int>(0x320C) = 9;
            g_sfx.Func_141440();
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x105, 0xF);
            break;
        case 17:
            g_options.autosave = false;
        back:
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
            break;
        case 15:
            g_sfx.Func_141440();
        close:
            s->sub = 0;
            ShowSaveMessage(s, 0);
            StartLoad();
            break;
        case 16:
            goto unit;
        }
        break;
    case 1:
        switch (s->sub) {
        case 9:
        case 12:
            goto close;
        case 16:
            if (g_options.autosave) {
                s->sub = 0x11;
                if (g_widgetMgr.m_w68F0.m_active)
                    g_widgetMgr.m_w68F0.Release();
                g_widgetMgr.m_w68F0.Func_D0860(0x8BD, 1, 1, false, 0);
                ShowHintForKind(0);
                break;
            }
        case 15:
        leave:
            FeStartScreenBack(&g_feFade, 3, false);
            break;
        case 17:
            s->sub = 0x10;
            ShowSaveMessage(s, 14);
            break;
        }
        break;
    case 2:
        switch (s->sub) {
        case 7:
            FeStartScreenForward(&g_feFade, 3, false);
            break;
        case 8:
            g_saveDevice.SelectUnit(8);
        unit:
            ShowSaveMessage(s, 0);
            s->sub = 0;
            StartLoad();
            g_sfx.Func_141440();
            break;
        case 11:
            goto unit;
        case 13:
            FeStartScreenBack(&g_feFade, 3, false);
            break;
        }
        break;
    case 3:
        if (s->sub == 0xD) {
            s->sub = 0;
            ShowSaveMessage(s, 0);
            StartLoad();
        }
        break;
    case 9:
        if (s->sub == 4) {
            if (g_saveGame.m_slots[0].profile.empty) {
                s->slot = 0;
                goto have;
            } else {
                s->slot = 0;
                s->sub = 0xC;
                ShowSaveMessage(s, 10);
                g_sfx.Func_141440();
            }
        }
        break;
    case 10:
        if (s->sub == 4) {
            bool empty = g_saveGame.m_slots[1].profile.empty;
            s->slot = 1;
            if (!empty) {
                s->sub = 0xC;
                ShowSaveMessage(s, 10);
                break;
            }
            goto have;
        }
        break;
    case 11:
        if (s->sub == 4) {
            bool empty = g_saveGame.m_slots[2].profile.empty;
            s->slot = 2;
            if (empty) {
                s->sub = 0xE;
                if (g_widgetMgr.m_w68F0.m_active)
                    g_widgetMgr.m_w68F0.Release();
                g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
                g_widgetMgr.m_w0F40.Func_D0120(0x27E);
                g_widgetMgr.m_w0F40.SetText(g_profile->name, true);
                g_widgetMgr.m_w0F40.Raw<int>(0x320C) = 9;
                g_sfx.Func_141440();
                if (g_widgetMgr.m_w0D80.m_active)
                    g_widgetMgr.m_w0D80.Release();
                g_widgetMgr.m_w0D80.Func_D4700(0x105, 0xF);
            } else {
                s->sub = 0xC;
                ShowSaveMessage(s, 10);
            }
        }
        break;
    }
    switch (s->sub) {
    case 5:
        s->m_24 = *(MATCH_VOLATILE float *)&g_timeStep + s->m_24;
        break;
    case 6:
        s->m_24 = *(MATCH_VOLATILE float *)&g_timeStep + s->m_24;
        if (s->m_24 > 1.0f) {
            s->sub = 7;
            s->m_24 = 0.0f;
            if (s->m_04)
                g_options.autosave = true;
            ShowSaveMessage(s, 5);
        }
        break;
    }
}

// FUNCTION: 0x0007fc60
// Key handling of the name-entry save flow (s = the object at 0x55AB74, s->sub = its state): each
// state shows its message box and hint for the key and moves to the next state.
void NameEntryKey(SNameEntryFlow *s, int key)
{
    switch (s->sub) {
    case 0:
        switch (key) {
        case 0x31:
            s->sub = 1;
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
            break;
        case 0x2E:
            ShowPrompt6Off();
            s->sub = 4;
            break;
        case 0x32:
            s->sub = 4;
            ShowPrompt6Off();
            break;
        case 0x37:
            s->sub = 4;
            ShowPrompt6Off();
            break;
        case 0x38:
            s->sub = 4;
            ShowPrompt6Off();
            break;
        case 0x39:
            s->sub = 4;
            ShowPrompt6Off();
            break;
        case 0x2F: {
            s->sub = 2;
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
            g_saveJob.m_clustersFree = g_saveDevice.m_freeClusters;
            int missing = g_saveJob.m_clustersNeeded - g_saveDevice.m_freeClusters;
            FormatInt(&missing, s->text, g_textBank->strings[0x85]);
            g_widgetMgr.m_w68F0.Func_D0890(false, 1, s->text, 1, 0);
            if (g_widgetMgr.m_w0D80.m_active) {
                g_widgetMgr.m_w0D80.Release();
            }
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
            break;
        }
        case 0x3A:
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
            g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x88], 1, 0);
            if (g_widgetMgr.m_w0D80.m_active) {
                g_widgetMgr.m_w0D80.Release();
            }
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
            s->sub = 0xD;
            break;
        case 0x33:
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
            s->sub = 0xD;
            break;
        }
        break;
    case 4:
        if (key == 0x31) {
            s->sub = 1;
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
        }
        break;
    case 1:
        switch (key) {
        case 0x32:
            s->sub = 0;
            ShowSaveMessage(s, 0);
            StartLoad();
            break;
        case 0x30:
            s->sub = 0;
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
            HideHintWidget();
            StartLoad();
            break;
        }
        break;
    case 5:
        switch (key) {
        case 0x35:
            s->sub = 6;
            break;
        case 0x34:
            s->sub = 8;
            if (s->m_04) {
                g_options.autosave = *(bool *)&s->m_20;
            }
            ShowSaveMessage(s, 6);
            break;
        case 0x32:
            s->sub = 9;
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
            break;
        }
        break;
    case 10:
        switch (key) {
        case 0x3C:
            s->sub = 5;
            s->m_24 = 0.0f;
            ShowSaveMessage(s, 4);
            SwitchSaveFlow();
            break;
        case 0x3B:
            s->sub = 0xB;
            ShowSaveMessage(s, 9);
            break;
        }
        break;
    case 2:
        if (key == 0x31) {
            s->sub = 1;
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
        }
        break;
    case 9:
        if (key == 0x31) {
            s->sub = 1;
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
        }
        break;
    case 12:
        if (key == 0x31) {
            s->sub = 1;
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
        }
        break;
    case 13:
        if (key == 0x31) {
            s->sub = 1;
            if (g_widgetMgr.m_w68F0.m_active) {
                g_widgetMgr.m_w68F0.Release();
            }
        }
        break;
    case 14:
        if (key == 0x31) {
            s->sub = 1;
            ShowSaveMessage(s, 1);
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        }
        break;
    }
}

// FUNCTION: 0x0007ffe0
// (formerly not matching: formerly not matching only the callee-saved EBX push: the game pushes ebx at entry, we shrink-wrap it after the strlen loop; tried: early returns, nested ifs, WStrLen with a typed local)
void ConfirmNameEntry(SNameEntryFlow *s)
{
    if (s->sub == 0xE) {
        unsigned length = 0;
        while (g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4)[length] != 0)
            length++;
        if (length != 0) {
            if (g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4))
                WStrNCpy(g_profile->name, g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), 9);
            s->sub = 5;
            s->m_24 = 0.0f;
            if (s->m_04) {
                s->m_20 = (signed char)g_options.autosave;
                g_options.autosave = 1;
            }
            g_saveJob.StartSlot(s->slot, g_profile->name, 0);
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C0], 0, 0);
            HideHintWidget();
            g_sfx.Func_141440();
        }
    }
}

// FUNCTION: 0x000800c0
// When the sub-state reaches 0xE: back to 0, shows the title box and starts the load, plays the
// "back" cue once and hides the widget at g_widgetMgr+0xF40.
void ScreenFinishLoadStep(SScreenState *s)
{
    if (s->sub != 0xE)
        return;
    s->sub = 0;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
    HideHintWidget();
    StartLoad();
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x00080170
// Same as 0x7E8A0 with the style off.
void ShowPrompt6Off()
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 6, 0, 0, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
}

// FUNCTION: 0x000801d0
// Shows the hint widget's text for `kind` (0..4) after releasing it.
void ShowHintForKind(int kind)
{
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    switch (kind) {
    case 1:
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 3);
        break;
    case 2:
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
        break;
    case 4:
        g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
        break;
    case 0:
    case 3:
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
        break;
    }
}

// FUNCTION: 0x00080270
// Hides the hint widget again (tail jump to its Release).
void HideHintWidget()
{
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
}

// FUNCTION: 0x0007eb60
// Opens the name-entry screen: the title text, the keyboard widget with the profile name, the hint.
bool C_vt_003AC09C::Show()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x194]);
    g_widgetMgr.m_w0F40.Func_CD7F0();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
    g_widgetMgr.m_w0F40.m_3208 = 0x27E;
    g_widgetMgr.m_w0F40.Func_CED80B(g_widgetMgr.m_w0F40.m_19 ^ g_widgetMgr.m_w0F40.m_18,
                                    g_widgetMgr.m_w0F40.m_1A, g_widgetMgr.m_w0F40.m_1B);
    g_widgetMgr.m_w0F40.SetText(g_profile->name, true);
    g_widgetMgr.m_w0F40.Raw<int>(0x320C) = 9;
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0xF);
    return true;
}

// FUNCTION: 0x0007ea20
// Per-frame: polls the message box; a choice other than 0xC/0xD leaves the screen with that choice,
// 0xC leaves it with the back cue.
void C_vt_003ABE5C::Slot0()
{
    if (g_feFade.m_phase == 5) {
        int r = g_widgetMgr.m_w68F0.Func_D1660(0, 1);
        switch (r) {
        default:
            m_selection = r;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            break;
        case 0xC:
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
            break;
        case 0xD:
            break;
        }
    }
}

// FUNCTION: 0x0007f040
bool OpenNameEntry(SNameEntryFlow *s)
{
    SetCurrentScreen(s);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A7C.Refresh();
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x100;
    s->text = text;
    unsigned short **row = s->rows;
    int n = 3;
    do {
        unsigned short *r = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x12;
        *row++ = r;
    } while (--n);
    if (s->m_04)
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x195]);
    else
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x193]);
    s->m_24 = 0.0f;
    if (s->m_04) {
        s->sub = 0xF;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0xC00], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
        g_widgetMgr.m_w0F40.Func_CD7F0();
        return true;
    }
    s->sub = 0;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    StartLoad();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    return true;
}
