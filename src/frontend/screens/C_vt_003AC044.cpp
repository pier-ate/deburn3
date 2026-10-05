// Front-end screens (config/tu_split.csv tu 178, 0x717B0-0x722C0: headers H1 H2 H3 H5 H4 H6 H7).
// Only small pieces are decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4E0.h"      // FeLobbyPageTextId (0xBCEF0)
#include "frontend/felobby.h"
#include "frontend/screenmgr.h"
#include "frontend/C_vt_003AB4C0.h"
#include "camera/cartables.h"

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

// FUNCTION: 0x000720b0 (NONMATCHING structure written from the disassembly but not matching: ours receives this on the stack and caches m_state/m_pos in EBX/EBP across the Release/SetHelpOne calls where the game reloads them (this stays in EDI); tried: g_feLobby vs g_widgetMgr.m_w61C0 views, escaping g_widgetMgr/g_feLobby in the driver, call through a pointer variable)
// Refreshes the prompt-button overlay (g_widgetMgr+0xD80) for the lobby list cursor: the arrow, page and
// accept bits of its flag mask and the help text under the cursor; nothing while the lobby is busy.
void C_vt_003AC044::Func_720B0()
{
    if (g_widgetMgr.m_w61C0.m_state != 0) {
        m_35 = true;
        return;
    }
    if (m_35) {
        if (m_id == 0) {
            g_widgetMgr.m_w0D08.Release();
            int sel = g_widgetMgr.m_w61C0.m_pos;
            if (!g_widgetMgr.m_w61C0.EntryFlag(sel)) {
                int car = FindCarIndex(((CFeLobby *)&g_widgetMgr.m_w61C0)->SlotCar(sel));
                int textId = car > -1 ? g_carNameIds[car] : 0x4EA;
                g_widgetMgr.m_w0D08.SetHelpOne(g_textBank->strings[textId], 0, 80.0f);
            } else {
                g_widgetMgr.m_w0D08.Func_C9F50();
            }
        }
        m_35 = false;
    }
    C_vt_003AB5D0 &w = g_widgetMgr.m_w0D80;
    unsigned __int64 mask = w.Raw<unsigned __int64>(0x10);
    int old = w.Raw<int>(0x18);
    int flags = 0;
    if (g_widgetMgr.m_w61C0.m_state == 0) {
        if (g_widgetMgr.m_w61C0.m_pos < g_widgetMgr.m_w61C0.m_count - 1)
            flags = 2;
        if (g_widgetMgr.m_w61C0.m_pos > 0)
            flags |= 1;
    }
    if (g_widgetMgr.m_w61C0.CanPageForward())
        flags |= 8;
    if (g_widgetMgr.m_w61C0.m_mode == 9 && g_widgetMgr.m_w61C0.m_state == 0 && g_widgetMgr.m_w61C0.m_page > 0)
        flags |= 4;
    unsigned __int64 next = mask;
    if (FeLobbyCursorHasVariants())
        next |= 0x4000000;
    else
        next &= ~0x4000000ui64;
    if (m_id == 0) {
        int sel = g_widgetMgr.m_w61C0.m_pos;
        unsigned char flag;
        if (g_widgetMgr.m_w61C0.m_234 == 4 && (g_widgetMgr.m_w61C0.m_state == 3 || g_widgetMgr.m_w61C0.m_state == 4))
            flag = g_widgetMgr.m_w61C0.m_entriesB[sel].flag;
        else
            flag = g_widgetMgr.m_w61C0.m_entriesA[sel].flag;
        if (!flag) {
            next &= ~0x14ui64;
            goto flagsDone;
        }
    }
    if (m_id != 0)
        next |= 0x10;
    else
        next |= 4;
flagsDone:
    if (flags != 0)
        next |= 0x100;
    else
        next &= ~0x100ui64;
    if (next == mask && old == flags)
        return;
    if (w.m_active)
        w.Release();
    w.Func_D4700((int)next, (int)(next >> 32), flags);
}
