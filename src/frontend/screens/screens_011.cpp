// Front-end screens (config/tu_split.csv tu 200, 0x77DC0-0x780D0, .CRT$XCU segment 192). One
// function: the main menu's start.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "frontend/C_vt_003AB4C0.h"     // CFeHelpText
#include "core/textbank.h"
#include "app/feloader.h"
#include "audio/musicplayer.h"

#ifdef B3_MVP   // MVP draft: the harness has no stand-ins for its callees
// The main menu's fields at the front of CScreenMgr (0x559390): the saved cursor, the five
// items' enabled flags, the state, the list position and the items with their help texts.
struct SMainMenuView
{
    void          *vtable;              // +0x00
    unsigned short cursor;              // +0x04 the cursor to start on
    char           m_06[2];
    bool           enabled[5];          // +0x08 WORLD TOUR, SINGLE EVENT, MULTIPLAYER, XBOX LIVE, DRIVER DETAILS
    char           m_0D[3];
    int            state;               // +0x10
    CFeListPos     list;                // +0x14
    CMenuItem      items[5];            // +0x18
    const unsigned short *help[5];      // +0x40 (a CFeHelpText view: text, then the list)
};

// FUNCTION: 0x00077dc0 (NONMATCHING MVP draft from the disassembly (mvploop9))
// Starts the main menu (SELECT OPTION: BURNOUT 3 WORLD TOUR / SINGLE EVENT / MULTIPLAYER /
// XBOX LIVE / DRIVER DETAILS; mgr on the stack, ret 4): makes it the current screen in phase 2,
// fills the five items (texts 0xD0, 0xD1, 0xD2, 0x90, 0xD3) and their help lines (0xD4..0xD8),
// lays out the menu, the title (text 0xC9), the help bar and the scroll text, stops the front-end
// movie and puts the music back to mode 1.
void __stdcall Func_77DC0(CScreenMgr *mgr)
{
    SMainMenuView *v = (SMainMenuView *)mgr;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = mgr;
    g_feFlag_55927F = false;
    g_feScreenPhase = 2;
    g_feScreenTimer = 0.0f;
    const unsigned short **s = g_textBank->strings;
    static const int kItemText[5] = { 0x340 / 4, 0x344 / 4, 0x348 / 4, 0x240 / 4, 0x34C / 4 };
    for (int i = 0; i < 5; i++) {
        v->items[i].text = s[kItemText[i]];
        v->items[i].enabled = v->enabled[i];
        v->items[i].highlight = false;
    }
    for (int i = 0; i < 5; i++)
        v->help[i] = s[0x350 / 4 + i];
    v->list.pos = v->cursor;
    v->list.count = 5;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->list, v->items, false, 480.0f, false);
    g_widgetMgr.m_w0A98.SetText(4, s[0x324 / 4]);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0D08.SetHelp((const CFeHelpText *)v->help, 80.0f, &v->list, 0);
    g_widgetMgr.m_w0D80.Func_D4700(0x104, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    v->state = 1;
    g_feLoader.StopMovie();
    g_musicPlayer.SetMode(1);
}
#endif // B3_MVP
