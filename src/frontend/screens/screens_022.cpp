// Front-end screens, TU 0x82FC0-0x83270 (config/tu_split.csv tu 225, .CRT$XCU segment 214:
// headers H1 H2 H3 H5 H4 H6). The controller (vibration) options screen's Show.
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

extern char g_fe_559F8C[];              // 0x00559F8C
extern char g_fe_3EAFD8[];              // 0x003EAFD8 the item records of the vibration menu
extern signed char g_onlineActivePlayer;    // 0x004AED45 (the first of a per-player array)
extern float g_fe_572104[];             // 0x00572104 the scale per item type

// FUNCTION: 0x00082FC0 ?Func_82FC0@C_vt_003AC0D0@@QAEX_N@Z (NONMATCHING draft: the harness build keeps this on the stack (ret 8, no and-esp realign16 frame) where the game takes this=EAX with x on the stack (ret 4, and esp,-16); so every register/offset below the prologue is shifted; tried: ALIGN_PROVIDER in the driver, a 16-aligned local in the Open stand-in, a `self` copy of this at entry; also unchecked: store order of the body fields and the expanded Open block; esc98: 262 -> 238 with the `and esp,-16` + pad frame now right: SetItem is called with an int (the bool overload is an inline forwarder, which hides the W callee 0xEF600 from the provider count, esc97) and the expanded Open block holds CONV_ALIGN16_OBJ like the real Open's 16-aligned object; this stays on the stack (not the driver: no ALIGN_PROVIDER, or a pointer `this`, change it))
// Shows the controller options. x = in game: one menu entry for the pad of the local player;
// otherwise four entries, one per player. (this=EAX, x on the stack.)
void C_vt_003AC0D0::Func_82FC0(bool x)
{
    C_vt_003AC0D0 *self = this;
    if (g_feCurrentScreen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = self;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    self->m_accepted = false;
    SMenuHeader *header = (SMenuHeader *)&m_cursor;
    SMenuBody *body = (SMenuBody *)m_08;
    signed char player = 0;
    if (x) {
        signed char sel = (signed char)g_game.feLocalPlayer;
        if (sel == -1)
            sel = 0;
        if (g_game.input.m_b3b[sel] == 0)
            player = -1;
        else
            player = (&g_onlineActivePlayer)[sel];
        body[0].title = g_textBank->strings[player + 0xA8];
        body[0].items = g_fe_3EAFD8;
        body[0].style = 2;
        body[0].kind = 4;
        body[0].m_0e = 0;
        body[0].m_10 = 0;
        body[0].m_04 = 0;
        header->columns = 1;
    } else {
        for (int i = 0; i < 4; i++) {
            body[i].title = g_textBank->strings[i + 0xA8];
            body[i].items = g_fe_3EAFD8;
            body[i].style = 2;
            body[i].kind = 4;
            body[i].m_0e = 0;
            body[i].m_10 = 0;
            body[i].m_04 = 0;
        }
    }
    header->count = 0;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    if (x) {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(0, (int)(g_game.padSwitch[player] == 0), g_fe_572104[type]);
        g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[0x2B8 / 4]);
        // Open (0xB9620), expanded.
        CONV_ALIGN16_OBJ();
        int lo = g_widgetMgr.m_w0000.m_layer + 1;
        int hi = g_widgetMgr.m_w0000.m_layer + 2;
        g_widgetMgr.m_w0000.m_64 = g_feFlag_55927D;
        g_widgetMgr.m_w0000.m_active = true;
        g_widgetMgr.m_w0000.m_0B = false;
        g_widgetMgr.m_w0000.m_style = 7;
        g_widgetMgr.m_w0000.m_fade = -1.0f;
        g_widgetMgr.m_w0000.m_fadeTime = -1.0f;
        g_widgetMgr.m_w0000.m_68 = false;
        g_feTexDict.m_layers[hi].mode = 0x10;
        g_feTexDict.m_layers[lo].mode = 8;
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
}
