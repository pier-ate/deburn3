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
#include "game/savegame.h"
#include "frontend/C_vt_003AB4C0.h"
#include <stdio.h>
#include <string.h>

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

extern bool g_carUnlocked[0x58 * 4 + 2];    // 0x0044CFC8 start of the profile blocks
extern bool g_profileCopyB[0x58 * 4 + 2];   // 0x0044D4B8 their copy
extern CFeHelpText g_fe_46889C;             // 0x0046889C

// FUNCTION: 0x0007be00 (NONMATCHING body and stores follow the game but the game loads `this` (EBX) only after the Reset block and interleaves the Setup argument pushes and the lea of the list/items among the item stores, while ours loads it first and keeps the pushes after the items; the final SetHelp/Func_7CB90 tail also reuses EBX differently; tried: SS_ stand-ins with R7B, escaped globals, named class members instead of a view pointer (fixed the zero-in-EBX), CONV_STACK_THIS before/after SetCurrentScreen)
// Makes the screen current, snapshots the profile, fills in its seven entries and lays the menu out.
bool C_vt_003ABEE4::Activate()
{
    SetCurrentScreen(this);
    CONV_STACK_THIS();
    ApplyProfile(g_profile);
    memcpy(g_profileCopyB, g_carUnlocked, 0x58 * 4 + 2);
    m_list.pos = m_selection;
    m_list.count = 7;
    m_items[0].text = g_textBank->strings[0x1AF];
    m_items[0].enabled = false;
    m_items[0].highlight = false;
    m_items[1].text = g_textBank->strings[0x36E];
    m_items[1].enabled = false;
    m_items[1].highlight = false;
    m_items[2].text = g_textBank->strings[0x283];
    m_items[2].enabled = false;
    m_items[2].highlight = false;
    m_items[3].text = g_textBank->strings[0x1B0];
    m_items[3].enabled = false;
    m_items[3].highlight = false;
    m_items[4].text = g_textBank->strings[0x1B1];
    m_items[4].enabled = false;
    m_items[4].highlight = false;
    m_items[5].text = g_textBank->strings[0xDC];
    m_items[5].enabled = false;
    m_items[5].highlight = false;
    m_items[6].text = g_textBank->strings[0xBE3];
    m_items[6].enabled = false;
    m_items[6].highlight = false;
    m_808 = -1;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, 192.0f, false);
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0xC9]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_fe_46889C.text = g_textBank->strings[0xD8];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    Func_7CB90(m_selection);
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
