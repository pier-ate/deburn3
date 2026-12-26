// Front-end screens (config/tu_split.csv tu 244, 0x8D740-0x8DC60: headers H1 H2 H3 H5 H4 H6).
// Func_8D790's SetMode(0) skips the m_mode == 4 test (esc421): CMusicPlayer::SetModeForwarded (g1).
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

// The file's own constants, in the game's order (row 245 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krAttractIdleSeconds = 90.0f;
const float krAcceptDelaySeconds = 2.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants245(float r) { return r * krPopupWidth; }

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

// The title sprite's set-up through a wrapper with no aligned object (esc44: keeps SetupFull's three
// register params, this=EAX/pivot=ECX/anchor=EDX, under the caller's CVec2 locals, R11).
static __forceinline void SplashSetupFullW(CFeSpriteDef *spr, const CVec2 *anchor, const CVec2 *pivot)
{
    ((CFeTitleSprite *)spr)->SetupFull(anchor, pivot);
}

// The same for C_vt_003AB510::Func_EE710 (this=EBX, esc57).
static __forceinline bool SplashRealignW(C_vt_003AB510 *w)
{
    return w->Func_EE710();
}

// FUNCTION: 0x0008d790 ?Func_8D790@@YG_NPAVC_vt_003ABF14@@@Z
// (esc421 199 -> MATCH: `char` loop counters keep both player loops as runtime loops (CInput::GetPads'
// form; an int counter unrolls and folds the array away); SetupFull through the esc44 wrapper (R11);
// behaviour fix: the (0, y) vector is the ANCHOR (EDX) and (0, 0) the PIVOT (ECX), the draft had them
// swapped; the inlined SetMode(0) forwards the stored mode: SetModeForwarded.)
// Starts the splash screen: makes it the current screen (phase 0), stamps the online players with the
// clock, sets up the title backdrop sprite, opens the front-end widgets and drops the music to mode 0.
bool __stdcall Func_8D790(C_vt_003ABF14 *screen)
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 0;
    COnlinePlayerInput *players[4];
    for (char i = 0; i < 4; i++)
        players[i] = &g_onlinePlayers[i];
    for (char i = 0; i < 4; i++) {
        if (players[i])
            *(float *)((char *)players[i] + 0x184) = g_audioTime;
    }
    CB3HeadingComponent &w = g_widgetMgr.m_w0A98;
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
    w.m_10 = g_feFade.m_texDict.Alloc(g_feFade.m_texDict.m_textureId, layer);
    float extra = 0.0f;
    if (g_feFade.m_phase != 0)
        extra = g_fe_5707B0;
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(0.0f, g_fe_5707EC + extra);
    SplashSetupFullW(w.m_10, &anchor, &pivot);
    SplashRealignW(&g_widgetMgr.m_w4AD0);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0D08.Func_C9F50();
    g_widgetMgr.m_w0A7C.Refresh();
    g_musicPlayer.SetModeForwarded(0);
    *(int *)((char *)screen + 0x14) = 0;
    *(float *)((char *)screen + 0x18) = g_audioTime;
    return true;
}

// FUNCTION: 0x0008da30 ?Slot0@C_vt_003ABF14@@
// (sv67_09/esc139: the old residual, `or al,0xff` before `mov ebx,1`, was ButtonAPressed's declaration
// order; it matches with (bool edge, char player), R9.)
// Idle splash screen (phase 5 only): after 90 s without input it leaves with the back cue; in
// state 0 accept (any pad, edge) after a 2 s delay either asks the link prompt (a pending link
// event) or leaves forward; in state 1 accept does the forward exit directly.
void C_vt_003ABF14::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    int *state = (int *)((char *)this + 0x14);
    float *startTime = (float *)((char *)this + 0x18);
    if (g_game.input.IdleTime(-1) > krAttractIdleSeconds) {
        g_feFade.m_result = 5;
        g_feFade.m_startFlag = true;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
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
        if (!g_game.input.MenuAccept(1))
            return;
        if (!(g_audioTime > *startTime + krAcceptDelaySeconds))
            return;
        g_feFade.m_pad = g_game.input.m_b38;
        break;
    case 0:
        if (!g_game.input.ButtonAPressed(true, -1))
            return;
        if (!(g_audioTime > *startTime + krAcceptDelaySeconds))
            return;
        if ((char)XNetLinkTakePending(&g_xnetLink)) {
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = *(const unsigned short *const *)((char *)strings + 0x278);
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0xF, false);
            *state = 1;
            return;
        }
        g_feFade.m_pad = g_game.input.m_b38;
        break;
    default:
        return;
    }
    g_feFade.m_result = 1;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 3;
    if (!g_sfx.m_started) {
        g_sfx.m_started = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}
