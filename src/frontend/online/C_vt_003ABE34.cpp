// The Xbox Live sign-in / account screen C_vt_003ABE34 (config/tu_split.csv tu 274,
// 0xB2FA0-0xB4650 (the first 0x10 bytes are the tail of 0xB2E50), .CRT$XCU segment 259: headers
// H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABE34.h"
#include "net/netsession_min.h"
#include "audio/musicplayerdata.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include <string.h>
#include <xtl.h>                        // XLaunchNewImageA, LAUNCH_DATA (Xbox-specific)

// 0x31AAD1 (XONLINE library): shuts the online session down; 0x210CC0: the game's session helper.
extern "C" int __stdcall XOnlineFn_31AAD1(int arg);
extern void SessionHelper_210CC0(int seq, int arg);

extern CFeHelpText g_fe_46889C;         // 0x0046889C

// The fields of the screen Activate fills (COnlineScreen3ABE34 keeps them as padding).
struct CSignInScreenView
{
    void           *m_vptr;             // +0x00
    bool            m_04;               // +0x04
    char            m_pad05[0x36 - 0x05];
    bool            m_36;               // +0x36
    char            m_pad37[0x114 - 0x37];
    int             m_114;              // +0x114
    char            m_pad118[0x2d0 - 0x118];
    unsigned short *m_texts[0x28];      // +0x2D0 forty text buffers of 0x20 bytes
    unsigned short *m_370;              // +0x370 the 0x400-byte text buffer
    int             m_374;
    int             m_378;              // +0x378
};

// FUNCTION: 0x000b2fb0 ?OnlineMessageGroup@@
int OnlineMessageGroup(unsigned kind)
{
    switch (kind) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 8;
    case 8:
        return 9;
    default:
        return 2;
    }
}

// FUNCTION: 0x000b44d0 ?Func_B44D0@COnlineScreen3ABE34@@
// Starts the lobby connection once the session is up, then continues the sign-in (this ESI).
void COnlineScreen3ABE34::Func_B44D0()
{
    if (g_netSession.Func_FC5D0(1) == 1) {
        m_110 = 1;
        g_netSession.m_lobby.Func_1B9480(0x4D2, NetSessionLobbyCallbackA, &g_netSession,
                                         NetSessionLobbyCallbackB, &g_netSession, g_language);
        Func_B3340();
    }
}

// FUNCTION: 0x000b4520 ?OnlineShowBackPrompt@@
void OnlineShowBackPrompt()
{
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    FeSetPrompt(7, g_textBank->strings[0x86], 5, false);
}

// FUNCTION: 0x000b4590 ?PollExitPrompt@COnlineScreen3ABE34@@ (NONMATCHING only the 0x63B00 stand-in call set-up differs (our stand-in takes the byte flag on the stack, the game in DL); every other instruction in the harness diff matches; tried: param orders, unsigned char/bool/int flag, OnlFast sink forms, member form)
// Polls the exit prompt: confirming (4) runs the screen's exit action (reboot into the dashboard
// or log off), 5 leaves the screen with the stored result.
void COnlineScreen3ABE34::PollExitPrompt()
{
    int r = g_widgetMgr.m_w0E70.Poll(0, true);
    if (r == 4) {
        switch (m_380) {
        case 0: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            *(DWORD *)&data = 7;
            XLaunchNewImageA(NULL, &data);
            break;
        }
        case 1: {
            LAUNCH_DATA data;
            memset(&data, 0, sizeof(data));
            *(DWORD *)&data = 9;
            XLaunchNewImageA(NULL, &data);
            break;
        }
        case 2:
            XOnlineFn_31AAD1(0);
            break;
        default:
            SessionHelper_210CC0(*(int *)((char *)&g_netSession + 0x9344), 0);
            break;
        }
    } else if (r == 5) {
        FeStartScreenBack(&g_feFade, m_37c, false);
    }
}

// FUNCTION: 0x000b3020 ?Activate@COnlineScreen3ABE34@@ (NONMATCHING all of the body matches except: the game puts the g_feCurrentScreen compare first (cmp [mem],imm) and sets ebx=0 separately in each arm, ours hoists xor ebx above it; push 1 / count=1 are separate immediates in the game (ours shares EDI=1); SetHelp stand-in convention not reproduced (this=EAX, help=EBX): harness issue; tried: text-heap loop forms (now matches), store order of g_fe_46889C)
// Makes this the current screen: text buffers, the title widgets and help line, then either
// continues the connection (a session message is pending) or shows the sign-in text, and plays the
// front-end cue once.
bool COnlineScreen3ABE34::Activate()
{
    CSignInScreenView *view = (CSignInScreenView *)this;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    for (int i = 0; i < 0x28; i++) {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 0x10;
        view->m_texts[i] = text;
    }
    unsigned short *buffer = g_feTextHeap;
    g_feTextHeap += 0x200;
    view->m_370 = buffer;
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = g_textBank->strings[0xA5];
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 1);
    view->m_114 = -1;
    view->m_04 = false;
    view->m_36 = false;
    m_390 = 0;
    m_380 = 3;
    if (*((char *)&g_netSession + 0x92e8)) {
        Func_B3340();
        m_110 = 1;
    } else {
        m_110 = 0;
        if (g_widgetMgr.m_w0A98.m_active)
            g_widgetMgr.m_w0A98.Release();
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x76]);
    }
    view->m_378 = 0;
    if (!g_sfx.m_verticalStarted) {
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
    return true;
}
