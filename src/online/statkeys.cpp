// Online stat/ranking screen helpers (config/tu_split.csv: 0xB4A20-0xB50C0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "net/netsession_min.h"
#include "online/statkeys.h"

// FUNCTION: 0x000b4a90
void __stdcall ShowLobbyError(int code)
{
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    const unsigned short *text = g_textBank->strings[g_netSession.ErrorTextId(code)];
    FeSetPrompt(2, text, 0, false);
}
