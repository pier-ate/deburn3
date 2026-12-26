// Front-end screens, TU 0x82FC0-0x83270 (config/tu_split.csv tu 225, .CRT$XCU segment 214:
// headers H1 H2 H3 H5 H4 H6). The controller (vibration) options screen's Show.
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4C8.h"
#include "frontend/menudesc.h"
#include "frontend/feheap.h"
#include "game/raceobj.h"
#include "core/textbank.h"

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
