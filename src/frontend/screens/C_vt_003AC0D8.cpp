// Front-end screen C_vt_003AC0D8 (g_screenMgr+0xCE0) (config/tu_split.csv tu 190, 0x74750-0x755DF,
// .CRT$XCU segment 183: headers H1 H2 H3 H5 H4 H6). 0x74750 and 0x74940 are its helpers, Slot0
// (0x74C60, 2412 bytes) is the main update. 0x755D0 is Slot1, the 5-byte tail of the TU.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/C_vt_003AB4D0.h"
#include "core/textbank.h"
#include "assets/events.h"
#include "camera/tracktables.h"

#include "frontend/screenmgr.h"
#include "audio/sfxplayer.h"
#include "audio/musicplayer.h"
#include "game/savegame.h"
#include "core/conv.h"

extern CFeHelpText g_fe_46889C;         // 0x0046889C
extern bool g_fe_4A1D46;                // 0x004A1D46
// 0x1E3D0 (flag=EAX, record=EBX, region on the stack, ret 4): whether a vehicle (flag) or event of
// the profile belongs to `region`; defined in src/profile/profile_001.cpp.
bool __stdcall Func_1E3D0(bool flag, SProfileRecord *record, int region);

// FUNCTION: 0x00074750 (NONMATCHING structure matches (switch, ids in regs, SetText/SetHelp tails) but the game pads the frame (push ecx; push ebx at entry: alignment frame not reproduced by ALIGN_PROVIDER in the driver or a noinline provider helper) and tail-duplicates the two text-bank lookups into every switch arm; tried: shared lookup after the switch, per-arm lookups with goto (folds ids to constants), provider variants)
// Sets the header (g_widgetMgr+0xA98) and the help text (+0xD08) for the page: `state` set shows a blank.
void C_vt_003AC0D8::Func_74750(bool state, bool title)
{
    m_12 = state;
    int idA, idB;                       // left unassigned on the paths where no page matched
    const unsigned short *a, *b;
    if (state) {
        a = b = (const unsigned short *)L" ";
    } else {
        switch (m_04) {
        case 0:
            idA = 0xE3;
            idB = 0xE4;
            break;
        case 1:
            idA = 0xE8;
            switch (m_08) {
            case 2:
                idB = 0xEC;
                break;
            case 1:
                idB = 0xEB;
                break;
            case 0:
                idB = 0xEA;
                break;
            }
            break;
        case 2:
        {
            int index = g_widgetMgr.m_w0070.m_entries[g_widgetMgr.m_w0070.m_sel].index;
            idA = 0xF5;
            if (g_widgetMgr.m_w0070.IsSelectedLocked())
                idB = index + 0xA15;
            else
                idB = EventText(index);
            break;
        }
        case 4:
            idA = 0xF5;
            idB = GetEventTextId(g_widgetMgr.m_w0070.m_entries[g_widgetMgr.m_w0070.m_sel].index,
                                 g_widgetMgr.m_w0070.IsSelectedLocked());
            break;
        }
        a = g_textBank->strings[idA];
        b = g_textBank->strings[idB];
    }
    if (title) {
        if (g_widgetMgr.m_w0A98.m_active)
            g_widgetMgr.m_w0A98.Raw<const unsigned short *>(0x20) = a;
        else
            g_widgetMgr.m_w0A98.SetText(0xE, a);
    }
    if (g_widgetMgr.m_w0D08.m_active) {
        g_widgetMgr.m_w0D08.SetText(b, true, false, 80.0f);
    } else {
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_fe_46889C.text = b;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    }
}

// FUNCTION: 0x00074940 (NONMATCHING register homes: the game keeps a zero in EBX (xor ebx,ebx; stores/pushes through BL/EBX) and this in EDI, ours uses this=EBX and immediates; opcode sequence otherwise agrees; tried: this-ebx stand-ins for 0xC5B20/0xD8530 (fixed the callee homes), reorder of SetCurrentScreen)
// Activates the page screen: resets the fade, plays the click, starts the menu music, lists the
// three regions (name, locked, has content), then opens the picker for `mode` (0 = region list,
// 1 = vehicles, 4/other = events) and the course panel.
bool C_vt_003AC0D8::Func_74940(int a, int mode, int b)
{
    CONV_STACK_THIS();
    SProfileRecord *profile = g_profile;
    SetCurrentScreen(this);
    g_sfx.Play(g_sfx.m_channelB, 0x733C0C755C900000ui64, 0.24f, 1.0f, false, 0.0f);
    g_musicPlayer.SetMode(1);
    m_08 = a;
    m_10 = false;
    m_11 = false;
    m_12 = false;
    g_fe_4A1D46 = false;
    g_widgetMgr.m_w0000.Open(0);
    for (int i = 0; i < 3; i++) {
        bool locked = !IsRegionAvailable(i);
        bool hasContent = Func_1E3D0(true, profile, i) || Func_1E3D0(false, profile, i);
        m_items[i].text = g_textBank->strings[379 + i];
        m_items[i].locked = locked;
        m_items[i].hasContent = hasContent;
        if (m_08 == i && locked)
            m_08 = 0;
    }
    m_14 = (short)m_08;
    m_16 = 3;
    int c;
    if (mode == 0) {
        m_04 = mode;
        Func_74750(true, true);
        g_widgetMgr.m_w5D60.Func_C5B20(m_08);
        c = 0;
    } else if (mode == 1) {
        m_04 = 1;
        Func_74750(true, true);
        g_widgetMgr.m_w0070.Func_D8530(0, m_08, b);
        c = 12;
        m_10 = true;
    } else if (mode == 4) {
        m_04 = 4;
        Func_74750(true, true);
        g_widgetMgr.m_w0070.Func_D8530(1, m_08, b);
        c = 3;
        m_10 = true;
    } else {
        m_04 = 2;
        Func_74750(true, true);
        g_widgetMgr.m_w0070.Func_D8530(1, m_08, b);
        c = 3;
        m_10 = true;
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 8, c);
    g_widgetMgr.m_w0A7C.Refresh();
    m_0C = *(signed char *)&g_widgetMgr.m_w0070.m_8e4;
    return true;
}

// FUNCTION: 0x000755d0
void C_vt_003AC0D8::Slot1()
{
    m_10 = false;
}
