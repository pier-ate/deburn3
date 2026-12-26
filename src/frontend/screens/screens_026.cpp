// Front-end screen g_screenMgr.m_s0D28 (C_vt_003ABE3C) and neighbours (config/tu_split.csv tu 235,
// 0x87600-0x89950). Only the small helpers are decompiled so far.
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
#include "core/inobject.h"
#include "core/conv.h"
#include "core/rdataconst.h"            // g_k3A7950 g_k3A1234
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

// The file's own constants, in the game's order (row 236 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krHintTextTop        = 340.0f;
const float krSessionWaitSeconds = 115.0f;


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

#include "frontend/C_vt_003ABEE4.h"     // FormatTextArgs
#include "frontend/feheap.h"            // g_feHeapLayers
#include "game/racers.h"                // g_raceState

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
        g_widgetMgr.m_w0AC4.Setup(84.0f, krHintTextTop, 30.0f, 40.0f, list, (CMenuItem *)&m_pad08[0], false, 150.0f, false);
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
            g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);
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
            RawAt<float>(&g_widgetMgr.m_w6620, 0x13C) = krPopupWidth;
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
        float timer = g_feFadeDuration;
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
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        g_feFade.m_pad = g_game.input.m_b38;
        PlayFeStartSound();
    }
}
void Func_88720();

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
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}
void Func_88720();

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
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
    } else if (g_widgetMgr.m_w0E70.Poll(0, true) == 4) {
        g_feFade.m_result = 0x44;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}
void Func_88720();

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
        g_feFade.m_timer = g_feFadeDuration;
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
void Func_88720();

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
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        } else if (b) {
            if (NetAllPlayersFinished()) {
                Func_88720();
            } else {
                g_feFade.m_result = 0x43;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
            }
        } else {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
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
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        } else {
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
        }
    }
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
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 3;
    PlayFeStartSound();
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
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        }
    }
}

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
extern UTF16 g_fe_467A28[9][5][35];                             // 0x00467A28

// Layout constants of the leaderboard (the cell widths/heights are game data at 0x3EAFF4, the four
// screen-rect floats are file-statics of this TU's data).
extern float g_boardCellSizes[9];  // 0x003EAFF4 (b6x: a table of its own, not g_fe_3EAFEC's [2]-[10])
extern const float krBoardAnchorX; extern const float krTableHeight; extern const float krBoardTop; extern const float krPanelSpan;  // 0x0056C570, 0x0056C59C, 0x0056C5BC, 0x0056C5C4

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_boardCellSizes[9] = { 15.0f, 170.0f, 100.0f, 110.0f, 115.0f, 5.0f, 5.0f, 5.0f, 5.0f }; // 0x003EAFF4 (q25x: with krSessionWaitSeconds the rest becomes start-up code)
CPromptButtons g_promptButtons[10] = {                   // 0x003EBC98
    { 15, 15 }, { 15, 15 }, { 0, 15 }, { 1, 15 }, { 0, 1 }, { 2, 1 }, { 2, 3 }, { 4, 5 }, { 15, 15 }, { 13, 14 },
};
// (q27x) Date and playing-time formats; nothing reads them.
wchar_t g_formatDate[] = L"%1/%2/%3";                    // 0x003EBCE8
wchar_t g_formatHourMin[] = L"%1 Hour %2 Min";           // 0x003EBCFC
wchar_t g_formatHourMins[] = L"%1 Hour %2 Mins";         // 0x003EBD1C
wchar_t g_formatHoursMin[] = L"%1 Hours %2 Min";         // 0x003EBD3C
wchar_t g_formatHoursMins[] = L"%1 Hours %2 Mins";       // 0x003EBD5C
wchar_t g_textMedalsAwarded[] = L"Medals Awarded";       // 0x003EBD80
CFrontEndRequest g_frontEndRequest;                      // 0x00463C78
UTF16 g_fe_467A28[9][5][35];                             // 0x00467A28
// ==== end of data ====
