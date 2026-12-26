// Controller options screen C_vt_003AC0D0 (g_screenMgr+0x22C0) (config/tu_split.csv tu 226,
// 0x83270-0x834FF, .CRT$XCU segment 215: headers H1 H2 H3 H5 H4 H6). 0x833A0 in the row is the
// middle of 0x83270, not a function.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 228 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants228(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/flow.h"
#include "frontend/femode.h"
#include "frontend/widgetmgr.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4C8.h"
#include "frontend/menudesc.h"
#include "frontend/feheap.h"
#include "game/raceobj.h"
#include "core/textbank.h"

// ---- screens_022.cpp until q2x (tools/filemerge.py) ----
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C
extern char g_fe_3EAFD8[];              // 0x003EAFD8 the item records of the vibration menu
#define g_onlineActivePlayer IN_OBJECT(g_game, 0x7ba5, signed char *)  // 0x004AED45 (the first of a per-player array)
extern float g_fe_572104[];             // 0x00572104 the scale per item type

// The three fields every pad entry sets first, written through the entry's pointer.
static inline void SetPadMenuBody(SMenuBody *b, int style)
{
    b->items = g_fe_3EAFD8;
    b->style = style;
    b->kind = 4;
}

// FUNCTION: 0x00082FC0 ?Func_82FC0@C_vt_003AC0D0@@QAE_N_N@Z (i4s 6 -> MATCH: the loop's items / style / kind through the inline SetPadMenuBody. History: h17d 6 unchanged, 23 forms: a SetBody helper for the row 214, items / style through slots 7-13; the whole of Open expanded (backgroundopen.h) 7: the fader block right, the item type's index order turns. f38s 18 -> 6: the expanded Open block stores through a `CB3BackgroundComponent &fader` reference while lo/hi are read from g_widgetMgr.m_w0000.m_layer itself, 0x72600's form; a `w` pointer for the layer reads alone gives the same; the store order inside the block and the lo/hi order do not reach the code. Left, 2 rows: the loop's items/style stores are swapped; ours needs style before items in the source to get the game's &body[i].style pointer. The pointer is the address of the first store of an immediate after the title: title, m_04, items, style gives &items, title, kind, items gives &kind, title, items, kind/m_0e, style gives &items. With items before style still &items for: the item records as a TU static / function static / const table entry / symbol + offset, a `void *items` local, enum or const style, an array-typed body, do-while or != loop, the strings index written other ways; any pointer or reference local into body[] unrolls the loop, 224-226. History: esc589 24 -> 18: the loop's strength-reduced pointer follows the first constant store after the title in source order (title, items, style = &items; title, style, items = &style, the game's lea eax,[edi+0x14]); left: items/style emitted in that order where the game stores items first with &style as the base (every order tried: items before style gives &items), and the Open block's lo/hi register order (a layer local / hi = lo + 1 / inline indices 45-75); permuter --gen mix 450 s: 18; esc531 64 -> 24: returns true (the game's `mov al,1` at 0x83258; both callers ignore it), which also stops ours duplicating the Refresh tail into the x arm; left: the four-player loop's strength-reduced pointer is &body[i].style in the game (lea eax,[edi+0x14]), &body[i].items in ours (a `SMenuBody *b` local 226, style stored first 118); in the expanded Open block the game loads g_feFlag_55927D after lo/hi (m_64 store first 36, hi before lo 24); draft: the harness build keeps this on the stack (ret 8, no and-esp realign16 frame) where the game takes this=EAX with x on the stack (ret 4, and esp,-16); so every register/offset below the prologue is shifted; tried: ALIGN_PROVIDER in the driver, a 16-aligned local in the Open stand-in, a `self` copy of this at entry; also unchecked: store order of the body fields and the expanded Open block; esc98: 262 -> 238 with the `and esp,-16` + pad frame now right: SetItem is called with an int (the bool overload is an inline forwarder, which hides the W callee 0xEF600 from the provider count, esc97) and the expanded Open block holds CONV_ALIGN16_OBJ like the real Open's 16-aligned object; this stays on the stack (not the driver: no ALIGN_PROVIDER, or a pointer `this`, change it); esc417: 186 -> 64: no long-lived body/header pointer locals (esc402) gives this=EAX/ret 4; BEHAVIOUR FIX header->columns = 4 in the four-player arm; player is the else-loop counter; header assigned per arm; g_textBank escaped in the driver (the game re-reads it in the loop); left: the constant 2 CSE'd into ECX, the expanded Open block's register order)
// f7d (18, unchanged). Loop: a `unsigned char *st = &body[player].style` pointer taken before the items store, or
// items from a `void *items` local outside the loop: 24; items before the title 115; the title read into a local 106.
// Open block: the flag read into a local, a `fader` reference with layer/lo/hi locals, m_64 stored after m_style: 18.
// (The current lo/hi form is the one that MATCHES 0x72600, whose game code is `movsx esi; lea eax,[esi+1]; add esi,2`;
// this function's game code keeps the layer in ECX with two leas, so its source differs from 0x72600's.)
// f38t (6, unchanged): style stored before the title 106 (the constant 2 is CSE'd into EDX for the whole function).
// Shows the controller options. x = in game: one menu entry for the pad of the local player;
// otherwise four entries, one per player. (this=EAX, x on the stack.)
bool C_vt_003AC0D0::Func_82FC0(bool x)
{
    if (g_feFade.m_screen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    m_accepted = false;
    SMenuHeader *header;
    // esc402: the body block re-addressed from `this` at each use, no long-lived pointer local
#define body ((SMenuBody *)m_08)
    int player;
    if (x) {
        signed char sel = (signed char)g_game.feLocalPlayer;
        if (sel == -1)
            sel = 0;
        signed char pad;
        if (g_game.input.m_b3b[sel] == 0)
            pad = -1;
        else
            pad = (&g_onlineActivePlayer)[sel];
        player = pad;
        body[0].title = g_textBank->strings[player + 0xA8];
        body[0].items = g_fe_3EAFD8;
        body[0].style = 2;
        body[0].kind = 4;
        body[0].m_0e = 0;
        body[0].m_10 = 0;
        body[0].m_04 = 0;
        header = (SMenuHeader *)&m_cursor;
        header->columns = 1;
    } else {
        for (player = 0; player < 4; player++) {
            body[player].title = g_textBank->strings[player + 0xA8];
            SetPadMenuBody(&body[player], 2);
            body[player].m_0e = 0;
            body[player].m_10 = 0;
            body[player].m_04 = 0;
        }
        header = (SMenuHeader *)&m_cursor;
        header->columns = 4;           // esc417 behaviour fix: the game stores 4 here (0x830B6)
    }
    header->count = 0;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
#undef body
    if (x) {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(0, (int)(g_game.padSwitch[player] == 0), g_fe_572104[type]);
        g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[0x2B8 / 4]);
        // Open (0xB9620), expanded.
        CONV_ALIGN16_OBJ();
        // f38s: the stores through a `fader` reference, the two layer numbers read from the widget itself
        // (0x72600's form): the layer stays in ECX and the flag is loaded after lo/hi (18 -> 6)
        CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
        int lo = g_widgetMgr.m_w0000.m_layer + 1;
        int hi = g_widgetMgr.m_w0000.m_layer + 2;
        fader.m_64 = g_feFade.m_19fd;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = 7;
        fader.m_fade = -1.0f;
        fader.m_fadeTime = -1.0f;
        fader.m_68 = false;
        g_feFade.m_texDict.m_layers[hi].mode = 0x10;
        g_feFade.m_texDict.m_layers[lo].mode = 8;
        g_widgetMgr.m_w0D80.Func_D4700(0x18A, 0xF);
        m_mode = 1;
    } else {
        for (int i = 0; i < 4; i++) {
            unsigned char type = g_widgetMgr.m_w0B9C.Items()[i].type;
            if (type != 0 && type != 6)
                g_widgetMgr.m_w0B9C.SetItem(i, (int)(g_game.padSwitch[i] == 0), g_fe_572104[type]);
        }
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x2B8 / 4]);
        g_widgetMgr.m_w0000.Open(0);
        g_widgetMgr.m_w0D80.Func_D4700(0x10A, 0xF);
        m_mode = 0;
    }
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
char g_fe_3EAFD8[8] = { -84, 0, 0, 0, -83, 0, 0, 0 };    // 0x003EAFD8
// ==== end of data ====
// ---- end of it ----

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
// changes nothing (VC reorders the stores); left: the game hoists `movss xmm0,[g_feFadeDuration]` and `mov al,[g_sfx.m_backStarted]`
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
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        PlayFeBackSound();
    } else if ((char)pad->Button12(true)) {
        // the sound in each mode arm (see the note: the arms join the select arm's tail at different points)
        if (m_mode == 0) {
            g_feFade.m_phase = 4;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            PlayFeBackSound();
        } else {
            g_feFade.m_phase = 4;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_result = 6;
            g_feFade.m_startFlag = true;
            PlayFeBackSound();
        }
    } else if (pad->menu.rep[MENU_BACK].pressed) {
        m_accepted = true;
        g_menuFlow.Notify(0x4A, 0);
        g_feFade.m_result = 3;
        g_feFade.m_timer = g_feFadeDuration;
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
