// Front-end screens (config/tu_split.csv tu 178, 0x717B0-0x722C0: headers H1 H2 H3 H5 H4 H6 H7).
// Only small pieces are decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4E0.h"      // FeLobbyPageTextId (0xBCEF0)

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SWStrArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

extern int g_gameMode;                  // 0x00463AF4
extern int g_fe_463AFC;                 // 0x00463AFC
extern int g_fe_463B20;                 // 0x00463B20 the player slot (0/1) being shown
extern unsigned char g_fe_463C63;       // 0x00463C63
extern unsigned short *g_feTextHeap;    // 0x00559278 bump allocator for screen texts
extern UTF16 g_playerNames[][18];       // 0x004CFAD4 (g_race+0x28934), 0x24 bytes per player
void FormatOneString(const UTF16 *const *arg, const UTF16 *fmt, UTF16 *dst);   // 0x72290 (below)

// FUNCTION: 0x00071f30 (NONMATCHING structure matches; differs: game pushes ebx+esi at entry (sub esp,0x44) where we shrink-wrap esi only (0x40), and the load order of fmt/heap pointer/arg store in the two formatting arms; tried: shared tail vs per-arm SetText, case 9 vs if(mode!=9), arg/fmt/dst declaration orders)
// Sets the page header text (widget g_widgetMgr+0xA98, style 0xE) for the screen opened with `mode`
// and `id` (Show 0x717B0 stores both): a lobby page title when an id is given, else a per-mode text.
void __fastcall FeSetScreenHeader(int mode, CgsID id)
{
    switch (g_gameMode) {
    case 0:
    {
        int textId = 0x16A;
        if (id != 0)
            textId = FeLobbyPageTextId(mode);
        else if (mode != 9) {
            switch (mode) {
            case 0: textId = 0xA7F; break;
            case 1: textId = 0xA80; break;
            case 2: textId = 0xA81; break;
            case 3: textId = 0xA82; break;
            case 4: textId = 0xA83; break;
            case 5: textId = 0xA84; break;
            case 6: textId = 0xA85; break;
            }
        }
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[textId]);
        break;
    }
    case 2:
        if (g_fe_463AFC == 4) {
            if (g_fe_463C63) {
                g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1EA]);
            } else {
                const UTF16 *arg = g_textBank->strings[0x2F4 + g_fe_463B20];
                const UTF16 *fmt = g_textBank->strings[0x9CE];
                UTF16 *dst = g_feTextHeap;
                g_feTextHeap += 0x29;
                FormatOneString(&arg, fmt, dst);
                g_widgetMgr.m_w0A98.SetText(0xE, dst);
            }
        } else {
            const UTF16 *fmt = g_textBank->strings[0x9CE];
            UTF16 *dst = g_feTextHeap;
            g_feTextHeap += 0x29;
            SWStrArg a;
            a.buf[0] = 0;
            a.text = g_playerNames[g_fe_463B20 % 2];
            WStrFormat(dst, fmt, a.text ? a.text : a.buf, 0, 0, 0);
            g_widgetMgr.m_w0A98.SetText(0xE, dst);
        }
        break;
    default:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1EA]);
        break;
    }
}

// FUNCTION: 0x00072290
// Formats `fmt` with one string argument (*arg, or an empty string when it is null) into dst.
void FormatOneString(const UTF16 *const *arg, const UTF16 *fmt, UTF16 *dst)
{
    SWStrArg a;
    a.buf[0] = 0;
    a.text = *arg;
    WStrFormat(dst, fmt, a.text ? a.text : a.buf, 0, 0, 0);
}
