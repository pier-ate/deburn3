// Front-end screen C_vt_003ABF44 (g_screenMgr+0x1004) (config/tu_split.csv, 0x80290-0x80730).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 220 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants220(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/C_vt_003AB5C8.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry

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
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    v->list.pos = (unsigned short)v->selection;
    v->list.count = 4;
    CMenuItem *items = v->items;
    items->text = g_textBank->strings[0x9E7];
    items->enabled = false;
    items->highlight = false;
    v->items[1].text = g_textBank->strings[0x9E8];
    v->items[1].enabled = false;
    v->items[1].highlight = false;
    v->items[2].text = g_textBank->strings[0x9E9];
    v->items[2].enabled = false;
    v->items[2].highlight = false;
    v->items[3].text = g_textBank->strings[0x1B5];
    v->items[3].enabled = false;
    v->items[3].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &v->list, items, false, kScreenWidth, false);
}

// FUNCTION: 0x00080290 (f7d 13 -> MATCH: the menu array through an `items` local, used for item 0's stores and as Setup's argument (the f6c lever of 0x7B970): the game's late &list EDX / &items ECX leas and the CX selection copy; history: esc340: 53 -> 13 by escaping g_feCurrentScreen/g_feFlag_55927F/g_feScreenTimer/g_feScreenPhase in the driver (escapeaudit: address-taken / field of g_feObject); without the escapes LTCG sank the four global stores below the menu-item stores; left: scratch tie, the game builds &list in EDX late and &items in ECX (ours ECX early, EDX), and the selection copy temp CX vs DX; tried esc340: a named CFeListPos *list for the pos/count stores and the Setup arg (13, no change); earlier: CONV_STACK_THIS, inlined build-menu helper, int zero for the flag store, help-string local hoisted (70), no help local (68), switch on a copied int selection; best score 13)
// Makes this the current screen: builds the four-entry menu with its caption and help line, opens the
// grid panel and shows the page for the cursor.
bool C_vt_003ABF44::Show()
{
    CONV_STACK_THIS();
    SScreenBF44View *v = (SScreenBF44View *)this;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {   // BEHAVIOUR FIX (b2x): 0x80297 compares with 0x559F8C, not this screen (0x55A394)
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    ShowBuildMenu(this);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1AF]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    const unsigned short *help = g_textBank->strings[0x6EF];
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);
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

// FUNCTION: 0x000804d0 ?Slot0@C_vt_003ABF44@@UAEXXZ (MATCH: list.pos-- / ++ in place, `int selected = list.pos`, break out of the switch to the shared Func_806D0; ddcb4)
// Per-frame input of the menu: back leaves (phase 4), up/down move the cursor (re-laying out the grid
// panel), accept on the last entry continues (phase 3).
void C_vt_003ABF44::Slot0()
{
    SScreenBF44View *v = (SScreenBF44View *)this;
    if (g_feFade.m_phase != 5)
        return;
    COnlinePlayerInput *p = &g_onlinePlayers[g_onlineActivePlayer];
    if (PadWord(p, 0x58)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (PadWord(p, 0x28) && v->list.pos) {
        v->list.pos--;
    } else if (PadWord(p, 0x34) && v->list.pos + 1 < v->list.count) {
        v->list.pos++;
    } else {
        if (PadWord(p, 0x40) && v->list.pos == 3) {
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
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
    int selected = v->list.pos;
    v->selection = selected;
    switch (selected) {
    case 0:
        g_widgetMgr.m_w6548.SetValue(1);
        break;
    case 1:
        g_widgetMgr.m_w6548.SetValue(2);
        break;
    case 2:
        g_widgetMgr.m_w6548.SetValue(0);
        break;
    case 3:
        g_widgetMgr.m_w6548.FreeSprites();
        break;
    }
    Func_806D0();
}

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
