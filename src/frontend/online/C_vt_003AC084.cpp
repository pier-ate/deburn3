// Online menu screen C_vt_003AC084 (g_screenMgr+0x6E20 and +0x9500) (config/tu_split.csv tu 250,
// 0x968F0-0x96A8B; no .CRT$XCU segment). 0x96A90 is not part of this TU: it is slot 0 of
// C_vt_003ABF84 and heads C_vt_003ABF84.cpp (split correction).
#include "core/inobject.h"
#include "core/conv.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/onlinescreens.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "frontend/widgetmgr.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"

// FUNCTION: 0x000968f0 ?Slot0@COnlineScreen3AC084@@
// Accept fades to the next screen; back, or the online home button (MenuPressed10), backs out.
void COnlineScreen3AC084::Slot0()
{
    if (g_feFade.m_phase == 5) {
        if (g_game.input.MenuAccept(0)) {
            OnlineScreenAccept();
            return;
        }
        if (g_game.input.MenuBack(0)) {
            OnlineScreenBack(3);
            return;
        }
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
        if (g_game.input.MenuPressed10(0))
            OnlineScreenBack(0x24);
    }
}

// The online screens' shared per-frame update (0x8A730: this=EAX, the active player's input record
// in EDI) and the title text box.
struct COnlinePlayerInput;
#define g_onlinePlayers IN_OBJECT(g_game, 0x7584, COnlinePlayerInput (*)[])  // 0x004AE724, stride 0x188
#define g_onlineActivePlayer IN_OBJECT(g_game, 0x7ba5, signed char *)  // 0x004AED45
extern const float g_k395D54;                   // 0x00395D54 140.0f (core/rdataconst.h; the title width here)
void UpdateOnlineScreen(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player);   // 0x8A730

// The game mode's slot 17 (+0x44) returns the title text (the base declares `void V17()`).
struct CModeTitle
{
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4();
    virtual void v5(); virtual void v6(); virtual void v7(); virtual void v8(); virtual void v9();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual void v15(); virtual void v16();
    virtual int GetTitle();
};

static inline void SetTitleText(const unsigned short *title)
{
    CONV_ALIGN_OBJ();
    g_widgetMgr.m_w0D08.SetText(title, 1, 0, g_k395D54);
}

// esc682 (esc568 wrapper; tools/hubscan.py depth-4 culprit of WStrFormat 0x1B2FF0's EBX, path Slot0 ->
// UpdateOnlineScreen -> PollCountdown -> FormatTextNumber -> FormatInt). Wrappers at the three lower levels
// (in C_vt_003ABF04) did not give EBX back; only this one at the aligned holder did.
static __forceinline void BoardUpdate(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player)
{
    UpdateOnlineScreen(screen, player);
}

// FUNCTION: 0x00096a90
// The `and esp,-8` provider frame needs 4 W: its own deleted CVec2, aligned-mode 0x8A730 and 0xCAD00,
// and the inlined title helper's deleted CVec2.
// Slot 0 of the leaderboard screen: updates the screen, then re-sets the title text when the
// game mode's title (mode slot 17) changes.
void COnlineScreen3ABF84::Slot0()
{
    CONV_ALIGN_OBJ();
    if (g_feFade.m_phase == 5) {
        COnlinePlayerInput *player = (COnlinePlayerInput *)((char *)g_onlinePlayers + g_onlineActivePlayer * 0x188);
        BoardUpdate(this, player);
        if (g_game.current && g_game.current->mode) {
            CB3GameMode *mode = g_game.current->mode;
            int title = ((CModeTitle *)mode)->GetTitle();
            int *shown = (int *)((char *)this + 0x40);
            if (*shown != title) {
                *shown = title;
                SetTitleText((const unsigned short *)title);
            }
        }
    }
}
