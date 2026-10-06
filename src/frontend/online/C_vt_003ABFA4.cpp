// Terms-of-service text screen C_vt_003ABFA4 (g_screenMgr+0x9518) (config/tu_split.csv tu 263,
// 0xA66A0-0xA6EE0, .CRT$XCU segment 249: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <math.h>
#include "frontend/online/screens_C_vt_003ABFA4.h"

// The text box (0x4057B0-0x4057C8, initialised data) and the TU's dynamically initialised values
// derived from it (0x56EE18-0x56EE44).
static CVec2f s_boxPos   = { 48.0f, 96.0f };
static CVec2f s_boxSize  = { 544.0f, 224.0f };
static CVec2f s_boxPivot = { 0.5f, 0.0f };
static float  s_listY    = 368.0f;
static CVec2f s_scrollAnchor = { s_boxSize.x + s_boxPos.x + 8.0f, s_boxPos.y };
static float  s_scrollHeight = s_boxSize.y;

// FUNCTION: 0x000a6df0
// Slot 1: frees the downloaded text (CLobbyClient::FreeWebText inlined), the transfer and the
// UTF-16 copy.
void COnlineScreen3ABFA4::Slot1()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    if (lobby->m_webText) {
        g_onlineFree(lobby->m_webText);
        lobby->m_webText = 0;
    }
    if (lobby->m_webHttp) {
        ProtoHttpDestroy(lobby->m_webHttp);
        lobby->m_webHttp = 0;
    }
    if (m_wide) {
        g_onlineFree(m_wide);
        m_wide = 0;
    }
}

// FUNCTION: 0x000a6e50
// Starts downloading the terms text: from the URL in the lobby configuration, or the default.
void StartTextDownload()
{
    char url[0x100] = "";
    const char *source = "http://msgconn.beta.ea.com/easo/cso05/pub/TOSAC.txt";
    CLobbyClient *lobby = &g_netSession.m_lobby;
    lobby->GetConfigUrl(url, sizeof(url));
    if (url[0])
        source = url;
    lobby->m_webHttp = ProtoHttpCreate(0x2000);
    lobby->m_webReceived = 0;
    lobby->m_webSize = 0;
    lobby->m_webPollsLeft = 0x708;
    ProtoHttpGet(lobby->m_webHttp, source, 3);
    lobby->m_webText = 0;
}

// FUNCTION: 0x000a66a0 ?Activate@COnlineScreen3ABFA4@@ (NONMATCHING: the game has an `and esp,-8` EBP frame with an unused 4-byte local, so `this` stays at [ebp+8] and ESI/EBX allocation shifts; same unexplained frame as 0x73AE0/0x7E960/0x85170; tried: dead CVec2 local (removed with the frame), double temp for ceil, named struct)
// Called by the online flow state 0x6EC49 (this on the stack): shows the text box and the
// "accept / decline" menu, and starts the download.
bool COnlineScreen3ABFA4::Activate()
{
    SetCurrentScreen(this);
    m_wide = 0;
    m_text = 0;
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[0x3C7]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w4A70.Setup(&s_boxPos, &s_boxSize, g_textBank->strings[0xB8], 0x65);
    m_view.count = (short)ceil(g_widgetMgr.m_w4A70.m_text->size.y * (1.0f / 27.0f));
    m_view.pos = 0;
    g_widgetMgr.m_w6078.Init((const CVec2 *)&s_boxPivot, &m_view, (const CVec2 *)&s_scrollAnchor,
                             s_scrollHeight);
    m_list.pos = 0;
    m_list.count = 2;
    CMenuItem *item = m_items;
    m_items[0].text = g_textBank->strings[0x3C8];
    item->enabled = false;
    item->highlight = false;
    m_items[1].text = g_textBank->strings[0x3C9];
    m_items[1].enabled = false;
    m_items[1].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, s_listY, 30.0f, 40.0f, &m_list, m_items, false, kScreenWidth, false);
    StartTextDownload();
    m_state = 2;
    return true;
}
