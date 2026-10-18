// Front-end screen C_vt_003ABF44 (g_screenMgr+0x1004) (config/tu_split.csv, 0x80290-0x80730).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/C_vt_003AB5C8.h"

// FUNCTION: 0x000806d0 ?Func_806D0@C_vt_003ABF44@@
// Closes the prompt widget (g_widgetMgr+0xD80) if it is open, then reopens it for the cursor item
// (a word at +8): items 0..2 show it with 0x101, item 3 with 0x105.
void C_vt_003ABF44::Func_806D0()
{
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    int item = *(unsigned short *)((char *)this + 8);
    if (item < 0)
        return;
    if (item > 2) {
        if (item != 3)
            return;
        g_widgetMgr.m_w0D80.Func_D4700(0x105, item);
        return;
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x101, 3);
}

extern CFeHelpText g_fe_46889C;         // 0x0046889C the single help entry

// The screen's data past the vptr: the cursor (+4, only its low word reaches the list), the list
// position (+8: pos, count) and the four menu entries (+0xC).
// MERGE ITEM: replace C_vt_003ABF44::m_data with these (size 0x2C).
struct SScreenBF44View
{
    int          vptr;
    int          selection;             // +0x04
    CFeListPos   list;                  // +0x08
    CMenuItem    items[4];              // +0x0C
};

// The first half of Show: becomes current and fills in the menu (an inlined helper in the original).
static __forceinline void ShowBuildMenu(C_vt_003ABF44 *screen)
{
    SScreenBF44View *v = (SScreenBF44View *)screen;
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    v->list.pos = (unsigned short)v->selection;
    v->list.count = 4;
    v->items[0].text = g_textBank->strings[0x9E7];
    v->items[0].enabled = false;
    v->items[0].highlight = false;
    v->items[1].text = g_textBank->strings[0x9E8];
    v->items[1].enabled = false;
    v->items[1].highlight = false;
    v->items[2].text = g_textBank->strings[0x9E9];
    v->items[2].enabled = false;
    v->items[2].highlight = false;
    v->items[3].text = g_textBank->strings[0x1B5];
    v->items[3].enabled = false;
    v->items[3].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->list, v->items, false, kScreenWidth, false);
}

// FUNCTION: 0x00080290 (NONMATCHING game keeps a shared zero in EBX and reloads `this` from [ebp+8] (eax/esi temps) where ours promotes `this` to EBX and uses immediate zeros; frame, calls and stores otherwise as original; tried: CONV_STACK_THIS, inlined build-menu helper, int zero for the flag store (53), help-string local hoisted before ShowBuildMenu (70), no help local (68), switch on a copied int selection (53); suspect: game's shared EBX zero and per-store g_textBank reloads scheduled differently; best score 53)
// Makes this the current screen: builds the four-entry menu with its caption and help line, opens the
// grid panel and shows the page for the cursor.
bool C_vt_003ABF44::Show()
{
    CONV_STACK_THIS();
    SScreenBF44View *v = (SScreenBF44View *)this;
    if (g_feCurrentScreen == &g_screenMgr.m_s1004) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    ShowBuildMenu(this);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1AF]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    const unsigned short *help = g_textBank->strings[0x6EF];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    g_widgetMgr.m_w6548.Open(1);
    int sel = v->selection;
    switch (sel) {
    case 0:
        g_widgetMgr.m_w6548.FreeSprites();
        g_widgetMgr.m_w6548.m_current = 1;
        g_widgetMgr.m_w6548.Layout();
        Func_806D0();
        return true;
    case 1:
        g_widgetMgr.m_w6548.FreeSprites();
        g_widgetMgr.m_w6548.m_current = 2;
        g_widgetMgr.m_w6548.Layout();
        Func_806D0();
        return true;
    case 2:
        g_widgetMgr.m_w6548.FreeSprites();
        g_widgetMgr.m_w6548.m_current = 0;
        g_widgetMgr.m_w6548.Layout();
        Func_806D0();
        return true;
    case 3:
        g_widgetMgr.m_w6548.FreeSprites();
        break;
    }
    Func_806D0();
    return true;
}

// The online player record's input words read by Slot0 (placeholder names).
static inline unsigned short PadWord(COnlinePlayerInput *p, int off) { return *(unsigned short *)((char *)p + off); }

// FUNCTION: 0x000804d0 (NONMATCHING cursor update: game keeps list.pos in ECX with `dec ecx` after `xor ecx,ecx; mov cx,[esi+8]` and does not merge the three SetValue+Func_806D0 tails; ours merges them and loads pos differently; tried: ushort/int pos, goto form, cur local, per-case returns)
// Per-frame input of the menu: back leaves (phase 4), up/down move the cursor (re-laying out the grid
// panel), accept on the last entry continues (phase 3).
void C_vt_003ABF44::Slot0()
{
    SScreenBF44View *v = (SScreenBF44View *)this;
    if (g_feScreenPhase != 5)
        return;
    COnlinePlayerInput *p = &g_onlinePlayers[g_onlineActivePlayer];
    if (PadWord(p, 0x58)) {
        g_fe_557A68 = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    int pos;
    if (PadWord(p, 0x28) && v->list.pos) {
        pos = v->list.pos - 1;
    } else if (PadWord(p, 0x34) && v->list.pos + 1 < v->list.count) {
        pos = v->list.pos + 1;
    } else {
        if (PadWord(p, 0x40) && v->list.pos == 3) {
            g_feScreenPhase = 3;
            g_fe_557A6C = *(signed char *)&g_onlinePlayers[4];
            g_fe_557A68 = 0;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
            }
        }
        return;
    }
    v->list.pos = (unsigned short)pos;
    v->selection = (unsigned short)pos;
    switch ((unsigned short)pos) {
    case 0:
        g_widgetMgr.m_w6548.SetValue(1);
        Func_806D0();
        return;
    case 1:
        g_widgetMgr.m_w6548.SetValue(2);
        Func_806D0();
        return;
    case 2:
        g_widgetMgr.m_w6548.SetValue(0);
        Func_806D0();
        return;
    case 3:
        g_widgetMgr.m_w6548.FreeSprites();
        break;
    }
    Func_806D0();
}
