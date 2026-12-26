// Front-end screen g_screenMgr.m_s0D28 (C_vt_003ABE3C) and neighbours (config/tu_split.csv tu 235,
// 0x87600-0x89950). Only the small helpers are decompiled so far.
#include "core/inobject.h"
#include "core/conv.h"
#include "core/rdataconst.h"            // g_k3A7950 g_k3A1234
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/screens_026.h"
#include "frontend/C_vt_003AC150.h"
#include "frontend/C_vt_003AB500.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "score/scoremessage.h"
#include "frontend/loadscreen.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/felist.h"
#include "frontend/online/onlinefe.h"
#include <stdlib.h>
#include <stdio.h>
#include <float.h>
#include "frontend/fetextrecord.h"
#include "frontend/fetext.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"

// 0x8A730 (this=EAX, player=EDI): the online screens' shared per-frame update (C_vt_003AC084.cpp).
void UpdateOnlineScreen(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player);


// The button-prompt bar of the screen: SetPrompt (0xCBDE0) open-coded.
static __forceinline void SetPromptBar(int textId, int style)
{
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[textId];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[7].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
    if (g_promptButtons[7].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, style, false);
}

// One prompt-list row: text, not enabled, not highlighted (esc545: through this setter the induction pointer is the
// game's EDI+0xD and the constant 8 is no longer hoisted into EBX).
static __forceinline void SetMaskItem(CMenuItem *it, const unsigned short *text)
{
    it->text = text;
    it->enabled = false;
    it->highlight = false;
}

// FUNCTION: 0x00087600
// Rebuilds the prompt list from the rows the front end shows (g_frontEndRequest+0x24 bits 1, 2,
// 4 and 8: one list entry each) and re-lays out the vertical menu (the help bar decides its place).
// h1l: an if / else with SetMaskItem in each arm (a `?:` argument put count and the text in each other's register, 55);
// no local for the item array (esc409).
void CMaskScreenView::Func_87600(bool flag)
{
    if (!m_4b)
        return;

    int count = 0;
    for (unsigned bit = 1; bit < 0x10; bit <<= 1) {
        switch (g_frontEndRequest.m_promptRows & bit) {  // esc389: 0x463C9C (+0x24), not +0x1C
        case 0:
            continue;
        case 1:
            if (g_frontEndRequest.m_grandPrix && g_frontEndRequest.m_moreRounds)
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0x2C6C / 4]);
            else
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0xDA4 / 4]);
            m_pad2c[count] = 2;
            break;
        case 2:
            if (g_frontEndRequest.m_grandPrix)
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0x271C / 4]);
            else
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0xDA8 / 4]);
            m_pad2c[count] = 8;
            break;
        case 4:
            if (g_frontEndRequest.m_grandPrix)
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0x2720 / 4]);
            else
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0xDAC / 4]);
            m_pad2c[count] = 7;
            break;
        case 8:
            if (g_frontEndRequest.m_online)
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0xE98 / 4]);
            else
                SetMaskItem(&((CMenuItem *)m_pad08)[count], g_textBank->strings[0xDB0 / 4]);
            m_pad2c[count] = 0xB;
            break;
        }
        count++;
    }
    if (count == 0)
        return;

    CFeListPos *list = (CFeListPos *)&m_pad04[0];
    list->pos = 0;
    list->count = (unsigned short)count;
    if (flag)
        g_widgetMgr.m_w0AC4.Setup(84.0f, 340.0f, 30.0f, 40.0f, list, (CMenuItem *)&m_pad08[0], false, 150.0f, false);
    else
        g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, (CMenuItem *)&m_pad08[0], false, 400.0f, false);
    RefreshButtons();
}

// FUNCTION: 0x000877d0 ScreenSetMask
// (esc5: the dead push ecx/pop ecx is the R7b alignment pad for RefreshButtons, see CONV_ALIGN_NEED there)
void __stdcall ScreenSetMask(C_vt_003ABE3C *screen, unsigned __int64 mask)
{
    CMaskScreenView *s = View(screen);
    s->m_49 = (mask & 0x419E9003) != 0;
    s->m_4a = (mask & 0x000001C00020681Cui64) != 0;
    if (mask != s->m_mask) {
        s->m_mask = mask;
        s->RefreshButtons();
    }
}

// FUNCTION: 0x00087830
void Func_87830()
{
    Func_E9C50(&g_widgetMgr.m_w6620);
    Func_61F20(g_463C78);
    Func_C8A60(g_frontEndRequest.m_titleStyle, &g_widgetMgr.m_w0A98);
}

// FUNCTION: 0x00087860
void CMaskScreenView::RefreshButtons()
{
    CONV_ALIGN_NEED();                  // 0x877D0/0x87600/0x87790 keep esp aligned for this call (R7b)
    unsigned __int64 mask = 0;
    if (g_fe_5A3759) {
        if (g_widgetMgr.m_w0AC4.m_active) {
            mask = 4;
            if (m_06 > 1)
                mask = 0x104;
        } else {
            mask = m_mask;
        }
    } else {
        if (m_49) {
            mask = 0x40000;
            if (!m_4c)
                mask = 1;
        }
        if (g_widgetMgr.m_w0AC4.m_active) {
            mask |= 4;
            if (m_06 > 1)
                mask |= 0x100;
        } else {
            mask |= 0x10;
        }
    }
    CFeWidget *side = &g_widgetMgr.m_w0D80;
    if (g_widgetMgr.m_w0D80.m_active)
        side->Release();
    g_widgetMgr.m_w0D80.Func_D4700(mask, 3);
}

#include "frontend/C_vt_003ABEE4.h"     // FormatTextArgs
#include "frontend/feheap.h"            // g_feHeapLayers
#include "game/racers.h"                // g_raceState

// esc682 (esc568 wrapper; tools/hubscan.py depth-2 culprit of WStrFormat 0x1B2FF0's EBX): Init called
// FormatTextArgs 0x7CC90 directly.
static __forceinline void MaskCaptionText(const int *args, unsigned short *out, const unsigned short *fmt,
                                          const int *rest)
{
    FormatTextArgs(args, out, fmt, rest);
}

// FUNCTION: 0x00087900 (match_m20: m_49 branch = `else if (flag) {49=1; 4c=1} else {49=0; 4c=1}` (if/else inside one arm gave setne), caption bump allocation through a local; esc112: the fader block's lo/hi member reads)
// The dead CVec4 gives the game's realign16 frame (alignscan: provider, entry not aligned); without it the
// callers 0x87AD0/0x87B40/0x87BA0 pad and Init's this moves from EBX to the stack (R7d/esc43).
// (0xC8F10 FeTitleSetStyle (frontend/widgetmgr.h) sets the caption style without a text.)
// Opens the screen: `list` is the (position, count) pair of the menu list (null: none), `id` the
// text id of the caption (>= 0xF90: no text).
void CMaskScreenView::Init(bool a, const unsigned short *list, int id)
{
    { CVec4 align16; (void)align16; }
    ((CScreen *)this)->MakeCurrent(a);
    m_48 = false;
    m_3c = 0.0f;
    m_38 = 0;
    unsigned short *texts = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x80;
    m_44 = (int)texts;
    m_4d = false;
    m_mask = 0xFFFFFFFFu;
    if (list) {
        if (list[0] > 0) {
            m_49 = true;
            m_4c = false;
        } else if (g_frontEndRequest.m_D4) {
            m_49 = true;
            m_4c = true;
        } else {
            m_49 = false;
            m_4c = true;
        }
        m_4b = (list[0] + 1 == list[1]);
    } else {
        m_49 = false;
        m_4c = false;
        m_4b = false;
    }
    int style;
    switch (g_frontEndRequest.m_medal) {
    case 0:
        style = 0;
        break;
    case 1:
        style = 1;
        break;
    case 2:
        style = 2;
        break;
    default:
        style = g_frontEndRequest.m_titleStyle;
        break;
    }

    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    fader.m_active = true;
    // esc112: the layer numbers are separate member reads, +1 first, here after the m_active store (the game's order).
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    if (fader.m_64) {
        fader.Start(0);
        fader.Update();
    }

    unsigned short *&caption = *(unsigned short **)((char *)this + 0x28);   // m_28
    if (id < 0xF90) {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x40;
        caption = text;
        int arg1 = g_frontEndRequest.m_numRounds;
        int arg0 = g_frontEndRequest.m_round;
        MaskCaptionText(&arg0, caption, g_textBank->strings[id], &arg1);
        g_widgetMgr.m_w0A98.SetText(style, caption);
    } else {
        caption = 0;
        FeTitleSetStyle(&g_widgetMgr.m_w0A98, style);
    }
    g_widgetMgr.m_w0A7C.Refresh();
    RefreshButtons();
}

// FUNCTION: 0x00087ad0
bool CMaskScreenView::Func_87AD0(const unsigned short *list, bool a)
{
    Init(a, list, g_frontEndRequest.m_resultTextId);
    if (g_frontEndRequest.m_grandPrix) {
        g_widgetMgr.m_w6620.Func_E54F0();   // 0xE54F0 CB3PostEventComponent::Func_E54F0 (this=EDI)
        if (!g_frontEndRequest.m_moreRounds)
            m_4d = true;
    } else if (g_frontEndRequest.m_crashParty || (g_frontEndRequest.m_twoPlayers && g_frontEndRequest.m_online && !g_frontEndRequest.m_teams)) {
        Func_E59A0(&g_widgetMgr.m_w6620);
    }
    return true;
}

// FUNCTION: 0x00087b40
bool CMaskScreenView::Func_87B40(const unsigned short *list, bool a)
{
    Init(a, list, g_frontEndRequest.m_statsTextId);
    Func_E6780(&g_widgetMgr.m_w6620);
    if (!g_widgetMgr.m_w6620.m_active)
        a = false;
    else
        a = g_widgetMgr.m_w6620.m_138 > 0;
    Func_87600(a);
    return true;
}

// FUNCTION: 0x00087ba0
bool CMaskScreenView::Func_87BA0(bool a, const unsigned short *list)
{
    int id = 0xF90;
    if (!g_frontEndRequest.m_crashParty) {
        if (g_frontEndRequest.m_twoPlayers) {
            Func_E6B70(&g_widgetMgr.m_w6620);
            id = 0xB1A;
        } else {
            Func_E6780(&g_widgetMgr.m_w6620);
            id = g_frontEndRequest.m_statsTextId;
        }
    }
    Init(a, list, id);
    if (!g_widgetMgr.m_w6620.m_active)
        a = false;
    else
        a = g_widgetMgr.m_w6620.m_138 > 0;
    Func_87600(a);
    return true;
}

// FUNCTION: 0x00087c30
bool CMaskScreenView::PromptConfirm()
{
    Init(false, 0, g_frontEndRequest.m_statsTextId);
    m_38 = 2;
    SetPromptBar(0x124, 5);
    return true;
}

// FUNCTION: 0x00087cb0
bool CMaskScreenView::PromptSelect()
{
    Init(false, 0, g_frontEndRequest.m_statsTextId);
    m_38 = 1;
    SetPromptBar(0x123, 4);
    return true;
}

// FUNCTION: 0x00087d30
// The countdown prompt: the text is the screen's string with a number (21) formatted into it.
bool CMaskScreenView::Func_87D30()
{
    Init(false, 0, g_frontEndRequest.m_statsTextId);
    m_38 = 3;
    *(float *)m_pad40 = g_k3A7950;
    int value = 21;
    FormatInt(&value, (UTF16 *)m_44, g_textBank->strings[0x126]);
    const unsigned short *text = (const unsigned short *)m_44;
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[3].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].first]];
    if (g_promptButtons[3].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(3, text, button1, button2, 1, false);
    MarkPlayersPending();
    return true;
}

// FUNCTION: 0x00088720
// Leaves the screen: the session mode (slot 37 = 5) or the game owner flags the players, then the
// fade-out phase starts and the confirm jingle plays once (PlayFeStartSound inlined).
void Func_88720()
{
    CModeIface *mode = *(CModeIface **)((char *)g_session + 0x1B8);
    if (mode->Slot37() == 5 || g_netSession.IsGameOwner())
        MarkPlayersPending2();
    g_feFade.m_result = 0x41;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_fe_557838;
    g_feFade.m_phase = 3;
    PlayFeStartSound();
}

// The pick-list help text of the screen (0x46889C, one entry).
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// esc538: the flag goes through a setter so the `ready || m_48` value is materialised (AL) and stored once.
static __forceinline void SetW0D80Flag(bool b) { RawAt<bool>(&g_widgetMgr.m_w0D80, 0xAC) = b; }

// FUNCTION: 0x00087de0 (history: was NONMATCHING; w3b permuter 28 -> 0: a dead `bank = g_textBank->strings` read at the top of the help arm (the game keeps the bank pointer in a register before the text pick) and the text store after list.pos; older notes: esc538 100 -> 28: the w0D80 flag store goes through a forceinline bool setter (SetW0D80Flag), so `ready || m_48` is materialised in AL and stored once; with that the zero constant lives in ECX only up to SetHelp and later tests are `mov al; test al,al` as the game (the zero register was a consequence of the per-path constant stores); the driver's SetArrow stand-in now takes this in EBX (two longer-lived locals, conv SAME; 100 -> 92 on its own). Left: the else arm loads m_28 into ECX (game EAX, then `mov ecx,this` before the store) and the m_48 copy after the join uses DL (game CL): 1 byte longer (`mov [abs],ecx` vs `a3`); tried esc538: m_28 through a local (28), a Release stand-in with a real store through this (it then takes ESI). esc387 115 -> 100 with a BEHAVIOUR FIX: the arrow switch reads 0x463D40 (g_frontEndRequest+0xC8), not m_1c (+0x1C); SetArrow's value is an int (the game pushes the full dword at +0x18); `ready = a && !b; w0D80.AC = ready || m_48;` (the game's shared `mov al,1` store; if/else arms 118, a char `!= 0` setne 121); help text stored before list.pos (game order). Left: ours stores the constant per path instead of one `mov [m],al`, and the zero register. Earlier: the `and esp,-8` frame, call set-ups and branch layout match; the game holds the zero constant in ECX only up to the SetHelp call and tests later bytes with `mov al,[m]; test al,al` / immediate 0, ours keeps zero in EBX for the whole body (cmp [m],bl; mov [edi+4d],bl; sub eax,ebx); tried: if/else vs `ready || m_48`, bool local init-false, stand-ins with ALIGN_NEED on SetHelp/SetArrow/Release)
// Per frame while the screen runs (phase 5): shows or hides the help text when the status flag
// changes, then (nobody on the pick list) resets the arrow and updates the active online player.
void C_vt_003ABE3C::Slot0()
{
    const unsigned short **bank;        // dead: only its load shapes the schedule (permuter new_var)
    CONV_ALIGN_NEED();
    CMaskScreenView *view = (CMaskScreenView *)this;
    bool ready = g_widgetMgr.m_w6620.m_active && !RawAt<bool>(&g_widgetMgr.m_w6620, 0x204);
    SetW0D80Flag(ready || view->m_48);
    if (g_feFade.m_phase != 5)
        return;
    if (view->m_48 != g_feFade.m_19fd) {
        view->m_48 = g_feFade.m_19fd;
        if (view->m_48) {
            RawAt<short>(&g_widgetMgr.m_w0A98, 0x24) = 0xC1;
            bank = g_textBank->strings;
            const unsigned short *help = g_textBank->strings[0xC1];   // esc142 help-bar form
            g_fe_46889C.list.pos = 0;
            g_fe_46889C.text = help;
            g_fe_46889C.list.count = 1;
            g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
        } else {
            RawAt<int>(&g_widgetMgr.m_w0A98, 0x20) = view->m_28;
            g_widgetMgr.m_w0D08.Release();
        }
        RawAt<bool>(&g_widgetMgr.m_w0AC4, 0xD0) = view->m_48;
    }
    if (view->m_48)
        return;
    if (ready) {
        if (g_game.input.MenuAccept(0))
            RawAt<float>(&g_widgetMgr.m_w6620, 0x13C) = 600.0f;
        return;
    }
    if (view->m_4d) {
        int dir;
        switch (g_frontEndRequest.m_seriesMedal) {  // esc387: 0x463D40 (+0xC8), not +0x1C
        case 0:
            dir = 0;
            break;
        case 1:
            dir = 1;
            break;
        case 2:
            dir = 2;
            break;
        default:
            dir = g_frontEndRequest.m_titleStyle;
            break;
        }
        g_widgetMgr.m_w0A98.SetArrow(dir, g_frontEndRequest.m_placeTextId);
        view->m_4d = false;
    }
    view->Func_87F40(&g_onlinePlayers[g_onlineActivePlayer]);
}

// FUNCTION: 0x00087f40 ?Func_87F40@CMaskScreenView@@ (h6d 25 -> MATCH: the back arm's four stores once, before PlayFeBackSound(), with the timer read into its local before the flag and the stores in the order 557A68, timer, phase, flag. History: esc627: still 25;the game stores flag/557A68/timer/phase before the m_backStarted jne (both arms share them), but the stores written once before PlayFeBackSound() give 38 (flag, 3, timer, phase order) / 44 (phase first), and only the flag store hoisted above the test 38: the per-arm form stays best; esc259 38 -> 25 with ddc's body; earlier: only load scheduling: the game loads `mov al,[edi+4c]` / `movsx edx,[b38]` before the sound-flag test and the timer xmm0 after it, and indexes the signed bytes with ECX (ours EDX, shifting the jcc offsets by 1); ours loads the timer first; tried: BeginScreenExit helper vs open-coded stores with the pad in a local, CFeListPos pos index, 557A6C last, store order of flag/557A68, sv31_06: open-coded exit with g_onlinePlayers[4] for b38 and 557A6C stored last (38, same), 557A68 before the flag in the back arm (43); suspect: register preference, ours gives m_4c ECX and b38 EAX so the sfx-flag load is scheduled first; best score 38)
// Per-frame input of the mask screen. With the session flag set the prompt of the screen's kind
// (m_38: 0 results, 1 select, 2 confirm, 3 countdown) is polled; otherwise back leaves (when the
// mask allows it), and with the button bar showing the pad moves the selection (+4 of the
// signed bytes at +0x2C) or confirms, without it accept starts the fade-out.
void CMaskScreenView::Func_87F40(COnlinePlayerInput *player)
{
    if (g_fe_5A3759) {
        switch (m_38) {
        case 0:
            Func_88490(player);
            Func_887C0();
            return;
        case 1:
            Func_88170(this);
            Func_887C0();
            return;
        case 2:
            Func_88230(MaskViewArg(this));
            Func_887C0();
            return;
        case 3:
            PromptCountdown();
            break;
        }
        Func_887C0();
        return;
    }
    if (m_49 && g_game.input.MenuBack(0)) {
        float timer = g_fe_557838;
        bool flag = m_4c;
        g_feFade.m_result = 3;
        g_feFade.m_timer = timer;
        g_feFade.m_phase = 4;
        g_feFade.m_startFlag = flag;
        PlayFeBackSound();
        return;
    }
    if (g_widgetMgr.m_w0AC4.m_active) {
        if (g_game.input.MenuAccept(0)) {
            FeStartScreenForward(&g_feFade, ((signed char *)this)[0x2C + ((CFeListPos *)((char *)this + 4))->pos], false);
            return;
        }
        if (g_game.input.MenuUp(0) && ((CFeListPos *)((char *)this + 4))->pos != 0) {
            ((CFeListPos *)((char *)this + 4))->pos--;
            return;
        }
        if (g_game.input.MenuDown(0))
            ((CFeListPos *)((char *)this + 4))->Next();
    } else if (g_game.input.MenuAccept(0)) {
        g_feFade.m_result = 2;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        g_feFade.m_pad = g_game.input.m_b38;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x00088490 ?Func_88490@CMaskScreenView@@
// The results prompt of the mask screen: the status mask says which button was pressed. Bit
// 0x20000 (accept) or 0x800000 (back) acts on the player's own pending result.
void CMaskScreenView::Func_88490(COnlinePlayerInput *player)
{
    unsigned __int64 mask = m_mask;
    bool a = false, b = false, c = false;
    if ((mask & 0x20000) == 0x20000) a = true;
    if ((mask & 0x800000) == 0x800000) b = true;
    if ((mask & 0x200000) == 0x200000) c = true;
    if (m_49 && RawAt<unsigned short>(player, 0x58)) {
        if (a) {
            g_feFade.m_result = 0x46;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        } else if (b) {
            if (NetAllPlayersFinished()) {
                Func_88720();
            } else {
                g_feFade.m_result = 0x43;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_fe_557838;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
            }
        } else {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
        }
    }
    if (RawAt<char>(RawAt<void *>(g_session, 0x1B8), 0x5D))
        Func_88720();
    if (m_4a && RawAt<unsigned short>(player, 0x40)) {
        if (c) {
            if (NetAllPlayersFinished()) {
                Func_88720();
                return;
            }
            g_feFade.m_result = 0x43;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        } else {
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
        }
    }
}

// FUNCTION: 0x00088230
// The mask screen's prompt poll (stdcall, the view argument is unused): leaves (Func_88720) when
// the session flag is set or everyone finished; answer 5 goes to phase 4 (back sound), answer 4
// to phase 3 (start sound).
void __stdcall Func_88230(SMaskViewArg view)
{
    if (RawAt<char>(RawAt<void *>(g_session, 0x1B8), 0x5D))
        Func_88720();
    if (NetAllPlayersFinished())
        Func_88720();
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 5) {
        g_feFade.m_result = 0x45;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
    } else if (g_widgetMgr.m_w0E70.Poll(0, true) == 4) {
        g_feFade.m_result = 0x44;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x00088380 (CONV_ALIGN_NEED(): the alignment pad of its caller 0x87F40 needs this callee to hold an 8-aligned object; MATCH with it)
// The countdown prompt: answer 1 leaves for phase 3 (state 0x45); otherwise the timer runs down
// and the screen is left (Func_88720) when it expires or every player finished, else the
// remaining time is formatted into the prompt text.
void CMaskScreenView::PromptCountdown()
{
    CONV_ALIGN_NEED();
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 1) {
        MarkPlayersPending4();
        g_widgetMgr.m_w0E70.Func_CCC90();
        g_feFade.m_result = 0x45;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        return;
    }
    float *timer = (float *)((char *)this + 0x40);
    float left = *timer - g_timeStep;
    *timer = left;
    if (left < 0.0f || NetAllPlayersFinished()) {
        Func_88720();
        return;
    }
    FormatTextNumber((UTF16 *)m_44, 0x126, left);
    C_vt_003AB5A0 *prompt = &g_widgetMgr.m_w0E70;
    if (!((char *)prompt)[0xA])
        prompt->SetPrompt(3, (const unsigned short *)m_44, 1, false);
    else
        prompt->Func_CD190((const unsigned short *)m_44);
}

// FUNCTION: 0x00088170
void __stdcall Func_88170(CMaskScreenView *view)
{
    if (RawAt<char>(RawAt<void *>(g_session, 0x1B8), 0x5D))
        Func_88720();
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 5) {
        view->m_38 = 0;
        g_widgetMgr.m_w0E70.Func_CCC90();
    }
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 4) {
        g_feFade.m_result = 0x42;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000887c0
void CMaskScreenView::Func_887C0()
{
    if (!NetAllPlayersFinished())
        return;
    m_3c += g_timeStep;
    if (m_3c > g_k3A1234) {
        if ((m_mask & 0x200000ui64) == 0x200000ui64) {
            Func_88720();
            return;
        }
        if (m_4a) {
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        }
    }
}

// 0x89330 (screen on the stack, ret 4, `and esp,-16` frame; same TU, not decompiled yet): sets up the
// leaderboard screen's widgets.
void __stdcall Func_89330(C_vt_003ABEA4 *screen);

// One row of g_onlineBoard as the reset below writes it (SOnlineBoardRow keeps the rest as padding).
struct SBoardRowReset
{
    char  m_used, m_b1, m_b2, m_b3;     // +0x00
    int   m_04;
    float m_08, m_0C;
    int   m_10, m_14;
    int   m_18, m_1C, m_20, m_24;
    char  m_28, m_29, m_2A, m_2B;
    int   m_score, m_30, m_34;
};
typedef char CheckSize_SBoardRowReset[sizeof(SBoardRowReset) == sizeof(SOnlineBoardRow) ? 1 : -1];

// The game's `and esp,-16` frame of 0x88890 without a dead CVec4 written in the body itself: in the body it
// made Func_88890 an __m128 holder in the whole program (esc591/esc593); a call-free forceinline helper keeps
// the realigned frame.
static __forceinline void BoardAlign16()
{
    CVec4 conv16;
    (void)conv16;
}

// FUNCTION: 0x00088890
// Opens a leaderboard screen with the widget mask `mask`: clears the eight board rows, shows the
// title text and starts the fade (Open 0x89FE0, then Func_89330 lays the screen out).
bool __stdcall Func_88890(int mask, C_vt_003ABEA4 *screen)
{
    BoardAlign16();
    reinterpret_cast<COnlineScreen3ABF84 *>(screen)->Open(mask);
    SBoardRowReset *rows = reinterpret_cast<SBoardRowReset *>(g_onlineBoard);
    for (int i = 0; i < 8; i++) {
        SBoardRowReset &r = rows[i];
        r.m_used = 0;
        r.m_b1 = 0;
        r.m_b2 = 0;
        r.m_b3 = 0;
        r.m_04 = 0;
        r.m_08 = 0.0f;
        r.m_0C = 0.0f;
        r.m_10 = 0;
        r.m_1C = 0;
        r.m_18 = 0;
        r.m_20 = 0;
        r.m_24 = 0;
        r.m_28 = 0;
        r.m_29 = 0;
        r.m_score = 0;
        r.m_30 = 0;
        r.m_34 = 0;
    }
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0x904 / 4]);
    g_widgetMgr.m_w0A7C.Refresh();

    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    // esc112: the layer numbers are separate member reads, +1 first; the stores in Open's order (m_64 after m_style).
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    if (fader.m_64) {
        fader.Start(0);
        fader.Update();
    }
    Func_89330(screen);
    return true;
}

// FUNCTION: 0x000892f0
int __cdecl CompareSortRecords(const SSortRecord *a, const SSortRecord *b)
{
    if (!b->m_valid)
        return -1;
    if (!a->m_valid)
        return 1;
    if (b->m_key > a->m_key)
        return -1;
    if (a->m_key > b->m_key)
        return 1;
    return 0;
}

// FUNCTION: 0x00088cc0
// Slot 0 of the online list screens (shared by C_vt_003ABEA4 and C_vt_003ABF04).
void C_vt_003ABEA4::Slot0()
{
    if (g_feFade.m_phase == 5)
        UpdateOnlineScreen(reinterpret_cast<COnlineScreen3ABF84 *>(this), &g_onlinePlayers[g_onlineActivePlayer]);
}

// The board's cell tables (same layouts as src/frontend/online/C_vt_003ABF84.cpp).
// SFeStep / g_fe_467760 0x00467760: frontend/online/screens_C_vt_003ABF04.h (esc491: was a local SFeStep026)
extern CFeTextRecord g_fe_56C850[9][5];                         // 0x0056C850
extern CFeTextRecord g_fe_56D850;                               // 0x0056D850 (template)
extern UTF16 g_fe_467A28[9][5][35];                             // 0x00467A28
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                                          // 0x1C3A80 (callback; only its address is stored)

static __forceinline void CopyCellText(UTF16 *dst, const UTF16 *src)
{
    UTF16 *end = dst + 0x22;
    *dst = *src;
    while (dst < end) {
        if (*src == 0)
            return;
        src++;
        dst++;
        *dst = *src;
    }
    *end = 0;
}

static __forceinline void CopyBoardCell(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    CONV_ALIGN16_OBJ();
    rec.m_00 = tmpl.m_00;
    *(CVec2 *)&rec.m_10 = *(const CVec2 *)&tmpl.m_10;
    *(CVec2 *)&rec.m_18 = *(const CVec2 *)&tmpl.m_18;
    rec.m_20 = tmpl.m_20;
    *(CVec2 *)&rec.m_30 = *(const CVec2 *)&tmpl.m_30;
    *(float *)&rec.m_40 = *(const float *)&tmpl.m_40;
    *(CVec2 *)&rec.m_38 = *(const CVec2 *)&tmpl.m_38;
    rec.m_44 = tmpl.m_44;
    rec.m_text = tmpl.m_text;
    rec.m_4c = tmpl.m_4c;
}

// esc44 wrapper (esc73): Slot2's own CVec2 locals limited FormatTime 0x63FD0 -> FormatArgs 0x641C0 to two
// EAX/ECX/EDX params in the whole program (R11; the game's FormatArgs takes a, b, c in EAX, ECX, EDX).
static __forceinline void BoardFormatTime(UTF16 *out, float seconds)
{
    FormatTime(out, seconds);
}

// esc600: the same for IntToWStr: Slot2's direct call took its dst out of EAX for the whole program (sublink
// string_001 + this TU; the game keeps EAX). Harness scores unchanged.
static __forceinline void BoardSignedDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 1, 0);
}

// FUNCTION: 0x00088cf0 ?Slot2@C_vt_003ABEA4@@UAEXH@Z
// (i2d 26 -> MATCH: the name cell's colour set in every arm, chosen by the name (r.m_34), so loop 1's row pointer is based at +0x34. h13d 43 -> 26:the score's sign test reads the member again, which bases loop 4's row pointer at +0x10 as in the game. Left: loop 1 walks row+0, the game row+0x34 (the name, read once: a helper by value / reference, a pointer to it, a second named read 26; the row through g_onlineBoard[row] 77). h11d 490 -> 43 (behaviour fix: the TEMPLATE takes colour and text before the copy, and the (0.5, 0.5) pivot only in the first time column; the draft copied first and set the pivot in all three number columns); CopyBoardCell in CVec2 pairs; cells through the global path. Left: loops 1 and 4 walk row+0, the game row+0x34 / +0x10. Older: w52d 496, no gain: tried and reverted (score identical, IV base still row+0 in loop 1 where the game's is row+0x34 = m_player; loops 2-4 already match theirs row+0xC/+8/+0x10 = the member read twice): a `player` local / pointer-to-member / raw-cast read of r.m_player before or inside the used test; BoardNumberCell taking centre as two floats (the Start/7C210 scalar lever) -> identical. w49q 513 -> 496: BoardNumberCell stores the template's centre/colour/text before the record's own fields (the game interleaves tmpl.m_30, rec.m_20, rec.m_30, tmpl.m_34, ...). Tried, no gain: CVec2 pair copies in CopyCellRecord (568: paired `ld,ld` loads like the game but a worse schedule overall), one function-scope `int j` for the four column loops (517: moved cur to 0x1c, idx still highest), the game's exact interleave order (499). Same findings as BoardApply 0x8BFF0: the game bases the board-row pointer on the 2nd member (+0x34 / +0xC / +8) and slot order is idx < cur. Older: frame size 0x44 now equal, call sequence/set-up equal; ~330 of ~830 diff lines: the game walks the board rows through &row.m_player (cl,[eax-0x34]) with the loop counter/pointer in [esp+0x10]/[esp+0x14] and stores 0.0/0.5 centre once before loop A, hoists g_feFade.m_selected into XMM0 and schedules the template-record copy loads differently; ours indexes rows from the row base and spills the counters elsewhere; tried: shared BoardNumberCell helper with centre local per loop vs by reference, CVec4 operator= vs .v copies (the =-temporary cost the 0x10 frame), CONV_ALIGN16_OBJ in the call-free copy helper (needed for and esp,-16 once .v copies are used), template stores before vs after the record copy (after: frame matched), centre hoisted above loop A; esc281: `value = -value` before the minus-sign store, 536 -> 530)
// w59d (496 unchanged): the loop's IV base is the member with the MOST references counted before dead-code removal / CSE, ties
// to the first: a probe reading r.m_player twice (second read stored to a global, 508, +4 insns) gives base row+0x34 = the game's
// `mov cl,[eax-0x34]`; a dead second read (`(void)`) or the SBoardRowReset overlay (m_34) changes nothing. Fixing the base alone
// gains ~0 (the probe's 12 extra points are its own store), so the 168 `moved` rows (template-copy schedule) are not that.
// The rec array's own IV base is row+0x18 in the game (esi = 0x56CA48 = [1][1] + 0x18), ours +0x14; reordering the
// CopyCellRecord int stores (m_18 first) does not move it. Slot 2 of the online list screens (C_vt_003ABEA4): applies the change, re-sorts the eight records and
// lays the four columns of the board out: names, two times (or --) and the scores.
void C_vt_003ABEA4::Slot2(int arg)
{
    ((COnlineScreen3ABF84 *)this)->ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), (int (__cdecl *)(const void *, const void *))CompareSortRecords);
    bool skip;
    if (g_widgetMgr.m_w49D0.m_active) {
        g_widgetMgr.m_w49D0.Func_ED140();
        Func_89330(this);
        skip = false;
    } else {
        skip = true;
    }
    // Each cell: the template takes the cell's colour and text (the first time column also the centred pivot), then
    // a copy of it becomes the row's record.
    int j;
    int row;
    row = 0;
    for (j = 1; j < *(int *)(g_fe_56D810 + 8); j++, row++) {
        const SBoardRowReset &r = ((SBoardRowReset *)g_onlineBoard)[row];
        UTF16 *text = g_fe_467A28[row][0];
        if (r.m_used) {
            char buf[0x23];
            _snprintf(buf, 0x23, "%s", (const char *)r.m_34);
            Utf8ToUnicode(buf, text, 0x23);
            // i2d: named and unnamed rows get the same colour, one store per arm (merged by the compiler). The
            // game walks this loop from &row.m_34, so its source reads the member a second time in this arm.
            if (r.m_34)
                g_fe_56D850.m_20 = g_feFade.m_selected;
            else
                g_fe_56D850.m_20 = g_feFade.m_selected;
        } else {
            CopyCellText(text, g_textBank->strings[0x256]);
            g_fe_56D850.m_20 = g_feFade.m_selected;
        }
        g_fe_56D850.m_text = (const char *)text;
        CopyBoardCell(g_fe_56C850[j][1], g_fe_56D850);
        *(CVec2 *)&g_fe_56C850[j][1].m_30 = CVec2(0.0f, 0.5f);
        g_fe_467760[j][1].a = (int)DrawFeCellFitA;
        g_fe_467760[j][1].c = (int)&g_fe_56C850[j][1];
    }
    row = 0;
    for (j = 1; j < *(int *)(g_fe_56D810 + 8); j++, row++) {
        const SBoardRowReset &r = ((SBoardRowReset *)g_onlineBoard)[row];
        if (r.m_used) {
            UTF16 *text = g_fe_467A28[row][1];
            if (FLT_MAX == r.m_0C)
                CopyCellText(text, g_textBank->strings[0x257]);
            else
                BoardFormatTime(text, r.m_0C);
            g_fe_56D850.m_20 = g_feFade.m_caption;
            *(CVec2 *)&g_fe_56D850.m_30 = CVec2(0.5f, 0.5f);
            g_fe_56D850.m_text = (const char *)text;
            CFeTextRecord &rec = g_fe_56C850[j][2];
            CopyBoardCell(rec, g_fe_56D850);
            g_fe_467760[j][2].a = (int)DrawFeCellFitA;
            g_fe_467760[j][2].c = (int)&rec;
        }
    }
    row = 0;
    for (j = 1; j < *(int *)(g_fe_56D810 + 8); j++, row++) {
        const SBoardRowReset &r = ((SBoardRowReset *)g_onlineBoard)[row];
        if (r.m_used) {
            UTF16 *text = g_fe_467A28[row][2];
            if (FLT_MAX == r.m_08)
                CopyCellText(text, g_textBank->strings[0x257]);
            else
                BoardFormatTime(text, r.m_08);
            g_fe_56D850.m_text = (const char *)text;
            g_fe_56D850.m_20 = g_feFade.m_caption;
            CFeTextRecord &rec = g_fe_56C850[j][3];
            CopyBoardCell(rec, g_fe_56D850);
            g_fe_467760[j][3].a = (int)DrawFeCellFitA;
            g_fe_467760[j][3].c = (int)&rec;
        }
    }
    row = 0;
    for (j = 1; j < *(int *)(g_fe_56D810 + 8); j++, row++) {
        const SBoardRowReset &r = ((SBoardRowReset *)g_onlineBoard)[row];
        if (r.m_used) {
            int value = r.m_10;
            UTF16 *text = g_fe_467A28[row][3];
            UTF16 *dst = text;
            if (r.m_10 < 0) {           // the member again: the row pointer's base is then the score, as in the game
                value = -value;         // before the store: the game's `neg` fills the load-use gap (esc281)
                *text = g_minusSign;
                dst = text + 1;
            }
            BoardSignedDigits(dst, value);
            g_fe_56D850.m_20 = g_feFade.m_caption;
            g_fe_56D850.m_text = (const char *)text;
            CFeTextRecord &rec = g_fe_56C850[j][4];
            CopyBoardCell(rec, g_fe_56D850);
            g_fe_467760[j][4].a = (int)DrawFeCellFitA;
            g_fe_467760[j][4].c = (int)&rec;
        }
    }
    if (!skip)
        g_widgetMgr.m_w49D0.Func_ED6C0();
}

// Layout constants of the leaderboard (the cell widths/heights are game data at 0x3EAFF4, the four
// screen-rect floats are file-statics of this TU's data).
extern float g_boardCellSizes[9];  // 0x003EAFF4 (b6x: a table of its own, not g_fe_3EAFEC's [2]-[10])
extern float g_fe_56C570, g_fe_56C59C, g_fe_56C5BC, g_fe_56C5C4;   // 0x0056C570, 0x0056C59C, 0x0056C5BC, 0x0056C5C4
struct SFeCell026 { float a; float b; bool c; };                // 12 bytes
extern SFeCell026 g_fe_467980[14];                              // 0x00467980
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                                          // 0x1C3750 (callback; only its address is stored)
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                                          // 0x1C4750 (callback; only its address is stored)
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);                                         // 0x1C4850 (callback; only its address is stored)

static const int kBoardRankIds[6] = { 0x24b, 0x24c, 0x24d, 0x24e, 0x24f, 0x250 };   // 0x00392124

// The record copy without the dead 16-byte object of CopyCellRecord (this function's `and esp,-16`
// comes from its callees, and the extra object costs a 0x10 frame).
static __forceinline void CopyCellRecordNA(CFeTextRecord &rec, const CFeTextRecord &tmpl)
{
    CONV_ALIGN16_OBJ();
    rec.m_00 = tmpl.m_00;                   // operator=, not .v (h1l: decides the order of the held template stores)
    *(CVec2 *)&rec.m_10 = *(const CVec2 *)&tmpl.m_10;
    *(int *)&rec.m_18 = *(const int *)&tmpl.m_18;
    *(int *)&rec.m_1c = *(const int *)&tmpl.m_1c;
    rec.m_20 = tmpl.m_20;
    *(int *)&rec.m_30 = *(const int *)&tmpl.m_30;
    *(int *)&rec.m_34 = *(const int *)&tmpl.m_34;
    rec.m_38 = tmpl.m_38;
    rec.m_3c = tmpl.m_3c;
    *(float *)&rec.m_40 = *(const float *)&tmpl.m_40;
    rec.m_44 = tmpl.m_44;
    rec.m_text = tmpl.m_text;
    rec.m_4c = tmpl.m_4c;
}

// FUNCTION: 0x00089330 ?Func_89330@@YGXPAVC_vt_003ABEA4@@@Z (h2l MATCH 6 -> 0: Func_ECB60 declared (c, b, a, d, flag, e, f), so `a` is evaluated before the size's address. h1l 119 -> 6: a plain for loop over the rows with full member paths, CVec4 operator= in the record copy, m_18 / m_1c as ints. SUPERSEDED history: f43d 130 -> 119: the rank loop's bases are the game's now: CopyCellRecordNA copies m_10 / m_18 as CVec2 pairs (record base row + 0x18, f42h's rule), `step->c = (int)row` is the LAST step store in the source (base step->c; the store is still emitted before a / b), and the ids are walked by a pointer stepped as the body's last statement (the game's `mov edx,[esp+0x18]; add edx,4; mov [esp+0x18],edx`; `*id++` in the index 123, `id++` after the m_30 store 127); tried and worse: `(int)g_fe_56C850[i]` for c (125), the template's m_40 copied last (208), f43b's sweep best `step->b` above the colour store (127 on the old body); left: the register-held template stores m_00 / m_18 / m_10 / m_20 sit right after the m_1c store in the game, ours behind the whole EDI chain with m_00 through the `lea edx` row pointer; the count in EDX (ours EAX). w49q 353 -> 130: (1) the header blocks store `rec.m_text = strings[..]` BEFORE the centre ints m_30/m_34 and test `rec.m_text` afterwards: the game reloads the text from memory after the two intervening stores (353 -> 142); (2) the rank rows indexed (`g_fe_56C850[i][0]`, `kBoardRankIds[i - 1]`, do-while on the separate counter n) instead of walked row/step/id pointers: stores to indexed globals keep the template loads in registers (142 -> 136); (3) the three Func_ECB60 CVec2 locals declared size, zero2, anchor (emit order is the reverse of declaration; 136 -> 130). Left: the loop's pointer bases (game row+0x18 / step->c, ours row+0x14 / step->b) and the register/schedule of the loop's template loads (game reloads edi/ebx at the back edge), a=EAX/b=ECX swapped at the ECB60 call. Older: esc474 401 -> 353: the tail's screen-rect/ECB60 locals in their own block (frame 0x24 now equal: function-scope locals never share slots with the loop's), the template's m_40 copied as a float (the game's `movss xmm3,[0x56d890]`, kept in XMM3 across all four copies; the header's int m_40 is right for operator= 0x75950); fieldcheck's [eax+8] vs [eax+0xc] at +0x4b1 is NOT a wrong field: the game's loop pointer is row+0x18, ours row+0x14, every offset is shifted by 4 (m_20 both); ALIGN_NEED in the three callee stand-ins changed nothing (the function is entered aligned, so the provider rule does not apply; the dead CONV_ALIGN16_OBJ stays); left: which template fields are held in registers (game esi/edi/ebx = +0x10/+0x14/+0x18 and ecx = +0x38, ours +0x10/+0x14/+0x1c/+0x38) and the copy schedule; earlier notes: ops and call sequence follow the disassembly, `and esp,-16` realign and rolled loop equal; was frame 0x34 vs the game's 0x24, and the template-record copy is scheduled differently (the game hoists the template loads into esi/edi/ebx/ecx/xmm2/xmm3/edx once and interleaves the cell-constant stores with them); tried: CopyCellRecord with and without CONV_ALIGN16_OBJ (without it the `and esp` is lost), counted for-loop (unrolled x4) vs do-while over row/step pointers)
// Lays the leaderboard screen's widgets out: the cell sizes, the header row (four prompts, the
// rank labels in column 0 of the rows below) and the panel (Func_ECB60 + Func_ED6C0).
void __stdcall Func_89330(C_vt_003ABEA4 *screen)
{
    InitBoardLayout();
    g_fe_467980[0].a = 0.0f;
    g_fe_467980[1].a = g_boardCellSizes[0];
    g_fe_467980[2].a = 13.0f;
    g_fe_467980[3].a = 13.0f;
    g_fe_467980[4].a = 13.0f;
    g_fe_467980[5].a = 13.0f;
    g_fe_467980[6].a = 13.0f;
    g_fe_467980[9].a = 0.0f;
    g_fe_467980[9].b = 40.0f;
    g_fe_467980[10].b = g_boardCellSizes[1];
    g_fe_467980[10].a = g_boardCellSizes[5];
    g_fe_467980[11].b = g_boardCellSizes[2];
    g_fe_467980[11].a = g_boardCellSizes[6];
    g_fe_467980[12].b = g_boardCellSizes[3];
    g_fe_467980[12].a = g_boardCellSizes[7];
    g_fe_467980[13].b = g_boardCellSizes[4];
    g_fe_467980[13].a = g_boardCellSizes[8];
    *(int *)(g_fe_56D810 + 8) = g_raceState.numRacers + 1;

    {
        CFeTextRecord &rec = g_fe_56C850[0][1];
        CopyCellRecordNA(rec, g_fe_56D850);
        CVec2 centre(0.0f, 0.0f);
        *(int *)&rec.m_30 = *(const int *)&centre.x;
        *(int *)&rec.m_34 = *(const int *)&centre.y;
        rec.m_text = 0;
    }
    {
        CFeTextRecord &rec = g_fe_56C850[0][2];
        CopyCellRecordNA(rec, g_fe_56D850);
        CVec2 centre(0.5f, 0.0f);
        rec.m_text = (const char *)g_textBank->strings[0x247];
        *(int *)&rec.m_30 = *(const int *)&centre.x;
        *(int *)&rec.m_34 = *(const int *)&centre.y;
        if (rec.m_text) {
            g_fe_467760[0][2].a = (int)DrawFeCellFitB;
            g_fe_467760[0][2].c = (int)&rec;
            g_fe_467760[0][2].b = (int)FeDrawCellText;
        }
    }
    {
        CFeTextRecord &rec = g_fe_56C850[0][3];
        CopyCellRecordNA(rec, g_fe_56D850);
        CVec2 centre(0.5f, 0.0f);
        rec.m_text = (const char *)g_textBank->strings[0x248];
        *(int *)&rec.m_30 = *(const int *)&centre.x;
        *(int *)&rec.m_34 = *(const int *)&centre.y;
        if (rec.m_text) {
            g_fe_467760[0][3].a = (int)DrawFeCellFitB;
            g_fe_467760[0][3].c = (int)&rec;
            g_fe_467760[0][3].b = (int)FeDrawCellText;
        }
    }
    {
        CFeTextRecord &rec = g_fe_56C850[0][4];
        CopyCellRecordNA(rec, g_fe_56D850);
        CVec2 centre(0.5f, 0.0f);
        rec.m_text = (const char *)g_textBank->strings[0x249];
        *(int *)&rec.m_30 = *(const int *)&centre.x;
        *(int *)&rec.m_34 = *(const int *)&centre.y;
        if (rec.m_text) {
            g_fe_467760[0][4].a = (int)DrawFeCellFitB;
            g_fe_467760[0][4].c = (int)&rec;
            g_fe_467760[0][4].b = (int)FeDrawCellText;
        }
    }
    // Rows indexed with full member paths: a row or step local moves the loop's pointer bases (h1l).
    for (int i = 1; i < *(int *)(g_fe_56D810 + 8); i++) {
        CopyCellRecordNA(g_fe_56C850[i][0], g_fe_56D850);
        g_fe_56C850[i][0].m_text = (const char *)g_textBank->strings[kBoardRankIds[i - 1]];
        *(CVec2 *)&g_fe_56C850[i][0].m_30 = CVec2(0.0f, 0.0f);
        *(float *)&g_fe_56C850[i][0].m_40 = 35.0f;
        g_fe_56C850[i][0].m_20 = g_feFade.m_caption;
        g_fe_467760[i][0].a = (int)DrawFeCellFitA;
        g_fe_467760[i][0].c = (int)&g_fe_56C850[i][0];
        g_fe_467760[i][0].b = (int)FeDrawCellTextA;
    }

    {
        float v1 = g_fe_56C5C4, v2 = g_fe_56C59C, v3 = g_fe_56C570, v4 = g_fe_56C5BC;
        *(CVec2 *)((char *)screen + 0x08) = CVec2(v1, v2);
        *(CVec2 *)((char *)screen + 0x10) = CVec2(0.0f, 0.0f);
        *(CVec2 *)((char *)screen + 0x18) = CVec2(v3, v4);
        CVec2 size(v3, v4);
        CVec2 zero2(0.0f, 0.0f);
        CVec2 anchor(v1, v2);
        g_widgetMgr.m_w49D0.Func_ECB60(&anchor, &size, 0, &zero2, false, g_fe_56D810, g_fe_467738);
    }
    g_widgetMgr.m_w49D0.Func_ED6C0();
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_boardCellSizes[9] = { 15.0f, 170.0f, 100.0f, 110.0f, 115.0f, 5.0f, 5.0f, 5.0f, 5.0f }; // 0x003EAFF4
CPromptButtons g_promptButtons[10] = {                   // 0x003EBC98
    { 15, 15 }, { 15, 15 }, { 0, 15 }, { 1, 15 }, { 0, 1 }, { 2, 1 }, { 2, 3 }, { 4, 5 }, { 15, 15 }, { 13, 14 },
};
CFrontEndRequest g_frontEndRequest;                      // 0x00463C78
UTF16 g_fe_467A28[9][5][35];                             // 0x00467A28
SOnlineBoardRow g_onlineBoard[8];                        // 0x004686C0
float g_fe_56C5C4 = StartValue(30.0f);                   // 0x0056C5C4
float g_fe_56C59C = StartValue(95.0f);                   // 0x0056C59C
float g_fe_56C570 = StartValue(580.0f);                  // 0x0056C570
float g_fe_56C5BC = StartValue(305.0f);                  // 0x0056C5BC
// ==== end of data ====
