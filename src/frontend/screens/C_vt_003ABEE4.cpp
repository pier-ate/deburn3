// Front-end screen C_vt_003ABEE4 (g_screenMgr+0x2F0) and its text helpers (config/tu_split.csv tu 212,
// 0x7BDD0-0x7CD40). Only the formatting wrapper is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003ABEE4.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "frontend/p23_fe.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "core/conv.h"
#include <stdio.h>

// FUNCTION: 0x0007bdd0
void FormatBankText(unsigned short *out, ...)
{
    const int *args = reinterpret_cast<const int *>(&out + 1);
    FormatTextArgs(args, out, g_textBank->strings[0x3B5], args + 1);
}

static inline CFeListPos *EntryList(C_vt_003ABEE4 *s) { return (CFeListPos *)((char *)s + 0x80C); }

// CFeListPos::Prev (0xCBDA0) is inlined here; Next (0xCBDC0) is called.
static inline bool ListPrev(CFeListPos *l)
{
    if (l->pos == 0)
        return false;
    l->pos--;
    return true;
}

// FUNCTION: 0x0007c060 (NONMATCHING only the up arm: the game keeps the list pointer in ESI (lea esi,[edi+80Ch] after the push esi, then [esi] load/store, selection=esi) where ours addresses [edi+80Ch] directly; with a pointer local we get lea eax,[ecx-1] instead of dec ecx; everything else matches; tried: ListPrev inline, comma-local, pre-decrement, arm-local pointers, harness inline CFeListPos::Prev, ushort temp)
// While idle: accept leaves through the fade-out (phase 3), back leaves (phase 4), up/down move the
// selection and rebuild the icon.
void C_vt_003ABEE4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (P23Raw<short>(player, 0x40)) {
        m_selection = EntryList(this)->pos;
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 1;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    } else if (P23Raw<short>(player, 0x58)) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        PlayFeBackSound();
    } else {
        if (P23Raw<short>(player, 0x28) && ListPrev(EntryList(this))) {
            m_selection = EntryList(this)->pos;
            Func_7CB90(m_selection);
        } else if (P23Raw<short>(player, 0x34) && EntryList(this)->Next()) {
            m_selection = EntryList(this)->pos;
            Func_7CB90(m_selection);
        }
    }
}

// FUNCTION: 0x0007cb90
// Rebuilds the icon of the screen for entry `sel` (0..7): closes the two widgets and, for the entries
// that show an icon (2..5), sets up the icon row; 0, 1 and 7 go to the screen's own refresh (0x7C210).
void C_vt_003ABEE4::Func_7CB90(int sel)
{
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w6ED0.m_active)
        g_widgetMgr.m_w6ED0.Release();
    switch (sel) {
    case 0:
    case 1:
    case 7:
        Func_7C210(sel);
        return;
    case 3: {
        int id = 0x84;
        g_widgetMgr.m_w6ED0.Setup(g_fe_403680, 1, &id, g_fe_403660, g_fe_403668, g_fe_403670, g_fe_4A2C60, g_fe_403690);
        break;
    }
    case 4: {
        int id = 0x85;
        g_widgetMgr.m_w6ED0.Setup(g_fe_403680, 1, &id, g_fe_403660, g_fe_403668, g_fe_403670, g_fe_4A2C60, g_fe_403690);
        break;
    }
    case 5: {
        int id = 0x86;
        g_widgetMgr.m_w6ED0.Setup(g_fe_403680, 1, &id, g_fe_403660, g_fe_403668, g_fe_403670, g_fe_4A2C60, g_fe_403690);
        break;
    }
    case 2: {
        int id = 0x88;
        g_widgetMgr.m_w6ED0.Setup(g_fe_403680, 1, &id, g_fe_403660, g_fe_403668, g_fe_403670, g_fe_4A2C60, g_fe_403690);
        break;
    }
    }
}

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SNumberArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

// FUNCTION: 0x0007cc90
// Formats `format` with the two integers *args and *rest (each as "%d" in UTF-16) into `out`.
void FormatTextArgs(const int *args, unsigned short *out, const unsigned short *format, const int *rest)
{
    char text[32];
    SNumberArg a, b;
    a.text = 0;
    sprintf(text, "%d", *args);
    Utf8ToUnicode(text, a.buf, 30);
    b.text = 0;
    sprintf(text, "%d", *rest);
    Utf8ToUnicode(text, b.buf, 30);
    WStrFormat(out, format, a.text ? a.text : a.buf, b.text ? b.text : b.buf, 0, 0);
}
