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
#include "core/conv.h"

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

// f42l (23, source unchanged): the dead `mov al,[0x57BD1E]` has the shape of an EMPTY class object passed by value:
// `struct T {}; extern T g; obj->F(flags, c, g)` to a non-inlined callee gives `xor eax,eax; mov al,[g]; push eax`
// at exactly the game's position (after the SetHelp call, in front of `push 0`), in AL without a volatile; as a
// register parameter only the `mov al` would be left. Not reproduced inside this TU: a forceinline helper taking the
// object by value / by reference + copy / returning it, a dead local copy or assignment all emit nothing (23); a
// forceinline wrapper around Func_D4700 with the extra by-value parameter drops the realigned frame (161). Next
// step: Func_D4700 0xD4700 (174 call sites) with a trailing empty-class parameter the other callers default.
// FUNCTION: 0x00077dc0 (NONMATCHING draft from the disassembly (mvploop9); harness-visible p552; esc377 96 -> 83:
// the list fields written through a `CFeListPos *list` local (the game stores pos and count through EDI = the
// Setup argument). Left: the text-bank load chains reuse one register in the game (esi, then edx for the help
// lines: mov esi,[g]; mov esi,[esi+0xc]; mov esi,[esi+k]) where ours alternates ecx/edx and puts &v->items in
// esi early (the game: lea ecx late, just before the last item store); and a dead `mov al,[0x57BD1E]` (the only
// read of that byte in the XBE) right after the SetHelp call, before Func_D4700's pushes: an argument LTCG
// dropped or a volatile read, not reproduced); esc535 83 -> 56: returns bool true (the game's `mov al,1` before
// `pop ebx`, 79) and each item filled through a `CMenuItem *it` (text stored before the enabled byte, 56); left: the
// game's text chains use ESI (so the enabled byte loads into DL before the text store), ours EDX; tried: one
// `items` pointer from the top (117), a walking `it++` / `v->items + i` (56); f9d 56 -> 23: each item's text and
// enabled flag read into locals before the two stores (the game loads both, then stores both: text chain in ESI,
// flag in DL; a CMenuItem temp copied whole 161, locals without the `it` pointer 79). Left: only the dead
// `mov al,[0x57BD1E]` before Func_D4700's pushes (and `mov edx,3` before `push this` there, unlike the other
// D4700 callers). A MATCH_VOLATILE read (statement, local, `if`, comma/ternary in either argument or in the object
// expression, uchar cast, forceinline helper taking it) always loads into CL and renames the text chains
// (47; ternary object 32); a helper that returns it is dropped. The game's AL without a temp-rotation step looks
// like a register argument of a callee that never reads it (0xD4700 reads only EDX and the stack).)
// Starts the main menu (SELECT OPTION: BURNOUT 3 WORLD TOUR / SINGLE EVENT / MULTIPLAYER /
// XBOX LIVE / DRIVER DETAILS; mgr on the stack, ret 4): makes it the current screen in phase 2,
// fills the five items (texts 0xD0, 0xD1, 0xD2, 0x90, 0xD3) and their help lines (0xD4..0xD8),
// lays out the menu, the title (text 0xC9), the help bar and the scroll text, stops the front-end
// movie and puts the music back to mode 1.
bool __stdcall Func_77DC0(CScreenMgr *mgr)
{
    CONV_STACK(mgr);
    SMainMenuView *v = (SMainMenuView *)mgr;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = mgr;
    g_feFlag_55927F = false;
    g_feScreenPhase = 2;
    g_feScreenTimer = 0.0f;
    // Straight-line in the game: the text bank pointer is reloaded for every string (the stores alias it).
// esc535: each item filled through its own `CMenuItem *it` (the game's text store comes before the enabled byte).
#define MAIN_MENU_ITEM(i, str) { \
    CMenuItem *it = &v->items[i]; \
    const unsigned short *text = g_textBank->strings[str]; \
    bool enabled = v->enabled[i]; \
    it->text = text; \
    it->enabled = enabled; \
    it->highlight = false; }
    MAIN_MENU_ITEM(0, 0x340 / 4)
    MAIN_MENU_ITEM(1, 0x344 / 4)
    MAIN_MENU_ITEM(2, 0x348 / 4)
    MAIN_MENU_ITEM(3, 0x240 / 4)
    MAIN_MENU_ITEM(4, 0x34C / 4)
#undef MAIN_MENU_ITEM
    v->help[0] = g_textBank->strings[0x350 / 4];
    v->help[1] = g_textBank->strings[0x354 / 4];
    v->help[2] = g_textBank->strings[0x358 / 4];
    v->help[3] = g_textBank->strings[0x35C / 4];
    v->help[4] = g_textBank->strings[0x360 / 4];
    CFeListPos *list = &v->list;
    list->pos = v->cursor;
    list->count = 5;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, v->items, false, 480.0f, false);
    g_widgetMgr.m_w0A98.SetText(4, g_textBank->strings[0x324 / 4]);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0D08.SetHelp((const CFeHelpText *)v->help, 80.0f, &v->list, 0);
    g_widgetMgr.m_w0D80.Func_D4700(0x104, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    v->state = 1;
    g_frontEnd.StopMovie();
    g_musicPlayer.SetMode(1);
    return true;
}
