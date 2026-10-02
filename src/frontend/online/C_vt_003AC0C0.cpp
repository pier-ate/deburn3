// Online terms-of-service screen C_vt_003AC0C0 (config/tu_split.csv tu 260, 0xA52F0-0xA6140,
// .CRT$XCU segment 247: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"

// FUNCTION: 0x000a57a0 ?FreeBuffers@COnlineScreen3AC0C0@@
// Releases the download's buffers and the terms text.
void COnlineScreen3AC0C0::FreeBuffers()
{
    if (g_fe_57C1C4) {
        g_onlineFree(g_fe_57C1C4);
        g_fe_57C1C4 = 0;
    }
    if (g_fe_57C1B8) {
        ProtoHttpDestroy(g_fe_57C1B8);
        g_fe_57C1B8 = 0;
    }
    if (m_text) {
        g_onlineFree(m_text);
        m_text = 0;
    }
}

// FUNCTION: 0x000a5d80 ?ShowLoadFailedPrompt@COnlineScreen3AC0C0@@
// The terms text could not be loaded: close the entry widget's blocks and say so.
void COnlineScreen3AC0C0::ShowLoadFailedPrompt()
{
    m_state = 0xb;
    g_fe_55496A = false;
    g_feTexDict.Free(g_fe_554990, g_fe_554968 + 1);
    if (g_fe_554994) {
        g_feTexDict.Free(g_fe_554994, g_fe_554968);
        g_fe_554994 = 0;
    }
    g_fe_554990 = 0;
    FeSetPrompt(7, g_textBank->strings[0xB2], 5, false);
}

// FUNCTION: 0x000a5e70 ?ShowDeclinePrompt@COnlineScreen3AC0C0@@
void COnlineScreen3AC0C0::ShowDeclinePrompt()
{
    m_state = 0xc;
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    FeSetPrompt(7, g_textBank->strings[0xB3], 5, false);
}

// FUNCTION: 0x000a5e30 ?PollAccept@COnlineScreen3AC0C0@@
// The accept / decline prompt: 4 accepts, 5 declines.
void COnlineScreen3AC0C0::PollAccept()
{
    switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
    case 4:
        m_agreed = 1;
        ShowDeclinePrompt();
        break;
    case 5:
        m_agreed = 0;
        ShowDeclinePrompt();
        break;
    }
}

// FUNCTION: 0x000a60c0 ?PollDone@COnlineScreen3AC0C0@@
void COnlineScreen3AC0C0::PollDone()
{
    // Two identical cases (the game compares 4 and 5 with sub/dec, not a range check).
    switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
    case 4:
        g_fe_557A68 = 0x13;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        break;
    case 5:
        g_fe_557A68 = 0x13;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
        break;
    }
}
