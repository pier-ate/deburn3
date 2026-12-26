// Online front-end screens' shared helpers (config/tu_split.csv tu 239, 0x89FE0-0x8BD20: headers
// H1 H2 H3 H4 H5 H6). C_vt_003ABF04 itself is slots 0..3 at 0x88CC0/0x20CD0/0x8B300/0x8A2F0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include <stdlib.h>
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "gamemodes/modec.h"
#include "audio/soundmgr.h"
#include "frontend/feheap.h"
#include "frontend/C_vt_003AC150.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "hud/hudwidget.h"
#include "cg1/wstring.h"
#include "cg1/fenode.h"
#include "frontend/fetextrecord.h"
#include "game/racers.h"
#include "core/rdataconst.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "render/graphicsmgr.h"

static inline int RowKey(const SOnlineBoardRow &row) { return *(const int *)&row.m_pad30[4]; }

// FUNCTION: 0x00089fe0
// Becomes the current screen with the widget mask `flags` and a fresh text block.
bool COnlineScreen3ABF84::Open(unsigned flags)
{
    RawAt<float>(this, 0x28) = 0.0f;
    RawAt<int>(this, 0x24) = 0;
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 128;
    RawAt<unsigned short *>(this, 0x30) = text;
    RawAt<int>(this, 0x38) = -1;
    RawAt<int>(this, 0x3C) = 0;
    SetMask(flags);
    SetCurrentScreen(this);
    return true;
}

// FUNCTION: 0x0008a060
// Sets the 64-bit widget mask: refreshes the two flags derived from it and the shared widget.
void COnlineScreen3ABF84::SetMask(unsigned __int64 mask)
{
    unsigned lo = (unsigned)mask;
    unsigned hi = (unsigned)(mask >> 32);
    if (lo != RawAt<unsigned>(this, 0x38) || hi != RawAt<unsigned>(this, 0x3C)) {
        RawAt<unsigned>(this, 0x38) = lo;
        RawAt<unsigned>(this, 0x3C) = hi;
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        RawAt<bool>(this, 0x20) = (mask & 0x419E9003) != 0;
        RawAt<bool>(this, 0x21) = (mask & 0x000001C00020681Cui64) != 0;
        g_widgetMgr.m_w0D80.Func_D4700(mask, 3);
    }
}

// The two text-layout tables of the board (0x56D810 and 0x56D660 / 0x56D870), laid out by 0x8A0E0.
struct SFeCell { float a; float b; bool c; };           // 12 bytes
// SFeStep (12 bytes): frontend/online/screens_C_vt_003ABF04.h
struct SFeGrid                                          // 0x56D810 (g_fe_56D810 is its first 16 bytes)
{
    CVec2    size;                                      // +0x00
    int      m_08;
    int      count;                                     // +0x0C
    SFeCell *cells;                                     // +0x10
    SFeCell *extra;                                     // +0x14
    SFeStep *steps;                                     // +0x18
    const void *m_1c;                                   // +0x1C
};
struct SFeStyle                                         // 0x56D660 / 0x56D870 (0x40 bytes apart in use)
{
    CVec4    colour;                                    // +0x00
    CVec2    a;                                         // +0x10
    CVec2    b;                                         // +0x18
    float    size;                                      // +0x20
    CFont   *font;                                      // +0x24
    int      m_28;                                      // +0x28
    int      m_2c;                                      // +0x2C
    int      m_30;                                      // +0x30
};
extern SFeCell g_fe_467980[14];                         // 0x00467980 (9 cells, then the extra row of 5)
// g_fe_467760 0x00467760 (SFeStep[9][5]): frontend/online/screens_C_vt_003ABF04.h
extern char    g_fe_468678[];                           // 0x00468678

// Link-only (RULES p572, esc227): COnlineScreen3ABF84::Open 0x89FE0 keeps its two member stores ahead of the
// g_feFade.m_strings.m_next bump (the game treats the heap pointer as possibly aliasing the screen); every online-screen
// harness escapes g_feFade.m_strings.m_next, in the final link LTCG sank the stores past it. /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeFeTextHeap[] = { &g_feFade.m_strings.m_next };
extern SFeStyle g_fe_56D660;                            // 0x0056D660
extern CFeTextRecord g_fe_56D850;                       // 0x0056D850 the board's text record template
#define g_fe_56D870 (*(SFeStyle *)&g_fe_56D850.m_20)    // its style part, 0x56D870 (m15w: one object, not two)

// FUNCTION: 0x0008a0e0
// Sets up the board's layout tables: the grid (cells zeroed, the extra row off) and the two text
// styles (selected colour and the camera target colour, font g_graphicsManager.m_font).
void InitBoardLayout()
{
    SFeGrid *grid = (SFeGrid *)g_fe_56D810;
    grid->size = CVec2(-1.0f, -1.0f);
    grid->count = 5;
    grid->m_1c = g_fe_468678;
    for (int i = 0; i < 9; i++) {
        g_fe_467980[i].c = true;
        g_fe_467980[i].b = 0.0f;
        g_fe_467980[i].a = 0.0f;
        for (int j = 0; j < 5; j++) {
            g_fe_467760[i][j].a = 0;
            g_fe_467760[i][j].c = 0;
            g_fe_467760[i][j].b = 0;
        }
    }
    for (int i = 9; i < 14; i++) {
        g_fe_467980[i].c = false;
        g_fe_467980[i].b = 0.0f;
        g_fe_467980[i].a = 0.0f;
    }

    g_fe_56D660.colour = g_feFade.m_white;
    g_fe_56D660.a = CVec2(0.0f, 0.0f);
    g_fe_56D660.b = CVec2(g_k3925A4, g_k3925A4);
    g_fe_56D660.size = g_k3A795C;
    g_fe_56D660.font = g_graphicsManager.m_font;
    g_fe_56D660.m_28 = 0;
    g_fe_56D660.m_2c = 1;
    g_fe_56D660.m_30 = 1;

    g_fe_56D870.colour = g_feFade.m_selected;
    g_fe_56D870.a = CVec2(0.5f, 0.5f);
    g_fe_56D870.b = CVec2(g_k3925A4, g_k3925A4);
    g_fe_56D870.size = g_k3A795C;
    g_fe_56D870.font = g_graphicsManager.m_font;
    g_fe_56D870.m_28 = 0;
    g_fe_56D870.m_2c = 2;

    grid->cells = g_fe_467980;
    grid->extra = &g_fe_467980[9];
    grid->steps = &g_fe_467760[0][0];
}

// FUNCTION: 0x0008a2b0
// Adds a row to the first free place of the board.
void COnlineScreen3ABF84::ApplyDecrease(int arg)
{
    const SOnlineBoardRow *row = (const SOnlineBoardRow *)arg;
    for (int i = 0; i < 8; i++) {
        if (!g_onlineBoard[i].m_used) {
            g_onlineBoard[i] = *row;
            g_onlineBoard[i].m_used = 1;
            return;
        }
    }
}

// FUNCTION: 0x0008a2f0
// Slot 3 (this unused): replaces the board row that has the same key as `arg`.
void C_vt_003ABF04::Slot3(int arg)
{
    const SOnlineBoardRow *row = (const SOnlineBoardRow *)arg;
    for (int i = 0; i < 8; i++) {
        if (g_onlineBoard[i].m_used && RowKey(g_onlineBoard[i]) == RowKey(*row)) {
            g_onlineBoard[i] = *row;
            g_onlineBoard[i].m_used = 1;
            return;
        }
    }
}

// FUNCTION: 0x0008a610
// Text-box size callback: lays the prompt text out and returns its size, (0, 0) for an empty text.
void FeTextBoxSize(CVec2 *out, int unused, SFeTextBox *box)
{
    CVec2 pos(0.0f, 0.0f);
    CVec2 pivot(0.0f, 0.0f);
    const wchar_t *text = box->text;
    if (*text == 0) {
        *out = CVec2(0.0f, 0.0f);
        return;
    }
    CHudSprite sprite;
    sprite.SetPromptText(box->font, &pos, &pivot, &box->colour, box->m_30, box->m_2c, 0, box->height, text, 0, 3.4028235e38f);
    *out = sprite.size;
}

// FUNCTION: 0x0008a6b0
bool AllPlayersReady()
{
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && RawAt<char>(p, 0x4D8C) == 0 && RawAt<int>(RawAt<void *>(p, 0x6F0), 0x134C) != 3)
            return false;
    }
    return true;
}

// FUNCTION: 0x0008a700
void __stdcall FormatTextNumber(UTF16 *dst, int textId, float value)
{
    int number = (int)value + 1;
    FormatInt(&number, dst, g_textBank->strings[textId]);
}

// FUNCTION: 0x0008a730
// The online screens' shared per-frame update (screen = EAX, player = EDI). While the board is
// up (g_fe_5A3759) it runs the screen's state (0 and 4 take the player) and then the countdown;
// otherwise the pad's back / confirm / the 115 s timeout leave the screen (phase 3 or 4).
void UpdateOnlineScreen(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player)
{
    if (g_fe_5A3759) {
        switch (RawAt<int>(screen, 0x24)) {
        case 0:
            screen->Func_8AC70(player);
            break;
        case 1:
            screen->PollPrompts();
            break;
        case 2:
            screen->PollPromptsReady();
            break;
        case 3:
            screen->PollCountdown();
            break;
        case 4:
            screen->ResetDetail(player);
            break;
        }
        screen->Func_8B0B0();
        return;
    }

    if (RawAt<bool>(screen, 0x20) && RawAt<short>(player, 0x58) != 0) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
    }
    if (RawAt<bool>(screen, 0x21) && RawAt<short>(player, 0x40) != 0) {
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
    float t = RawAt<float>(screen, 0x28) + g_timeStep;
    RawAt<float>(screen, 0x28) = t;
    if (t > g_k3A1234) {
        int player0 = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        g_feFade.m_pad = player0;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x0008aff0
// Leaves the screen (phase 3, state 0x41): the session controller flags the players first, then
// the confirm jingle plays once.
void BoardShow2()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby))
        MarkPlayersPending2();
    g_feFade.m_result = 0x41;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_fe_557838;
    g_feFade.m_phase = 3;
    PlayFeStartSound();
}

// FUNCTION: 0x0008aa40
// Like PollPrompts, but answer 4 starts the countdown prompt (state 3, 20 seconds) and flags the
// players.
void COnlineScreen3ABF84::PollPromptsReady()
{
    if (RawAt<char>(RawAt<void *>(g_session, 0x1B8), 0x5D))
        BoardShow2();
    if (AllPlayersReady())
        BoardShow2();
    int answer = g_widgetMgr.m_w0E70.Poll(0, true);
    if (answer == 5) {
        unsigned saved = RawAt<unsigned>(this, 0x38);
        RawAt<int>(this, 0x38) = 0;
        RawAt<int>(this, 0x3C) = 0;
        g_widgetMgr.m_w0E70.Func_CCC90();
        void *c = &RawAt<char>(this, 0x08);
        void *d = &RawAt<char>(this, 0x10);
        void *b = &RawAt<char>(this, 0x18);
        g_widgetMgr.m_w49D0.Func_ECB60(c, b, 0, d, false, g_fe_56D810, g_fe_467738);
        g_widgetMgr.m_w49D0.Func_ED6C0();
        SetMask(saved);
        RawAt<int>(this, 0x24) = 0;
        return;
    }
    answer = g_widgetMgr.m_w0E70.Poll(0, true);
    if (answer == 4) {
        RawAt<int>(this, 0x24) = 3;
        RawAt<float>(this, 0x2C) = g_k3A7950;
        g_widgetMgr.m_w0E70.Func_CCC90();
        int number = (int)RawAt<float>(this, 0x2C) + 1;
        FormatInt(&number, RawAt<UTF16 *>(this, 0x30), g_textBank->strings[0x126]);
        g_widgetMgr.m_w0E70.SetPrompt(3, RawAt<UTF16 *>(this, 0x30), 1, true);
        MarkPlayersPending();
    }
}

// FUNCTION: 0x0008ab50 (esc561 MATCH 8 -> 0: Func_ECB60 declared (a, c, b, d, ..): the register param b (ECX) after the stack param c, so c's lea avoids ECX and the later scratch picks follow; history: 8 regalloc only: scratch regs rotated at three call set-ups, game lea edx this+8 / eax=left,ecx=text for FormatTextNumber / edx=text for SetPrompt, ours ecx / edx,eax / ecx; tried: pointer locals in 5 orders, locals before the stores, widget pointer local, char *p args, inline &RawAt args, no answer local, else-arm countdown, -= form, text local, split ||, ECB60 stand-in use order: all 8 or worse; suspect: register tie-break from harness stand-in clobbers or caller context, the game's PollPrompts 0x8A940 uses yet another order for the same block; esc324: the driver's direct call removed (game 1 call site, ours 2) = same 8; MarkPlayersPending4's opaque stand-in (game: leaf) is tail-called here, so its clobbers cannot matter; class: regalloc tie; best score 8)
// The countdown: answer 1 re-opens the mask and flags the players, else the timer runs down and
// the screen is left when it expires or everyone is ready; otherwise the remaining time is
// formatted into the prompt.
void COnlineScreen3ABF84::PollCountdown()
{
    int answer = g_widgetMgr.m_w0E70.Poll(0, true);
    if (answer == 1) {
        unsigned saved = RawAt<unsigned>(this, 0x38);
        RawAt<int>(this, 0x38) = 0;
        RawAt<int>(this, 0x3C) = 0;
        g_widgetMgr.m_w0E70.Func_CCC90();
        void *c = &RawAt<char>(this, 0x08);
        void *d = &RawAt<char>(this, 0x10);
        void *b = &RawAt<char>(this, 0x18);
        g_widgetMgr.m_w49D0.Func_ECB60(c, b, 0, d, false, g_fe_56D810, g_fe_467738);
        g_widgetMgr.m_w49D0.Func_ED6C0();
        SetMask(saved);
        RawAt<int>(this, 0x24) = 0;
        MarkPlayersPending4();
        return;
    }
    float left = RawAt<float>(this, 0x2C) - g_timeStep;
    RawAt<float>(this, 0x2C) = left;
    if (left < 0.0f || AllPlayersReady()) {
        BoardShow2();
        return;
    }
    FormatTextNumber(RawAt<UTF16 *>(this, 0x30), 0x126, left);
    if (!RawAt<char>(&g_widgetMgr.m_w0E70, 0xA)) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        g_widgetMgr.m_w49D0.Func_ED140();
        g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0E70.SetPrompt(3, RawAt<UTF16 *>(this, 0x30), 1, true);
    } else {
        g_widgetMgr.m_w0E70.Func_CD190(RawAt<UTF16 *>(this, 0x30));
    }
}

// FUNCTION: 0x0008a940
// Polls the prompt widget: answer 5 restores the widget mask saved at +0x38 and re-lays the sprites
// out, answer 4 leaves the screen (phase 3, state 0x42).
void COnlineScreen3ABF84::PollPrompts()
{
    if (RawAt<char>(RawAt<void *>(g_session, 0x1B8), 0x5D))
        BoardShow2();
    int answer = g_widgetMgr.m_w0E70.Poll(0, true);
    if (answer == 5) {
        unsigned saved = RawAt<unsigned>(this, 0x38);
        RawAt<int>(this, 0x38) = 0;
        RawAt<int>(this, 0x3C) = 0;
        g_widgetMgr.m_w0E70.Func_CCC90();
        void *c = &RawAt<char>(this, 0x08);
        void *d = &RawAt<char>(this, 0x10);
        void *b = &RawAt<char>(this, 0x18);
        g_widgetMgr.m_w49D0.Func_ECB60(c, b, 0, d, false, g_fe_56D810, g_fe_467738);
        g_widgetMgr.m_w49D0.Func_ED6C0();
        SetMask(saved);
        RawAt<int>(this, 0x24) = 0;
        return;
    }
    answer = g_widgetMgr.m_w0E70.Poll(0, true);
    if (answer == 4) {
        g_feFade.m_result = 0x42;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x0008b180 (esc561 MATCH 2 -> 0: Func_ECB60 declared (a, c, b, d, ..), see 0x8AB50; history: two instructions: the lea of this+8 goes through ECX/push ECX where the game uses EDX; tried: pointer locals in all orders incl. the matched PollPrompts c/d/b shape and b,d,c, inline &RawAt args, (char*)this+k and unsigned arithmetic, a self alias, a CB3TableComponent ref local, stand-in use order, one __int64 zero store, int vs unsigned stores, the shared block as a static __forceinline helper (same 2), ECB60 stand-in with an aligned CVec2 frame (4, lost 2 MATCHes); suspect: register tie-break from the real callees' clobber sets (real CCC90/ECB60 not linked), same in PollCountdown 0x8AB50; best score 2)
// Clears the detail text box of the screen when the player pressed back.
void COnlineScreen3ABF84::ResetDetail(const COnlinePlayerInput *player)
{
    if (RawAt<char>(RawAt<void *>(g_session, 0x1B8), 0x5D))
        BoardShow2();
    if (RawAt<short>((void *)player, 0x40) != 0) {
        unsigned mask = RawAt<unsigned>(this, 0x38);
        RawAt<int>(this, 0x38) = 0;
        RawAt<int>(this, 0x3C) = 0;
        g_widgetMgr.m_w0E70.Func_CCC90();
        void *c = &RawAt<char>(this, 0x08);
        void *d = &RawAt<char>(this, 0x10);
        void *b = &RawAt<char>(this, 0x18);
        g_widgetMgr.m_w49D0.Func_ECB60(c, b, 0, d, false, g_fe_56D810, g_fe_467738);
        g_widgetMgr.m_w49D0.Func_ED6C0();
        SetMask(mask);
        RawAt<int>(this, 0x24) = 0;
    }
}

// FUNCTION: 0x0008b0b0
// The countdown (115 s) ends the screen when every player is ready (state 0x41 via BoardShow2, or
// the confirm state 1 with the pad of the active player).
void COnlineScreen3ABF84::Func_8B0B0()
{
    if (!AllPlayersReady())
        return;
    RawAt<float>(this, 0x28) += g_timeStep;
    if (RawAt<float>(this, 0x28) > g_k3A1234) {
        if ((RawAt<unsigned __int64>(this, 0x38) & 0x200000ui64) == 0x200000ui64) {
            BoardShow2();
            return;
        }
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x0008b210
// Opens the board screen with the widget mask `mask`: empties the first six rows, sets the caption
// and starts the fade-in.
bool __stdcall Func_8B210(int mask, C_vt_003ABF04 *screen)
{
    CVec4 aligned16;                    // dead: the game's frame is 16-aligned (and esp,-16)
    ((COnlineScreen3ABF84 *)screen)->Open(mask);
    for (int i = 0; i < 6; i++) {
        g_onlineBoard[i].m_used = 0;
        *(int *)&g_onlineBoard[i].m_pad30[4] = 0;
    }
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0x241]);
    g_widgetMgr.m_w0A7C.Refresh();
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    // esc112: the two layer numbers are separate member reads, +1 first (the game's `lea eax,[ecx+1]; add ecx,2`).
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_active = true;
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
    BoardShow(screen);
    return true;
}

// FUNCTION: 0x0008b370 ?CompareBoardRows@@YAHPBX0@Z
// qsort callback of the board: empty rows last, then the flagged rows (descending +0x10, descending
// score, ascending +0x14), the second-flag rows by float key, the rest by score.
int __cdecl CompareBoardRows(const void *pa, const void *pb)
{
    const char *a = (const char *)pa;
    const char *b = (const char *)pb;
    if (!b[0])
        return -1;
    if (!a[0])
        return 1;
    if (a[1] && !b[1])
        return 1;
    if (b[1] && !a[1])
        return -1;
    if (a[1]) {
        if (*(int *)(a + 0x10) < *(int *)(b + 0x10))
            return 1;
        if (*(int *)(a + 0x10) > *(int *)(b + 0x10))
            return -1;
        if (*(int *)(a + 0x2C) < *(int *)(b + 0x2C))
            return 1;
        if (*(int *)(a + 0x2C) > *(int *)(b + 0x2C))
            return -1;
        if (*(int *)(a + 0x14) < *(int *)(b + 0x14))
            return -1;
        if (*(int *)(a + 0x14) > *(int *)(b + 0x14))
            return 1;
    } else {
        if (a[3]) {
            if (b[3]) {
                if (*(float *)(b + 8) > *(float *)(a + 8))
                    return -1;
                return 1;
            }
        }
        if (a[3])
            return -1;
        if (b[3])
            return 1;
        if (!a[2] && b[2])
            return -1;
        if (a[2] && !b[2])
            return 1;
        if (*(int *)(a + 0x2C) < *(int *)(b + 0x2C))
            return 1;
        if (*(int *)(a + 0x2C) > *(int *)(b + 0x2C))
            return -1;
    }
    return 0;
}

// FUNCTION: 0x0008b300
// Slot 2: adds the row, sorts the board and refreshes the screen.
void C_vt_003ABF04::Slot2(int arg)
{
    CONV_ALIGN_OBJ();
    ((COnlineScreen3ABF84 *)this)->ApplyDecrease(arg);
    qsort(g_onlineBoard, 8, sizeof(SOnlineBoardRow), CompareBoardRows);
    bool flag;
    if (g_widgetMgr.m_w49D0.m_active) {
        g_widgetMgr.m_w49D0.Func_ED140();
        BoardShow(this);
        flag = true;
    } else {
        flag = false;
    }
    BoardApply(flag);
}

extern CFeTextRecord g_fe_56C850[9][5];         // 0x0056C850 the results board records
extern CFeTextRecord g_fe_56D850;               // 0x0056D850 the record template
extern float g_fe_56DF94;                       // 0x0056DF94
static const int kBoardRankIds[6] = { 0x24b, 0x24c, 0x24d, 0x24e, 0x24f, 0x250 };   // 0x003926E4 text ids of the ranks (screens_026.cpp has its own copy)
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                          // 0x1C3A80
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);                         // 0x1C4850

// Copies the record template (0x50 bytes): the CVec2 pairs as dwords, only +0x40 through an XMM register.
static __forceinline void CopyRowRecord(CFeTextRecord &rec, const CFeTextRecord &t)
{
    rec.m_00 = t.m_00;
    *(CVec2 *)&rec.m_10 = *(const CVec2 *)&t.m_10;
    *(CVec2 *)&rec.m_18 = *(const CVec2 *)&t.m_18;
    rec.m_20 = t.m_20;
    *(CVec2 *)&rec.m_30 = *(const CVec2 *)&t.m_30;
    *(CVec2 *)&rec.m_38 = *(const CVec2 *)&t.m_38;
    *(float *)&rec.m_40 = *(const float *)&t.m_40;
    rec.m_44 = t.m_44;
    rec.m_text = t.m_text;
    rec.m_4c = t.m_4c;
}

// One board cell: the template record with its text, left aligned half-height size and the caption colour,
// registered with the row's cell callbacks.
static __forceinline void FillBoardCell(int row, int col, int textId, const CVec4 &caption)
{
    CopyRowRecord(g_fe_56C850[row][col], g_fe_56D850);
    g_fe_56C850[row][col].m_text = (const char *)g_textBank->strings[textId];
    *(CVec2 *)&g_fe_56C850[row][col].m_30 = CVec2(0.0f, 0.5f);
    g_fe_56C850[row][col].m_20.v = caption.v;
    g_fe_467760[row][col].a = (int)DrawFeCellFitA;
    g_fe_467760[row][col].c = (int)&g_fe_56C850[row][col];
    g_fe_467760[row][col].b = (int)FeDrawCellTextA;
}

// FUNCTION: 0x0008b440 ?BoardRowText@@YAXXZ (h16d MATCH 194 -> 0: the id table starts at its first id, 0x3926E4, indexed [i - 1] and [i - (nA + 1)]; nA + 1 written out at every use; nA declared before nB. SUPERSEDED history: h14d 200 -> 194: nA + 1 as one local, both row loops on one `i` from 1 (the game's loop tests and unroll count). Left: the remainder of the first row loop counts down and walks &g_fe_3926E0[i] in the game (66 forms: `i - nA` 199, own counters 402+, a pointer 305, text id by reference no change), nA in EDI and nA + 1 in EBX (ours ECX / EDI), the vector slot. h11d 453 -> 200:CopyRowRecord in CVec2 pairs, every later field through the full global path (no rec / step pointers), the first row loop counts from 0. Left: the game keeps nA + 1 in EBX across the function. Older: w61a 453 kept: the m10..m1c copy as `int m10[4]` in a for / do-while loop 1154 (VC keeps the loop); the jmp + lea esp,[esp]; nop before the unrolled loop is loop-head padding; w52j 477 -> 453: FillBoardCell writes the step a, b, c (the step pointer's base moves to &step->c: the game's `[ecx-8]/[ecx-4]/[ecx]`; the old a, c, b order based it at +4); tried w52j: step store orders (6: 453 / 463 / 465 / 475 / 477 / 479), the m10/m14/m18/m1c copy order x the three best step orders (72; best stays m10, m18, m14, m1c), CVec2 pairs for the dword copies (530+), an inlined CFeTextRecord operator= copy (float members copy through XMM: 817), 50 random orders of the copy block (best 532), the racer counting loop as bool / char / int local, ptr local, while / do-while, `nB += f; nA += !f` (429 but setcc, not the game's branches: not kept), declaration orders of nA/nB/n (no change); the game's BL flag load and the m14-before-m18 store order remain; w51c 477 unchanged: the racer flag read straight in the `if` (no `char finished` local) is the same code; the game's BL load + `test bl,bl` takes EBX, which is why its counts are EDI/ECX; the base of the REMAINDER copies (m10 at [eax+0x188] = game) is rec+0x18 in the game but rec+0x14 in ours even with m18 copied second, and the scheduler loads m1c before m18 there; copy order m10, m14, m1c, m18: 575; structure, frame (0x24), loop shape, callbacks and table indices agree; differs in register allocation: the game keeps the racer counts in EDI/ECX (ours EBX/EDX) and loads the racer flag into BL before the test, the template/caption hoists are in a different order (game: caption XMM0, m3c ESI, m40 XMM1; ours m40 first) and the unrolled loop's pointer base is rec+0x14 (game rec+0x18), which shifts every store offset; tried: CFeTextRecord fields (float copies), SBoardRec with CVec2 pairs, all-int fields, m3c/m40 last in the copy, caption local const / assigned, m18-first copy order (base follows the first copied dword: next try m14 first); esc478 586 -> 477: the base is the offset of the SECOND dword
// copied (m10,m14 -> rec+0x14; m14,m10 -> +0x10; m18,m10 -> +0x10; m10,m18 -> +0x18 = game), so m18 is copied second;
// m10..m1c before v00 moves the movaps (607). Left: the m14/m18 store order, the remainder loop (game: a count-down `dec edi`
// walking &g_fe_3926E0[i]), BL racer flag, nA+1 kept in EBX)
// Lays out the board's text rows: the grid column widths from the finished / unfinished racer counts, a
// record per row copied from the template (one text id per row), and the two group header rows.
void BoardRowText()
{
    int nA = 0;                         // racers still driving: the first group
    int nB = 0;                         // racers that have finished: the second group
    for (int n = 0; n < g_raceState.numRacers; n++) {
        if (g_raceState.racers[n]->progress.finished)
            nB++;
        else
            nA++;
    }
    g_fe_467980[1].a = 8.0f;
    g_fe_467980[0].a = 0.0f;
    // Row nA + 1, after the first group, is the second group's header.
    for (int c = 2; c < nA + 1; c++)
        g_fe_467980[c].a = 6.5f;
    g_fe_467980[nA + 1].a = g_fe_56DF94;
    for (int c = nA + 2; c < nA + 1 + nB; c++)
        g_fe_467980[c].a = 6.5f;

    CVec4 caption;
    caption = g_feFade.m_caption;
    int i;
    for (i = 1; i < nA + 1; i++)
        FillBoardCell(i, 1, kBoardRankIds[i - 1], caption);
    for (; i < RawAt<int>(g_fe_56D810, 8); i++)
        FillBoardCell(i, 1, kBoardRankIds[i - (nA + 1)], caption);

    switch (nA) {
    case 1:
    case 2:
        i = 0;
        break;
    case 3:
    case 4:
        i = 1;
        break;
    case 5:
        i = 2;
    }
    i++;
    FillBoardCell(i, 0, 0xBA0 / 4, caption);
    switch (nB) {
    case 1:
    case 2:
        i = 0;
        break;
    case 3:
    case 4:
        i = 1;
        break;
    case 5:
        i = 2;
    }
    FillBoardCell(nA + 1 + i, 0, 0xBA4 / 4, caption);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
char g_fe_56D810[0x20];                                  // 0x0056d810 (esc62: the whole SFeGrid; 0x8A0E0 writes +0x10..+0x1C)
// ==== end datadefs ====

// A text item of an on-screen prompt (the 0x38-byte block 0x8A610 and 0x8A340 read); placeholder name.
struct SPromptText
{
    CVec4                 colour;       // 0x00
    CVec2                 pivot;        // 0x10
    float                 pad18[2];
    float                 height;       // 0x20 (also the width scale)
    CFont                *font;         // 0x24
    const unsigned short *text;         // 0x28
    int                   b;            // 0x2C
    int                   a;            // 0x30
};

// The owner the text is placed in: origin and scale, and a colour factor.
struct SPromptOwner
{
    char  pad00[0x20];
    CVec2 origin;                       // 0x20
    CVec2 scale;                        // 0x28
    CVec4 colour;                       // 0x30
};

// The placed quad a prompt sprite's draw callback gets (the head of a CHudSprite).
struct SPromptQuad
{
    CVec2 pos;
    CVec2 size;
    CVec4 colour;
};

// FUNCTION: 0x0008a340 ?DrawPromptText@@YAXPBUCVec2@@0PAGPBUSPromptOwner@@PBUSPromptText@@@Z (MATCH with the SPromptQuad + Vec4Min form, ddcb4; the cut mark is the .rdata string L"\x2026")
// Draws a prompt text: when `buf` is given the text is copied there and cut (and "& " appended)
// until it fits `maxSize->x`; then it is laid out by SetPromptText and drawn through the
// resulting sprite's own draw callback in the owner's space.
void DrawPromptText(const CVec2 *anchor, const CVec2 *maxSize, unsigned short *buf,
                    const SPromptOwner *owner, const SPromptText *item)
{
    CVec4 colourMax;
    colourMax.x = 1.0f;
    colourMax.y = 1.0f;
    colourMax.z = 1.0f;
    colourMax.w = 1.0f;
    if (*item->text) {
        const unsigned short *text;
        if (buf) {
            WStrCopy(buf, item->text);
            text = buf;
            float textWidth = HudFontTextWidth(item->font, buf);
            float width = textWidth * item->height;
            if (maxSize->x < width) {
                float ellipsisWidth = HudFontTextWidth(item->font, L"\x2026") * item->height;   // 0x3925AC
                int len = WStrLen(buf);
                width = item->height * HudFontTextWidth(item->font, buf);
                while ((0 < len) && ellipsisWidth + width > maxSize->x) {
                    buf[--len] = 0;
                    width = HudFontTextWidth(item->font, buf) * item->height;
                }
                WStrCat(buf, L"\x2026");
            }
        } else {
            text = item->text;
        }
        CVec2 pos = *anchor + *maxSize * item->pivot;
        CHudSprite sprite;
        sprite.SetPromptText(item->font, &pos, &item->pivot, &item->colour, item->a, item->b, 0, item->height, text, 0, 3.4028235e38f);
        SPromptQuad quad;
        quad.pos = sprite.pos;
        quad.size = sprite.size;
        quad.colour = sprite.colour;
        quad.pos = owner->origin + owner->scale * quad.pos;
        quad.size = owner->scale * quad.size;
        quad.colour = Vec4Min(quad.colour * owner->colour, colourMax);
        sprite.draw((CHudSprite *)&quad, &sprite.u);
    }
}

// The two button names of a prompt (indexes above 9 mean "none") and the prompt box itself.
static __forceinline void ShowButtonPrompt(int prompt, const UTF16 *text, int buttons, int style)
{
    const UTF16 *button1 = 0;
    const UTF16 *button2 = 0;
    if (g_promptButtons[buttons].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[buttons].first]];
    if (g_promptButtons[buttons].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[buttons].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(prompt, text, button1, button2, style, true);
}

// FUNCTION: 0x0008ac70 ?Func_8AC70@COnlineScreen3ABF84@@
// The board's per-frame input in state 0: back (bit 0x20000 asks first, bit 0x800000 asks to start)
// and confirm (bit 0x200000 asks the session owner to start, else the second prompt) with the
// widget mask at +0x38 deciding which prompt box opens.
void COnlineScreen3ABF84::Func_8AC70(const COnlinePlayerInput *player)
{
    unsigned __int64 mask = RawAt<unsigned __int64>(this, 0x38);
    bool askStart = false;
    bool askConfirm = false;
    bool askBack = false;
    if ((mask & 0x20000ui64) == 0x20000ui64)
        askBack = true;
    if ((mask & 0x800000ui64) == 0x800000ui64)
        askStart = true;
    if ((mask & 0x200000ui64) == 0x200000ui64)
        askConfirm = true;
    if (RawAt<bool>(this, 0x20) && RawAt<short>((void *)player, 0x58) != 0) {
        if (askBack) {
            RawAt<int>(this, 0x24) = 1;
            g_widgetMgr.m_w49D0.Func_ED140();
            g_widgetMgr.m_w0D80.Release();
            ShowButtonPrompt(7, g_textBank->strings[0x123], 7, 5);
        } else if (askStart) {
            if (AllPlayersReady()) {
                BoardShow2();
            } else {
                RawAt<int>(this, 0x24) = 2;
                g_widgetMgr.m_w49D0.Func_ED140();
                g_widgetMgr.m_w0D80.Release();
                ShowButtonPrompt(7, g_textBank->strings[0x124], 7, 5);
            }
        } else {
            OnlineScreenBack(3);
        }
    }
    if (RawAt<char>(RawAt<void *>(g_session, 0x1B8), 0x5D))
        BoardShow2();
    if (RawAt<bool>(this, 0x21) && RawAt<short>((void *)player, 0x40) != 0) {
        if (askConfirm) {
            if (g_netSession.IsGameOwner()) {
                if (AllPlayersReady()) {
                    BoardShow2();
                    return;
                }
                RawAt<int>(this, 0x24) = 2;
                g_widgetMgr.m_w49D0.Func_ED140();
                g_widgetMgr.m_w0D80.Release();
                ShowButtonPrompt(7, g_textBank->strings[0x124], 7, 5);
                return;
            }
            RawAt<int>(this, 0x24) = 4;
            g_widgetMgr.m_w49D0.Func_ED140();
            g_widgetMgr.m_w0D80.Release();
            ShowButtonPrompt(3, g_textBank->strings[0x546], 3, 1);
            return;
        }
        int pad = g_game.input.m_b38;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_fe_557838;
        g_feFade.m_phase = 3;
        g_feFade.m_pad = pad;
        PlayFeStartSound();
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const float g_k3A1234 = 115.0f;                   // 0x003A1234
char g_fe_467738[16];                                    // 0x00467738
SFeStep g_fe_467760[9][5];                               // 0x00467760
char g_fe_468678[72];                                    // 0x00468678
CFeTextRecord g_fe_56D250;                               // 0x0056D250
SBoardStyle g_fe_56D6B0[5];                              // 0x0056D6B0
CFeTextRecord g_fe_56D850;                               // 0x0056D850
// ==== end of data ====
