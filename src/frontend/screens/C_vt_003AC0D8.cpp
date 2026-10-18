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
#include "frontend/flow.h"
#include "frontend/menuflow.h"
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

// FUNCTION: 0x00074940 (NONMATCHING register homes: the game keeps a zero in EBX (xor ebx,ebx; stores/pushes through BL/EBX) and this in EDI, ours uses this=EBX and immediates; opcode sequence otherwise agrees; tried: this-ebx stand-ins for 0xC5B20/0xD8530 (fixed the callee homes), reorder of SetCurrentScreen; hk2_06: region loop text-first / locked-first / g_profile for the record / named zero bool / int zero / no CONV_STACK ctx; all equal or worse; the music switch (inlined SetMode, header) is 0x182 vs ours 0x138 and is the larger diff; suspect: the SetMode inline's case bodies and the zero-in-EBX home; best score 203)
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
    g_widgetMgr.m_w0D80.Func_D4700(0x800000105ULL, c);
    g_widgetMgr.m_w0A7C.Refresh();
    m_0C = *(signed char *)&g_widgetMgr.m_w0070.m_8e4;
    return true;
}

// Slot0 is compiled only into the MVP link: the harness driver (harness/frontend/screens/C_vt_003AC0D8.*) has a
// Slot0 stand-in and none of the ~25 callees below (input, sfx, widgets), so enabling it needs those
// stand-ins first; the body has not been compared yet either (see the NONMATCHING note).
extern int  g_fe_411BE4;               // 0x00411BE4 (g_soundMgr+0x68D4: the music mode)
extern char g_fe_411C15;                // 0x00411C15 (g_soundMgr+0x6905)

// Starts the fade-out to the next screen: `code` goes to g_fe_557A68, the confirming pad is remembered
// when `pad` is set (Slot0's exits).
static __forceinline void LeaveScreen(int code, bool pad)
{
    if (pad)
        g_fe_557A6C = g_game.input.m_b38;
    g_fe_557A68 = code;
    g_feScreenTimer = g_fe_557838;
    g_feScreenPhase = 3;
}

// FUNCTION: 0x00074c60 ?Slot0@C_vt_003AC0D8@@UAEXXZ (NONMATCHING first transcription from the disassembly, not compared line by line: the Ghidra control flow (page switch 0..4 with the shared exit tails as gotos) is written out, the shared back/confirm sound tails are written with the fescreen.h helpers or by hand; Func_74750's CL argument per call site is a guess from the `xor cl,cl` / `mov cl,bl` set-ups (true when it follows `if (m_12)`); the widget fields at g_widgetMgr+0xAC4+0xC4/0xD2/0xD3 are Raw<> accesses)
// The page screen's per-frame update: page 0 (region list), 1 (vehicle picker), 2/4 (event picker).
void C_vt_003AC0D8::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    m_08 = g_widgetMgr.m_w5D60.m_58;
    switch (m_04) {
    case 0:
        if (g_fe_4A1D46 && g_widgetMgr.m_w0000.Open(0))
            g_fe_4A1D46 = false;
        if (g_fe_411BE4 != 1) {
            g_fe_411C15 = 0;
            g_fe_411BE4 = 1;
        }
        switch (g_widgetMgr.m_w5D60.m_54) {
        case 1:
            if (g_widgetMgr.m_w0AC4.m_active)
                g_widgetMgr.m_w0AC4.Func_F1DB0();
            g_widgetMgr.m_w0AC4.Setup(440.0f, 150.0f, 30.0f, 40.0f, &m_14, (CMenuItem *)m_items, false, 136.0f);
            g_widgetMgr.m_w0D80.Func_D5DA0(0x800000105ULL, 0xF);
            m_11 = true;
            return;
        case 2:
            break;
        case 6:
            if (m_10)
                return;
            g_widgetMgr.m_w0070.Func_D8530(0, m_08, 0);
            m_10 = true;
            return;
        case 7:
            m_04 = 1;
            Func_74750(false, true);
            g_widgetMgr.m_w5D60.CB3GlobeComponent::Release();
            return;
        default:
            return;
        }
        if (m_12)
            Func_74750(true, true);
        if (g_game.input.MenuBack(0)) {
            g_sfx.Func_141480();
            g_fe_557A68 = 3;
            goto backTail;
        }
        if (g_game.input.MenuPressed10(0)) {
            g_sfx.Func_141480();
            goto backCode49;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlayRoadshow();
            g_sfx.Func_141440();
            g_widgetMgr.m_w5D60.m_60 = 0.0f;
            g_widgetMgr.m_w5D60.m_54 = 5;
            if (g_widgetMgr.m_w0AC4.Raw<float>(0xC4) < 0.0f)
                g_widgetMgr.m_w0AC4.Raw<float>(0xC4) = 0.0f;
            g_widgetMgr.m_w0AC4.Raw<char>(0xD2) = 1;
            g_widgetMgr.m_w0AC4.Raw<char>(0xD3) = 1;
            g_widgetMgr.m_w0D80.Func_D5DA0(0x800000105ULL, 0);
            g_widgetMgr.m_w0000.m_active = false;
            g_widgetMgr.m_w0000.Close();
            g_fe_4A1D46 = true;
            Func_74750(false, true);
            return;
        }
        {
            unsigned pick = m_08;
            if (g_game.input.MenuLeft(0) || g_game.input.MenuUp(0)) {
                do {
                    pick--;
                    if ((int)pick < 0)
                        pick = 2;
                } while (!IsRegionAvailable(pick));
            } else if (g_game.input.MenuRight(0) || g_game.input.MenuDown(0)) {
                do {
                    pick = ((int)(pick + 1) > 2 ? 0 : (int)(pick + 1));
                } while (!IsRegionAvailable(pick));
            } else {
                return;
            }
            if (pick == (unsigned)m_08)
                return;
            m_08 = pick;
            m_14 = (short)pick;
            g_sfx.PlayGTurn();
            g_widgetMgr.m_w5D60.Func_C7C20(pick);
            return;
        }
    case 1:
        if (g_fe_4A1D46) {
            int lo = g_widgetMgr.m_w0000.m_layer + 1;
            int hi = g_widgetMgr.m_w0000.m_layer + 2;
            g_widgetMgr.m_w0000.m_64 = g_feFlag_55927D;
            g_widgetMgr.m_w0000.m_active = true;
            g_widgetMgr.m_w0000.m_0B = false;
            g_widgetMgr.m_w0000.m_style = 4;
            g_widgetMgr.m_w0000.m_fade = -1.0f;
            g_widgetMgr.m_w0000.m_fadeTime = -1.0f;
            g_widgetMgr.m_w0000.m_68 = false;
            g_feTexDict.m_layers[hi].mode = 0x10;
            g_feTexDict.m_layers[lo].mode = 8;
            g_widgetMgr.m_w0000.Start(0);
            g_widgetMgr.m_w0000.Update();
            g_fe_4A1D46 = false;
        }
        if (g_fe_411BE4 != 2) {
            g_fe_411C15 = 0;
            g_fe_411BE4 = 2;
        }
        {
            int picker = *(signed char *)&g_widgetMgr.m_w0070.m_8e4;
            if (picker == 2 && m_0C != 2 && m_0C != 1)
                g_widgetMgr.m_w0D80.Func_D5DA0(0x800000105ULL, 0xC);
            m_0C = picker;
            if (picker != 2)
                return;
        }
        if (m_12)
            Func_74750(true, true);
        if (g_game.input.MenuAccept(0)) {
            if ((CurrentStateId(&g_menuFlow) == kState_2C8 || CurrentStateId(&g_menuFlow) == kState_6D8) &&
                !g_widgetMgr.m_w0070.m_isVehicle) {
                g_fe_557A6C = g_game.input.m_b38;
                *((char *)&g_game + 0x2D09A) = 0;       // 0x004D423A
                g_fe_557A68 = 0;
                g_feFlag_55927F = false;
                g_feScreenTimer = g_fe_557838;
                g_feScreenPhase = 3;
                if (g_sfx.m_started) {
                    *((char *)&g_game + 0x2D09A) = 0;   // 0x004D423A
                    g_feScreenTimer = g_fe_557838;
                    g_feScreenPhase = 3;
                    g_fe_557A68 = 0;
                    g_feFlag_55927F = false;
                    return;
                }
                g_sfx.m_started = true;
                if (g_sfx.m_enabled) {
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                    return;
                }
                goto startTail;
            }
            g_widgetMgr.m_w0070.Func_E0CA0();
            g_widgetMgr.m_w0D80.Func_D5DA0(0x800000105ULL, 0);
            if (g_widgetMgr.m_w0070.m_isVehicle) {
                m_04 = 2;
                Func_74750(false, true);
                return;
            }
            m_04 = 4;
            Func_74750(false, true);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            if (m_10)
                g_widgetMgr.m_w0070.Release();
            if (!m_11) {
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Func_F1DB0();
                g_widgetMgr.m_w0AC4.Setup(440.0f, 150.0f, 30.0f, 40.0f, &m_14, (CMenuItem *)m_items, false, 136.0f);
                m_11 = true;
            } else {
                g_widgetMgr.m_w0AC4.SetFlags(false, true);
            }
            m_10 = false;
            g_widgetMgr.m_w5D60.Func_C5B20(m_08);
            m_04 = 0;
            Func_74750(false, true);
            g_widgetMgr.m_w0000.m_active = false;
            g_widgetMgr.m_w0000.Close();
            g_frontEnd.Func_154A0();
            g_frontEnd.StopMovie();
            g_fe_4A1D46 = true;
            g_sfx.PlayGSweep();
            g_sfx.Func_141480();
            return;
        }
        if (g_game.input.MenuLeft(0)) {
            if (g_widgetMgr.m_w0070.PrevEntry())
                g_sfx.PlayIconHilite();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            if (g_widgetMgr.m_w0070.NextEntry())
                g_sfx.PlayIconHilite();
            return;
        }
        if (!g_game.input.MenuPressed10(0))
            return;
        g_sfx.Func_141480();
    backCode49:
        g_fe_557A68 = 0x49;
    backTail:
        g_feScreenTimer = g_fe_557838;
        if (g_sfx.m_backStarted) {
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            g_feFlag_55927F = false;
            return;
        }
        {
            bool loop = true;
            if (!g_sfx.m_enabled) {
                loop = false;
                g_feScreenTimer = g_fe_557838;
            }
            g_feFlag_55927F = false;
            g_feScreenPhase = 4;
            g_sfx.m_backStarted = true;
            g_fe_557838 = g_feScreenTimer;
            g_sfx.Play(0, 0x53706B33CF000000ui64, 0.2f, 1.0f, loop, 0.0f);
        }
        return;
    case 2:
    case 4:
        {
            int picker = *(signed char *)&g_widgetMgr.m_w0070.m_8e4;
            if (picker == 3 && m_0C != 3)
                g_widgetMgr.m_w0D80.Func_D5DA0(PromptMask(g_widgetMgr.m_w0070.IsSelectedLocked() ? 0x101 : 0x105, 8), 3);
            m_0C = picker;
            if (g_fe_411BE4 != 3)
                g_fe_411BE4 = 3;
            if (*(signed char *)&g_widgetMgr.m_w0070.m_8e4 != 3)
                return;
        }
        if (m_12)
            Func_74750(true, true);
        if (g_game.input.MenuAccept(0) && !g_widgetMgr.m_w0070.IsSelectedLocked()) {
            g_fe_557A6C = g_game.input.m_b38;
            g_fe_557A68 = 0;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            if (g_sfx.m_started) {
                g_feScreenTimer = g_fe_557838;
                g_feScreenPhase = 3;
                g_fe_557A68 = 0;
                g_feFlag_55927F = false;
                return;
            }
            g_sfx.m_started = true;
            if (g_sfx.m_enabled) {
                g_feFlag_55927F = false;
                g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                return;
            }
        startTail:
            g_feFlag_55927F = false;
            g_fe_557A68 = 0;
            g_feScreenPhase = 3;
            g_sfx.m_started = true;
            g_feScreenTimer = g_fe_557838;
            g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.Func_141480();
            g_widgetMgr.m_w0070.Func_E0E80();
            m_04 = 1;
            Func_74750(false, true);
            g_widgetMgr.m_w0D80.Func_D5DA0(0x800000105ULL, 0);
            return;
        }
        if ((g_game.input.MenuUp(0) && g_widgetMgr.m_w0070.MovePrev()) ||
            (g_game.input.MenuDown(0) && g_widgetMgr.m_w0070.MoveNext())) {
            Func_74750(false, false);
            if (g_widgetMgr.m_w0070.IsSelectedLocked()) {
                g_widgetMgr.m_w0D80.Func_D5DA0(0x800000101ULL, 3);
                return;
            }
            g_widgetMgr.m_w0D80.Func_D5DA0(0x800000105ULL, 3);
            return;
        }
        if (!g_game.input.MenuPressed10(0))
            return;
        g_sfx.Func_141480();
        goto backCode49;
    default:
        return;
    }
}

// FUNCTION: 0x000755d0
void C_vt_003AC0D8::Slot1()
{
    m_10 = false;
}
