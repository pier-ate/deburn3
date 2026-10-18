// Front-end screen C_vt_003ABFB4 (config/tu_split.csv tu 219, 0x809D0-0x80DE0, no .CRT$XCU
// segment; g_screenMgr+0xFF8): a menu with a < name > selector (the C_vt_003AB568 widget at
// g_widgetMgr+0x6EF0) that cycles through tracks or vehicles, and a list widget (+0x5B58) that is
// rebuilt for the shown entry.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/flowscreens.h"       // CExtrasCredits
#include "frontend/felobby.h"           // g_feLobby
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "frontend/online/screens_C_vt_003ABF04.h"      // RawAt

// FUNCTION: 0x000809d0 ?Slot0@C_vt_003ABFB4@@UAEXXZ
// Per-frame update (phase 5 only): back leaves, left/right step the selector and rebuild the list
// for the screen's mode (+0x04), up/down move the list's highlight.
void C_vt_003ABFB4::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    CgsID id;
    if (g_game.input.MenuBack(0)) {
        g_fe_557A68 = 3;
        g_feScreenPhase = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuLeft(0)) {
        if (g_widgetMgr.m_w5B58.m_active)
            g_widgetMgr.m_w5B58.Release();
        if (--g_widgetMgr.m_w6EF0.m_index < 0)
            g_widgetMgr.m_w6EF0.m_index = g_widgetMgr.m_w6EF0.m_count - 1;
        id = g_widgetMgr.m_w6EF0.Refresh();
    } else if (g_game.input.MenuRight(0)) {
        if (g_widgetMgr.m_w5B58.m_active)
            g_widgetMgr.m_w5B58.Release();
        id = g_widgetMgr.m_w6EF0.Next();
    } else {
        if (g_game.input.MenuUp(0)) {
            g_widgetMgr.m_w5B58.SelectPrev();
            return;
        }
        if (g_game.input.MenuDown(0))
            g_widgetMgr.m_w5B58.SelectNext();
        return;
    }
    switch (RawAt<int>(this, 4)) {
    case 2:
        g_widgetMgr.m_w5B58.Setup(2, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_w5B58, 0x64), 0, 0);
        break;
    case 1:
        g_widgetMgr.m_w5B58.Setup(1, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_w5B58, 0x64), 0, 0);
        break;
    case 0:
        g_widgetMgr.m_w5B58.Setup(0, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_w5B58, 0x64), 0, 0);
        break;
    }
}

// FUNCTION: 0x00080BB0 ?Slot1@C_vt_003ABFB4@@UAEXXZ
// Releases the list widget again if it is active (tail jump to its Release).
void C_vt_003ABFB4::Slot1()
{
    if (g_widgetMgr.m_w5B58.m_active)
        g_widgetMgr.m_w5B58.Release();
}

// esc66 (esc44 wrapper): called straight from Show's aligned body, Func_BD5E0 0xBD5E0's callee
// CIdList::CountOfClass 0x1574A0 lost EBX in the final link (tools/ebxhunt.py).
static __forceinline void CreditsFillList()
{
    g_widgetMgr.m_w61C0.Func_BD5E0(0, 9, -1, 0, true, true, 0);
}

// FUNCTION: 0x00080BD0 ?Show@CExtrasCredits@@ (NONMATCHING not built or compared in the harness: no harness stand-ins yet for its 14 callees (FadeTo 0xB9D10, Func_BA1C0, Func_D4700, Refresh 0xD3AF0, SetText 0xC9240, Func_BD5E0 0xBD5E0, Func_BFCB0 (ebx=&m_w60C0, al/cl bools), Func_C9F50, SlotCar, SlotIndex, CVec4::operator= 0x116A0); built in the MVP and final links only (p580: returns bool like the game, mov al,1))
// The credits screen of the extras menu (g_screenMgr+0x1078, 0x55A408): becomes the current screen, shows
// the title and lobby widgets and fills in the selected lobby slot's car.
#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)
bool CExtrasCredits::Show()
{
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feScreenTimer = 0.0f;
    g_widgetMgr.m_w0000.m_64 = g_feFlag_55927D;
    g_feFlag_55927F = false;
    g_feScreenPhase = 2;
    g_widgetMgr.m_w0000.m_active = true;
    g_widgetMgr.m_w0000.m_0B = false;
    g_widgetMgr.m_w0000.m_style = 0xB;
    g_widgetMgr.m_w0000.m_fade = -1.0f;
    g_widgetMgr.m_w0000.m_fadeTime = -1.0f;
    g_widgetMgr.m_w0000.m_68 = false;
    int layer = g_widgetMgr.m_w0000.m_layer;
    g_feTexDict.m_layers[layer + 2].mode = 0x10;
    g_feTexDict.m_layers[layer + 1].mode = 8;
    g_widgetMgr.m_w0000.m_handle = 0;
    RawAt<CVec4>(&g_widgetMgr.m_w0000, 0x10) = *(CVec4 *)g_feCameraTarget;   // widget+0x10 (0x54FF40) = g_feCameraTarget (CVec4::operator=)
    g_widgetMgr.m_w0000.FadeTo(-1.0f);
    g_widgetMgr.m_w0000.Func_BA1C0(-1.0f);
    g_widgetMgr.m_w0D80.Func_D4700(0x101, 0xF);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1B3]);
    CreditsFillList();
    g_widgetMgr.m_w60C0.Func_BFCB0(false, true);     // 0xBFCB0 (ebx=this, al, cl): name unknown
    g_widgetMgr.m_w0D08.Func_C9F50();
    ((char *)this)[0x10] = 1;
    if (g_feLobby.m_234 == 4 && (g_feLobby.m_state == 3 || g_feLobby.m_state == 4))
        ((int *)this)[1] = *(int *)((char *)&g_widgetMgr.m_w61C0 + 0x24C - 0x4 + 0x4);   // 0x55633C
    else
        ((int *)this)[1] = g_widgetMgr.m_w61C0.m_count;                                   // 0x556338
    int sel = g_feLobby.m_selected;
    CgsID car = g_feLobby.SlotCar(sel);
    if (car) {
        g_widgetMgr.m_w60C0.m_a0 = (char)g_feLobby.SlotIndex(sel);
        g_widgetMgr.m_w60C0.m_vehicle = car;
        g_widgetMgr.m_w60C0.m_e8 = 0;
    } else {
        g_widgetMgr.m_w60C0.m_vehicle = 0;
        g_widgetMgr.m_w60C0.m_a0 = 0;
        g_widgetMgr.m_w60C0.m_e8 = 0;
    }
    g_widgetMgr.m_w60C0.m_ec = 0.0f;
    ((int *)this)[2] = 0;
    ((int *)this)[3] = 0;
    return true;
}
#endif
