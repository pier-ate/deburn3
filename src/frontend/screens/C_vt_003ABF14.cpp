// Front-end screens (config/tu_split.csv tu 244, 0x8D740-0x8DC60: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "cg1/xnetlink.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/online/screens_xblserver.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "game/raceobj.h"
#include "core/textbank.h"
#include "frontend/fetitle.h"
#include "audio/musicplayer.h"
#include "frontend/online/screens_C_vt_003ABF34.h"      // g_onlinePlayers

// FUNCTION: 0x0008d760
// Reads and clears the link's pending flag at +0xC6; true when both +0xC5 and the pending flag
// were set. this=EAX, one caller (0x8DB83, g_xnetLink).
int XNetLinkTakePending(CXNetLink *link)
{
    bool pending = link->m_liveC6;
    link->m_liveC6 = false;
    if (link->m_liveC5 && pending)
        return 1;
    return 0;
}

extern float g_fe_5707B0;               // 0x005707B0
extern float g_fe_5707EC;               // 0x005707EC

// FUNCTION: 0x0008d790 ?Func_8D790@@YG_NPAVC_vt_003ABF14@@@Z (NONMATCHING logic complete and compiling in the harness, but the optimizer folds away the four-pointer player array (ours stamps the four +0x184 floats with constant addresses) while the game keeps a runtime fill loop (ecx=esp+0x18; [ecx]=eax; eax+=0x188) and a second null-checking loop, so the whole prologue/frame (sub esp,0x1c vs 0x14) and the schedule of the widget stores differ; one attempt only; tried: plain pointer array + null test)
// Starts the splash screen: makes it the current screen (phase 0), stamps the online players with the
// clock, sets up the title backdrop sprite, opens the front-end widgets and drops the music to mode 0.
bool __stdcall Func_8D790(C_vt_003ABF14 *screen)
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 0;
    COnlinePlayerInput *players[4];
    for (int i = 0; i < 4; i++)
        players[i] = &g_onlinePlayers[i];
    for (int i = 0; i < 4; i++) {
        if (players[i])
            *(float *)((char *)players[i] + 0x184) = g_audioTime;
    }
    C_vt_003AB490 &w = g_widgetMgr.m_w0A98;
    int layer = w.m_layer;
    w.m_active = true;
    w.m_0B = false;
    w.Raw<char>(0x26) = 5;
    w.Raw<short>(0x24) = 0xF90;
    w.Raw<int>(0x20) = 0;
    w.Raw<float>(0x1C) = -1.0f;
    w.Raw<char>(0x27) = 0;
    w.Raw<char>(0x28) = 0;
    w.m_0c = 0;
    w.m_10 = g_feTexDict.Alloc(g_feTexDict.m_textureId, layer);
    float extra = 0.0f;
    if (g_feScreenPhase != 0)
        extra = g_fe_5707B0;
    CVec2 anchor(0.0f, 0.0f);
    CVec2 pivot(0.0f, g_fe_5707EC + extra);
    ((CFeTitleSprite *)w.m_10)->SetupFull(&anchor, &pivot);
    g_widgetMgr.m_w4AD0.Func_EE710();
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0D08.Func_C9F50();
    g_widgetMgr.m_w0A7C.Refresh();
    g_musicPlayer.SetMode(0);
    *(int *)((char *)screen + 0x14) = 0;
    *(float *)((char *)screen + 0x18) = g_audioTime;
    return true;
}

// FUNCTION: 0x0008da30 ?Slot0@C_vt_003ABF14@@ (NONMATCHING state-0 arm: game sets `or al,0xff` before `mov ebx,1`, we load ebx first; everything else matches; tried: case order swap, (bool)/(char) cast on XNetLinkTakePending, real game_001/002 CInput bodies in the driver instead of stand-ins (no change); suspect: scheduler tie between the AL arg and the shared EBX=1 constant, not the callee; best score 6)
// Idle splash screen (phase 5 only): after 90 s without input it leaves with the back cue; in
// state 0 accept (any pad, edge) after a 2 s delay either asks the link prompt (a pending link
// event) or leaves forward; in state 1 accept does the forward exit directly.
void C_vt_003ABF14::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    int *state = (int *)((char *)this + 0x14);
    float *startTime = (float *)((char *)this + 0x18);
    if (g_race.input.IdleTime(-1) > 90.0f) {
        g_fe_557A68 = 5;
        g_feFlag_55927F = true;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    switch (*state) {
    case 1:
        if (!g_race.input.MenuAccept(1))
            return;
        if (!(g_audioTime > *startTime + 2.0f))
            return;
        g_fe_557A6C = g_race.input.m_b38;
        break;
    case 0:
        if (!g_race.input.ButtonAPressed(-1, true))
            return;
        if (!(g_audioTime > *startTime + 2.0f))
            return;
        if ((char)XNetLinkTakePending(&g_xnetLink)) {
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = *(const unsigned short *const *)((char *)strings + 0x278);
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[0].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
            if (g_promptButtons[0].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0xF, false);
            *state = 1;
            return;
        }
        g_fe_557A6C = g_race.input.m_b38;
        break;
    default:
        return;
    }
    g_fe_557A68 = 1;
    g_feFlag_55927F = false;
    g_feScreenTimer = g_fe_557838;
    g_feScreenPhase = 3;
    if (!g_sfx.m_started) {
        g_sfx.m_started = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}
