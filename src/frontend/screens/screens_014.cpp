// Name-entry screen C_vt_003ABFDC (g_screenMgr+0x3194), part 1 (config/tu_split.csv tu 207,
// 0x7A6C0-0x7ADEF, .CRT$XCU segment 197: headers H1 H2 H3 H5 H4 H6). The text typed on the
// on-screen keyboard (widget g_widgetMgr+0xF40) lives in the buffer at 0x553F44. Not yet
// decompiled: Slot0 (0x7A6C0, 1220 bytes), 0x7AC40 (C_vt_003AC05C::Activate) and 0x7AD30.
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "game/savegame.h"


#include "audio/sfxplayer.h"
#include "frontend/felist.h"
#include "game/gameobj.h"
#include "game/input.h"
#include "game/raceobj.h"

enum { NAME_CAPACITY = 9 };

#define g_viewSlots IN_OBJECT(g_game, 0x28930, CViewSlot (*)[2])  // 0x004CFAD0 (stride 0x24)

// FUNCTION: 0x0007a6c0
// (history: was NONMATCHING; dds1: fieldMoved merge of the Up/Down arms plus the SetText stand-in's shift-count use; the first 230 lines match (frame via CONV_ALIGN_NEED, keyboard arms, Up arm); the Down arm's `Func_141400(); return` is cross-jumped into the tail of the Up arm's block (`jne` back to its `mov eax,g_sfx`) where the game keeps its own copy with its own epilogue, shifting the rest by 12 bytes; tried: && vs nested ifs, if/else-if chain over Up/Down/rest (same 63), CONV_ALIGN_OBJ (wrong frame: ebp not allocatable), movzx byte switch; untested: bool flag `moved = Next(); if (moved)`, copy local in the Up arm, goto to a shared end label, two ICF-folded sound functions; suspect: the two arms' tails differed at IL level in the original; best score 63)
// Slot 0 (phase 5): drives the on-screen keyboard (widget g_widgetMgr+0xF40) while it is up,
// else the two name fields: up/down choose the field, accept starts editing it (or, on the last
// one, copies the names into the view slots and the profile and leaves), back leaves.
void C_vt_003ABFDC::Slot0()
{
    CONV_ALIGN_NEED();
    if (g_feFade.m_phase != 5)
        return;
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    switch ((unsigned char)m_keyboard) {
    case 1: {
        if (g_game.input.MenuLeft(0)) {
            w.Func_CE080();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            w.Func_CE140();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            w.Func_CE200();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            w.Func_CE250();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            w.Func_CF2E0(w.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            w.Func_CDF80();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_sfx.PlayKbSelect();
            w.SelectPage2();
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
                w.SelectPage3();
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
                w.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            HideKeyboard();
        }
        return;
    }
    case 0: {
        bool fieldMoved = false;
        if (g_game.input.MenuUp(0) && m_field != 0) {
            m_field--;
            fieldMoved = true;
        } else if (g_game.input.MenuDown(0) && ((CFeListPos *)&m_field)->Next()) {
            fieldMoved = true;
        }
        if (fieldMoved) {
            g_sfx.Func_141400();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.Func_141440();
            switch (m_field) {
            case 2: {
                g_viewSlots[0].SetName(m_name0);
                g_viewSlots[1].SetName(m_name1);
                SProfileRecord *profile = g_profile;
                if (profile) {
                    if (m_name0)
                        WStrNCpy((unsigned short *)((char *)profile + 0x1A), m_name0, NAME_CAPACITY);
                    if (m_name1)
                        WStrNCpy((unsigned short *)((char *)profile + 0x2C), m_name1, NAME_CAPACITY);
                }
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_fe_557838;
                g_feFade.m_phase = 3;
                g_feFade.m_pad = g_game.input.m_b38;
                PlayFeStartSound();
                break;
            }
            case 1:
                m_keyboard = 1;
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Release();
                w.Func_CDDD0(true, 0);
                w.Func_D0120(0x280);
                w.SetText(m_name1, true);
                *(int *)w.m_320C = 9;
                break;
            case 0:
                m_keyboard = 1;
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Release();
                w.Func_CDDD0(true, 0);
                w.Func_D0120(0x280);
                w.SetText(m_name0, true);
                *(int *)w.m_320C = 9;
                break;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
        }
        return;
    }
    }
}

// FUNCTION: 0x0007ab90
// Copies the typed text (when there is any) into the field being edited and hides the keyboard.
void C_vt_003ABFDC::StoreName()
{
    if (m_keyboard != 1)
        return;

    switch (m_field) {
    case 0: {
        int length = 0;
        while (g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4)[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_name0, g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), NAME_CAPACITY);
        g_widgetMgr.m_w0B9C.SetItemOn(0, false);
        m_keyboard = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        return;
    }
    case 1: {
        int length = 0;
        while (g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4)[length] != 0)
            length++;
        if (length <= 0)
            return;
        WStrNCpy(m_name1, g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), NAME_CAPACITY);
        g_widgetMgr.m_w0B9C.SetItemOn(1, false);
        m_keyboard = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        return;
    }
    default:
        return;
    }
}

// FUNCTION: 0x0007ac20
void C_vt_003ABFDC::HideKeyboard()
{
    if (m_keyboard == 1) {
        m_keyboard = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    }
}

// FUNCTION: 0x0007ac40
// Opens the name entry screen: the message box with the title text and the hint widget.
bool C_vt_003AC05C::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x196]);
    g_widgetMgr.m_w0A7C.Refresh();
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0x8BD], 1, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
    return true;
}

// FUNCTION: 0x0007ad30
// Slot 0: once the message box answers (phase 5), leaves the screen and plays the start cue.
// Each case arm carries the whole exit tail (merged by the compiler); the duplicated 1-uses put 1 in EBX.
void C_vt_003AC05C::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    switch (g_widgetMgr.m_w68F0.Func_D1660(0, 1)) {
    case 0: {
        int cursor = g_game.input.m_b38;
        g_options.autosave = 0;
        g_feFade.m_pad = cursor;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        break;
    }
    case 1:
    case 12:
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
        break;
    }
}
