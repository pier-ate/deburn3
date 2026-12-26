// Controller options screen C_vt_003AC0D0 (g_screenMgr+0x22C0) (config/tu_split.csv tu 226,
// 0x83270-0x834FF, .CRT$XCU segment 215: headers H1 H2 H3 H5 H4 H6). 0x833A0 in the row is the
// middle of 0x83270, not a function.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/flow.h"
#include "frontend/femode.h"
#include "frontend/widgetmgr.h"

extern float g_fe_572104[];             // 0x00572104 per item type

enum { MENU_LEFT = 0, MENU_RIGHT = 1, MENU_UP = 2, MENU_DOWN = 3, MENU_SELECT = 5, MENU_BACK = 6 };

// FUNCTION: 0x00083270
// f42i 83 -> MATCH: (1) the Button12 arm calls PlayFeBackSound() in EACH mode arm, not once after the if / else: the
// game's two mode arms jump into the select arm's tail at different points (`jmp +0xd3` in front of the 557A68 store,
// `jmp +0xe4` at the sound test), which needs every arm to end in its own copy of the sound; with one shared call the
// sound-flag load stays in the joined block and cannot rise above the arm's stores (83 -> 29); (2) `(char)` on
// Button12's int result (`test al,al`, as 0x82C30 in C_vt_003ABFD4.cpp); (3) SetItem's int overload with
// `(int)!padSwitch[slot]` (`xor ebx,ebx; test dl,dl; sete bl; push ebx`): the forceinline bool overload converts
// the bool afterwards (`sete dl; movzx edx,dl; push edx`) and its early push also crossed the OnMessage registers.
// f42l (whole-program link 26 -> MATCH, harness unchanged): the arm's stores in the GAME's emitted order (select:
// m_accepted, 557A6C, timer, phase, 557A68) and the Button12 arm's phase / timer stores inside each mode arm (the
// game emits them between `test eax,eax` and the `jne`: hoisted from both arms, with the m_mode load in front). The
// harness reorders these stores freely (its globals do not escape); the link keeps the source order of stores to
// escaped globals and only hoists the loads.
// History: w51j 290 -> 83: (1) `slot = !m_b3b[player] ? (char)-1 : padIndex;` (both ternary arms char: the
// pad index now stays a byte in BL (`mov bl,[..]; movsx ecx,bl`) instead of `movsx edi,[..]`, which also stops the constant 1
// being hoisted into EBX: 290 -> 224; `!c ? -1 : pad` is the game's arm order: 83); (2) PlayFeBackSound() inside each of the
// three arms (select, Button12, back) instead of once after the chain: the game's arms each load the sound flag, VC merges
// the identical tails itself and the arms then share the stores like the game (224 -> 91); statement order inside an arm
// changes nothing (VC reorders the stores); left: the game hoists `movss xmm0,[g_fe_557838]` and `mov al,[g_sfx.m_backStarted]`
// above the arm's stores (select: before `mov [esi+5c],1`), ours loads them after (and puts g_feFade.m_result = 1 first);
// esc523 389 -> 321: the pad index is a named char local reused by the toggle's
// `m_b3b[player] ? padIndex : -1` (char result, `or al,0xff; movsx`), the toggle and SetItem flag re-read padSwitch[slot]
// (the game forwards DL: `sete dl` .. `test dl,dl; sete bl`); left: ours hoists the constant 1 into EBX (the game keeps
// padIndex there) and has this in EDI (game ESI, pad in ECX). Earlier: draft. Register allocation differs throughout (the game keeps this in ESI and the pad in ECX, reloads player for the toggle); the 0xEF600 stand-in (scale in XMM5) is unverified.
void C_vt_003AC0D0::Slot0()
{
    char player = 0;
    if (g_feFade.m_phase != 5)
        return;

    if (m_mode == 1 && !g_fe_5A3759)
        player = (char)g_game.feLocalPlayer;
    char padIndex = g_game.input.padOfPlayer[player];
    CPad *pad = &g_game.input.pads[padIndex];

    if (pad->menu.rep[MENU_UP].pressed && m_cursor != 0) {
        m_cursor--;
        return;
    }
    if (pad->menu.rep[MENU_DOWN].pressed && m_cursor + 1 < m_count) {
        m_cursor++;
        return;
    }
    if (pad->menu.rep[MENU_LEFT].pressed || pad->menu.rep[MENU_RIGHT].pressed) {
        int slot;
        if (m_mode == 1)
            slot = !g_game.input.m_b3b[player] ? (char)-1 : padIndex;
        else
            slot = m_cursor;
        g_game.padSwitch[slot] = !g_game.padSwitch[slot];
        unsigned char type = ((unsigned char *)g_widgetMgr.m_w0B9C.m_10)[m_cursor * 0x14 + 0xD];
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(m_cursor, (int)!g_game.padSwitch[slot], g_fe_572104[type]);
        g_sfx.Func_141400();
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, 0x4B, 0);
        return;
    }
    if (pad->menu.rep[MENU_SELECT].pressed) {
        m_accepted = true;
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 4;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        PlayFeBackSound();
    } else if ((char)pad->Button12(true)) {
        // the sound in each mode arm (see the note: the arms join the select arm's tail at different points)
        if (m_mode == 0) {
            g_feFade.m_phase = 4;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            PlayFeBackSound();
        } else {
            g_feFade.m_phase = 4;
            g_feFade.m_timer = g_fe_557838;
            g_feFade.m_result = 6;
            g_feFade.m_startFlag = true;
            PlayFeBackSound();
        }
    } else if (pad->menu.rep[MENU_BACK].pressed) {
        m_accepted = true;
        g_menuFlow.Notify(0x4A, 0);
        g_feFade.m_result = 3;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 4;
        g_feFade.m_startFlag = false;
        PlayFeBackSound();
    }
}

// FUNCTION: 0x000834f0
void C_vt_003AC0D0::Slot1()
{
    if (!m_accepted)
        g_feFade.m_19fe = false;
}
