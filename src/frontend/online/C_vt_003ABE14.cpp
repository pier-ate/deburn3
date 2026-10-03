// The online prompt screen C_vt_003ABE14 (g_screenMgr+0x6DF4) (config/tu_split.csv tu 271,
// 0xAF7B0-0xB0460, .CRT$XCU segment 256: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABE14.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"

// FUNCTION: 0x000af960 ?Slot0@COnlineScreen3ABE14@@
void COnlineScreen3ABE14::Slot0()
{
    if (g_feScreenPhase != 5)
        return;

    switch (m_state) {
    case 0:
        State0();
        break;
    case 1:
        State1();
        break;
    case 2:
        PollAccept();
        break;
    case 4:
        State4();
        break;
    case 3:
        State3();
        break;
    case 5:
        PollPrompt();
        break;
    }
}

// FUNCTION: 0x000afb60 ?PollPrompt@COnlineScreen3ABE14@@
void COnlineScreen3ABE14::PollPrompt()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        g_widgetMgr.m_w0E70.Func_CCC90();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000afbe0 ?CancelWait@COnlineScreen3ABE14@@
void COnlineScreen3ABE14::CancelWait()
{
    switch (m_state) {
    case 1:
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        break;
    }
}

// FUNCTION: 0x000b0160 ?PollAccept@COnlineScreen3ABE14@@
void COnlineScreen3ABE14::PollAccept()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_feFlag_55927F = false;
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 1;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000b01f0 ?OnlineSetLeavePrompt@@YAX_NPAX@Z (NONMATCHING: the push ecx pad now matches (esc7 R7c: two stack args, address taken in aligned mode); left: the game hoists the g_promptButtons[2].first load above the text-bank branch; tried: FeSetPrompt inline helper with if/else and ternary titles, open-coded button lookups with <=9 / <10, first/second locals, aligned caller of the pointer)
// A callback (its address is stored in the lobby handler slot 0x57C2BC by 0xB0270): the two-button
// prompt 2 with one of two titles.
void OnlineSetLeavePrompt(bool variant, void *user)
{
    g_widgetMgr.m_w0E70.Func_CCC90();
    FeSetPrompt(2, variant ? g_textBank->strings[0x49] : g_textBank->strings[0x4a], 0, false);
}
