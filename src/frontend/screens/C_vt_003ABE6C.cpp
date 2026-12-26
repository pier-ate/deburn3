// Front-end screen C_vt_003ABE6C (g_screenMgr+0x0D10, the intro/results hand-over; config/tu_split.csv
// tu 193, 0x76010-0x76430: headers H1 H2 H3 H5 H4 H6 H7).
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
#include "core/consts/highlightfade.h"
#include "core/consts/oldnames.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/loadscreen.h"
#include "frontend/screens_026.h"
#include "frontend/feheap.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "gamemodes/modec.h"
#include "gamemodes/modes007.h"
#include "net/netsession_min.h"
#include "game/racers.h"
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "core/conv.h"

// The file's own constants, in the game's order (row 199 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTwoPlayerWaitSeconds = 5.0f;
const float krOnlineWaitSeconds    = 3.0f;
const float krShowDelaySeconds     = 1.0f;

// The screen's layout: two timestamps (0 / negative = unarmed).
struct CTimedScreenView
{
    void *vptr;                         // +0x00
    float m_04;                         // +0x04 time at which the screen leaves (0x76270 second branch)
    float m_08;                         // +0x08 time at which the race result is committed
};

// 0xC8F10 FeTitleSetStyle (frontend/widgetmgr.h).

// FUNCTION: 0x00076010
// Becomes the current screen (phase 0), stamps the pads' last-activity time and, depending on
// the mode, either schedules the result commit or runs it now.
// (esc698) No CONV_ALIGN_NEED() here: the dead double made Activate provider-capable, and LTCG's alignment pass
// (preorder from the roots in link order) reaches it first from OnMessage 0x672C0, an unaligned root, where a
// provider-capable function realigns (`and esp,-8`). The game's has no aligned object of its own.
bool C_vt_003ABE6C::Activate()
{
    CTimedScreenView *view = (CTimedScreenView *)this;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 0;

    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i])
            pads[i]->lastActive = g_audioTime;
    }
    g_game.input.GetPads(pads, 1);
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i])
            pads[i]->lastActive = g_audioTime;
    }

    CModeIface *mode = *(CModeIface **)((char *)g_session + 0x1B8);
    if (mode->Slot37() == 0) {
        view->m_08 = g_audioTime + krShowDelaySeconds;
        return true;
    }
    view->m_08 = -1.0f;
    Func_76110();
    return true;
}

// FUNCTION: 0x00076110 ?Func_76110@C_vt_003ABE6C@@QAEXXZ
// h17d 45 -> MATCH in the harness too (the source is unchanged): the driver's first root is now an unaligned caller of
// Activate, as OnMessage 0x672C0 in the game, and the driver is linked first, so the alignment walk reaches this
// provider-capable function unaligned. Earlier notes: (h5f: with CONV_ALIGN16_OBJ before the fader block it scores 0 in the whole-program link (18 without) and 45 in the harness (36 without), whose alignment walk gives it an aligned entry; a 5th W stand-in, HARNESS-ORDER drv-first, Slot0 called first and an unaligned Activate all stay 45. Only the frame differs (esc649: not the esc646 or 0x769F0 shape: a NEED16 Update stand-in, 4 W16 direct callees, and a second misaligned Activate call site (plain and ALIGN_UNTRUSTED_CALL) all left the `push ecx` pad: ours stays AE through Slot0's aligned call; batches/esc649.md) (esc328: the fader block is already in the esc326 form; CONV_ALIGN16_OBJ in the body before the fader or in a call-free inline helper there: 45, frame vanishes. Game evidence: Slot0 0x76270 enters it 8-aligned (`and esp,-8`), Activate 16-aligned, and no game callee here needs 16 without realigning (C9240/C8F10/D3AF0/BA100 ebp frames without and, B9C30/C4170 realign16 themselves), so the game's need-16 source is still unknown): the game has `push ebp; mov ebp,esp; and esp,-16; sub esp,8` where ours (an aligned-entry callee of Activate) pads with `push ecx`; body, call order and store order are the same; tried: (hk3_05: CONV_ALIGN16_OBJ at top 45, CONV_ALIGN_OBJ at top 36 = no change), dead CVec4 local,CVec4-holding stand-ins for Start/Func_C4170, ALIGN_NEED in the other stand-ins, HarnessEntry provider, CONV_ALIGN16_OBJ (61: frame vanishes), CONV_ALIGN_OBJ (52, no change), layer re-read per index (57); also left: layer+1 is formed by lea before layer+2 in the game, ours inc after; suspect: alignscan says entry not aligned (16 provider), so Activate must not align for it: the ebp8 callee stand-ins (SetText/FeTitleSetStyle/Refresh/Update, SS_NEED = W) make it NEED in ours; best score 52; esc113: fader lo/hi reads through the global at the top (esc112 rule) match the fader block, 52 -> 36, only the frame (B0, epilogue) is left; esc194: the fader block in a `static __forceinline` FeFaderBegin with CONV_ALIGN16_OBJ (the C_vt_003ABEEC form) also drops the pad and gives no realign, 45; the game's frame is realign16 although both callers align for it (alignscan mode=ALIGNED), the same "aligned-entry function that still realigns" shape as PollAuth 0x96520's `and esp,-8`; esc651: the game's `and esp,-16; sub esp,8` plus its two late pushes (esi/edi after the first jne) put every call at esp = 0 mod 16; CONV_ALIGN16_OBJ in the fader block with a 5th W stand-in (E5390), ALIGN_NEED in the CVec4 stand-ins Start/C4170 (769F0's Setup form) and a misaligned third caller (ALIGN_UNTRUSTED_CALL) all 45: the dead CVec4 drops the pad and gives no realign, the misaligned caller does not drop AE (one aligned caller is enough); best score 36)
// Arms the leave timer, shows the caption for the pending request and opens the widgets.
void C_vt_003ABE6C::Func_76110()
{
    CTimedScreenView *view = (CTimedScreenView *)this;
    if (g_frontEndRequest.m_twoPlayers || g_frontEndRequest.m_teams) {
        view->m_04 = g_audioTime + krTwoPlayerWaitSeconds;
        return;
    }
    if (g_fe_5A3759)
        view->m_04 = g_audioTime + krOnlineWaitSeconds;
    else
        view->m_04 = -1.0f;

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
        style = 5;
        break;
    }
    const unsigned short *text = g_frontEndRequest.m_title;
    if (text)
        g_widgetMgr.m_w0A98.SetText(style, text);
    else
        FeTitleSetStyle(&g_widgetMgr.m_w0A98, style);
    g_widgetMgr.m_w6620.Func_E5390();
    g_widgetMgr.m_w0A60.Func_C4170();

    CONV_ALIGN16_OBJ();                 // h5f: the game's `and esp,-16; sub esp,8` frame
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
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
    g_widgetMgr.m_w0A7C.Refresh();
}

// FUNCTION: 0x00076270
// While waiting: commits the race result when the commit time has passed (the local player's
// place, then the next front-end request), leaves when the leave timer runs out, or on accept.
void C_vt_003ABE6C::Slot0()
{
    CTimedScreenView *view = (CTimedScreenView *)this;
    if (view->m_08 > 0.0f) {
        if (!(g_audioTime >= view->m_08))
            return;
        // MATCH_VOLATILE: only form found (plain loses MATCH 0x76270)
        CModeIface *MATCH_VOLATILE mode = *(CModeIface **)((char *)g_session + 0x1B8);
        short place = (short)Func_2B4C0(g_73B8AC, g_netSession.m_localPlayerId) + 1;
        g_raceState.racerPool[0].progress.rank = place;
        *(short *)&g_block73B8A0 = place;
        Func_61FC0(&g_frontEndRequest);
        Func_76110();
        view->m_08 = -1.0f;
        return;
    }
    if (view->m_04 > 0.0f) {
        if (g_feFade.m_phase != 5)
            return;
        if (g_audioTime > view->m_04)
            BeginScreenExit(false);
        return;
    }
    switch (g_feFade.m_phase) {
    case 2:
    case 5:
        if (g_widgetMgr.m_w6620.Raw<bool>(0x204)) {
            if (g_game.input.MenuAccept(0)) {
                BeginScreenExit(false);
            } else if (!g_widgetMgr.m_w0D80.m_active) {
                g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
            }
        } else if (g_game.input.MenuAccept(0)) {
            g_widgetMgr.m_w6620.Raw<float>(0x13C) = krPopupWidth;
        }
        break;
    }
}
