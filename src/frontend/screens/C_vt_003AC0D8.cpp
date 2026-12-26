// Front-end screen C_vt_003AC0D8 (g_screenMgr+0xCE0) (config/tu_split.csv tu 190, 0x74750-0x755DF,
// .CRT$XCU segment 183: headers H1 H2 H3 H5 H4 H6). 0x74750 and 0x74940 are its helpers, Slot0
// (0x74C60, 2412 bytes) is the main update. 0x755D0 is Slot1, the 5-byte tail of the TU.
// 0x74940's inlined SetMode(1) jumps from the default/m_state==1 paths straight past the `m_mode == 4`
// test: the compiler forwarded the just-stored m_mode, which it can't with the header's volatile field
// (CMusicPlayer::SetModeForwarded).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 196 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants196(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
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
#include "audio/soundmgr.h"
#include "game/savegame.h"
#include "frontend/flow.h"
#include "frontend/menuflow.h"
#include "core/conv.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
extern bool g_fe_4A1D46;                // 0x004A1D46
extern const unsigned short g_feBlankText[];    // 0x0038F358  L" " (an object: a literal scores 5 in 0x74750, esc245)
// 0x1E3D0 (flag=EAX, record=EBX, region on the stack, ret 4): whether a vehicle (flag) or event of
// the profile belongs to `region`; defined in src/profile/profile_001.cpp.
bool __stdcall Func_1E3D0(bool flag, SProfileRecord *record, int region);

// FUNCTION: 0x00074750 (esc245: the blank text is the .rdata object g_feBlankText, stored help-then-title; the driver pins IsSelectedLocked and gives SetText a loop, as ddc's)
// Sets the header (g_widgetMgr+0xA98) and the help text (+0xD08) for the page: `state` set shows a blank.
void C_vt_003AC0D8::Func_74750(bool state, bool title)
{
    m_12 = state;
    int idA, idB;
    const unsigned short *a, *b;
    if (!state) {
        switch (m_04) {
        case 0 :
            idA = 0xE3;
            idB = 0xE4;
            break;
        case 1 :
            idA = 0xE8;
            switch (m_08) {
            case 2 :
                idB = 0xEC;
                break;
            case 1 :
                idB = 0xEB;
                break;
            case 0 :
                idB = 0xEA;
                break;
            }
            break;
        case 2 :
            {
                int index = g_widgetMgr.m_w0070.m_entries[g_widgetMgr.m_w0070.m_sel].index;
                idA = 0xF5;
                if (g_widgetMgr.m_w0070.IsSelectedLocked()) {
                    idB = (0xA15 + index);
                } else {
                    idB = EventText(index);
                }
                break;
            }
        case 4 :
            idA = 0xF5;
            idB = GetEventTextId(g_widgetMgr.m_w0070.m_entries[g_widgetMgr.m_w0070.m_sel].index, g_widgetMgr.m_w0070.IsSelectedLocked());
            break;
        }
        a = g_textBank->strings[idA];
        b = g_textBank->strings[idB];
    } else {
        b = a = g_feBlankText;
    }
    if (title) {
        if (g_widgetMgr.m_w0A98.m_active) {
            g_widgetMgr.m_w0A98.Raw < const unsigned short * > (0x20) = a;
        } else {
            g_widgetMgr.m_w0A98.SetText(0xE, a);
        }
    }
    if (g_widgetMgr.m_w0D08.m_active) {
        g_widgetMgr.m_w0D08.SetText(b, true, false, krPopupTop);
    } else {
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_fe_46889C.text = b;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
    }
}

// FUNCTION: 0x00074940
// Matches with a plain m_mode (SetModeForwarded), the harness's Func_1E3D0 taking record in EBX
// (that freed EBX for the zero) and the item written through a reference (it biases the loop pointer
// to +0x1D as the game does).
// Activates the page screen: resets the fade, plays the click, starts the menu music, lists the
// three regions (name, locked, has content), then opens the picker for `mode` (0 = region list,
// 1 = vehicles, 4/other = events) and the course panel.
bool C_vt_003AC0D8::Func_74940(int a, int mode, int b)
{
    CONV_STACK_THIS();
    SProfileRecord *profile = g_profile;
    SetCurrentScreen(this);
    g_sfx.Play(g_sfx.m_channelB, 0x733C0C755C900000ui64, 0.24f, 1.0f, false, 0.0f);
    g_musicPlayer.SetModeForwarded(1);
    m_08 = a;
    m_10 = false;
    m_11 = false;
    m_12 = false;
    g_fe_4A1D46 = false;
    g_widgetMgr.m_w0000.Open(0);
    for (int i = 0; i < 3; i++) {
        bool locked = !IsRegionAvailable(i);
        bool hasContent = Func_1E3D0(true, profile, i) || Func_1E3D0(false, profile, i);
        SItem &item = m_items[i];
        item.text = g_textBank->strings[379 + i];
        item.locked = locked;
        item.hasContent = hasContent;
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
// (f42o) The music mode 0x411BE4 and the flag 0x411C15 are CSoundMgr members (+0x68D4 / +0x6905): as externs of
// their own nothing escaped them in the whole-program link and the load was hoisted over the m_0C store (f42m).

// Starts the fade-out to the next screen: `code` goes to g_feFade.m_result, the confirming pad is remembered
// when `pad` is set (Slot0's exits).
static __forceinline void LeaveScreen(int code, bool pad)
{
    if (pad)
        g_feFade.m_pad = g_game.input.m_b38;
    g_feFade.m_result = code;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 3;
}

// Restarts the full-screen fader (g_widgetMgr.m_w0000) in `style` on its two heap layers: the block every
// movie/notice screen opens with (see C_vt_003AC06C.cpp). The original's helper held a 16-byte object the
// optimiser deleted, so its callers realign `and esp,-16` (core/conv.h).
static __forceinline void FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = *w;
    int l1 = g_widgetMgr.m_w0000.m_layer + 1;
    int l2 = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = style;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[l2].mode = 16;
    g_feFade.m_texDict.m_layers[l1].mode = 8;
}

// FUNCTION: 0x00074c60 ?Slot0@C_vt_003AC0D8@@UAEXXZ
// (history: esc251 decompdecomp's live body (Func_74750's first argument inverted at every call site vs the first
// transcription, exits written with PlayFeBackSound/PlayFeStartSound, g_profile stored to a MATCH_VOLATILE slot) and its
// Slot0 callee stand-ins (harness .slot0.cpp, SS_F0EA0); esc326 MATCH, three fixes: g_soundMgr.m_musicMode (g_soundMgr+0x68D4)
// escaped again in the driver (esc305 had un-escaped it: 11 -> 19), FeFaderBegin writes the fader through a reference
// local with the layers read from g_widgetMgr.m_w0000 (the `add ecx,2` right after the lea, as 0x8B210), and the
// three widget Release stand-ins defined (unresolved, they shared one address: the last 4))
// The page screen's per-frame update: page 0 (region list), 1 (vehicle picker), 2/4 (event picker).
void C_vt_003AC0D8::Slot0()
{
    // MATCH_VOLATILE: the game stores g_profile into its one frame slot at entry and never reads it back
    // (a plain local, an address-taken one and a pinned one are all optimised away).
    SProfileRecord *MATCH_VOLATILE profile = g_profile;
    if (g_feFade.m_phase != 5)
        return;
    m_08 = g_widgetMgr.m_w5D60.m_58;
    switch (m_04) {
    case 0:
        if (g_fe_4A1D46 && g_widgetMgr.m_w0000.Open(0))
            g_fe_4A1D46 = false;
        if (g_soundMgr.m_musicMode != 1) {
            g_soundMgr.m_6905 = 0;
            g_soundMgr.m_musicMode = 1;
        }
        switch (g_widgetMgr.m_w5D60.m_54) {
        case 1:
            if (g_widgetMgr.m_w0AC4.m_active)
                g_widgetMgr.m_w0AC4.Func_F1DB0();
            g_widgetMgr.m_w0AC4.Setup(440.0f, 150.0f, krMenuGapX, krMenuGapY, (CFeListPos *)&m_14, (CMenuItem *)m_items, false, 136.0f, true);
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
            Func_74750(true, true);
            g_widgetMgr.m_w5D60.CB3GlobeComponent::Release();
            return;
        default:
            return;
        }
        if (m_12)
            Func_74750(false, true);
        if (g_game.input.MenuBack(0)) {
            g_sfx.Func_141480();
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
            return;
        }
        if (g_game.input.MenuPressed10(0)) {
            g_sfx.Func_141480();
            g_feFade.m_result = 0x49;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
            return;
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
            Func_74750(true, true);
            return;
        }
        {
            int pick;
            if (g_game.input.MenuLeft(0) || g_game.input.MenuUp(0)) {
                pick = m_08;
                do {
                    if (--pick < 0)
                        pick = 2;
                } while (!IsRegionAvailable(pick));
            } else if (g_game.input.MenuRight(0) || g_game.input.MenuDown(0)) {
                pick = m_08;
                do {
                    pick = pick + 1 < 3 ? pick + 1 : 0;
                } while (!IsRegionAvailable(pick));
            } else {
                return;
            }
            if (pick == m_08)
                return;
            m_08 = pick;
            m_14 = (short)pick;
            g_sfx.PlayGTurn();
            g_widgetMgr.m_w5D60.Func_C7C20(m_08);
            return;
        }
    case 1:
        if (g_fe_4A1D46) {
            FeFaderBegin(&g_widgetMgr.m_w0000, 4);
            g_widgetMgr.m_w0000.Start(0);
            g_widgetMgr.m_w0000.Update();
            g_fe_4A1D46 = false;
        }
        if (g_soundMgr.m_musicMode != 2) {
            g_soundMgr.m_6905 = 0;
            g_soundMgr.m_musicMode = 2;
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
            Func_74750(false, true);
        if (g_game.input.MenuAccept(0)) {
            if ((CurrentStateId(&g_menuFlow) == kState_2C8 || CurrentStateId(&g_menuFlow) == kState_6D8) &&
                !g_widgetMgr.m_w0070.m_isVehicle) {
                *((char *)&g_game + 0x2D09A) = 0;       // 0x004D423A
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                g_feFade.m_pad = g_game.input.m_b38;
                PlayFeStartSound();
                return;
            }
            g_widgetMgr.m_w0070.Func_E0CA0();
            g_widgetMgr.m_w0D80.Func_D5DA0(0x800000105ULL, 0);
            if (g_widgetMgr.m_w0070.m_isVehicle) {
                m_04 = 2;
                Func_74750(true, true);
                return;
            }
            m_04 = 4;
            Func_74750(true, true);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            if (m_10)
                g_widgetMgr.m_w0070.Release();
            if (!m_11) {
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Func_F1DB0();
                g_widgetMgr.m_w0AC4.Setup(440.0f, 150.0f, 30.0f, 40.0f, (CFeListPos *)&m_14, (CMenuItem *)m_items, false, 136.0f, true);
                m_11 = true;
            } else {
                g_widgetMgr.m_w0AC4.SetFlags(false, true);
            }
            m_10 = false;
            g_widgetMgr.m_w5D60.Func_C5B20(m_08);
            m_04 = 0;
            Func_74750(true, true);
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
        if (g_game.input.MenuPressed10(0)) {
            g_sfx.Func_141480();
            g_feFade.m_result = 0x49;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
        }
        return;
    case 2:
    case 4:
        {
            int picker = *(signed char *)&g_widgetMgr.m_w0070.m_8e4;
            if (picker == 3 && m_0C != 3) {
                if (g_widgetMgr.m_w0070.IsSelectedLocked())
                    g_widgetMgr.m_w0D80.Func_D5DA0(0x800000101ULL, picker);
                else
                    g_widgetMgr.m_w0D80.Func_D5DA0(0x800000105ULL, picker);
            }
            m_0C = picker;
            if (g_soundMgr.m_musicMode != 3)
                g_soundMgr.m_musicMode = 3;
            if (*(signed char *)&g_widgetMgr.m_w0070.m_8e4 != 3)
                return;
        }
        if (m_12)
            Func_74750(false, true);
        if (g_game.input.MenuAccept(0) && !g_widgetMgr.m_w0070.IsSelectedLocked()) {
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.Func_141480();
            g_widgetMgr.m_w0070.Func_E0E80();
            m_04 = 1;
            Func_74750(true, true);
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
        if (g_game.input.MenuPressed10(0)) {
            g_sfx.Func_141480();
            g_feFade.m_result = 0x49;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
        }
        return;
    default:
        return;
    }
}

#if 0   // esc251: the first transcription (Func_74750 arguments guessed the other way round), kept for reference
void C_vt_003AC0D8::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    m_08 = g_widgetMgr.m_w5D60.m_58;
    switch (m_04) {
    case 0:
        if (g_fe_4A1D46 && g_widgetMgr.m_w0000.Open(0))
            g_fe_4A1D46 = false;
        if (g_soundMgr.m_musicMode != 1) {
            g_soundMgr.m_6905 = 0;
            g_soundMgr.m_musicMode = 1;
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
            g_feFade.m_result = 3;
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
            g_widgetMgr.m_w0000.m_64 = g_feFade.m_19fd;
            g_widgetMgr.m_w0000.m_active = true;
            g_widgetMgr.m_w0000.m_0B = false;
            g_widgetMgr.m_w0000.m_style = 4;
            g_widgetMgr.m_w0000.m_fade = -1.0f;
            g_widgetMgr.m_w0000.m_fadeTime = -1.0f;
            g_widgetMgr.m_w0000.m_68 = false;
            g_feFade.m_texDict.m_layers[hi].mode = 0x10;
            g_feFade.m_texDict.m_layers[lo].mode = 8;
            g_widgetMgr.m_w0000.Start(0);
            g_widgetMgr.m_w0000.Update();
            g_fe_4A1D46 = false;
        }
        if (g_soundMgr.m_musicMode != 2) {
            g_soundMgr.m_6905 = 0;
            g_soundMgr.m_musicMode = 2;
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
                g_feFade.m_pad = g_game.input.m_b38;
                *((char *)&g_game + 0x2D09A) = 0;       // 0x004D423A
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                if (g_sfx.m_started) {
                    *((char *)&g_game + 0x2D09A) = 0;   // 0x004D423A
                    g_feFade.m_timer = g_feFadeDuration;
                    g_feFade.m_phase = 3;
                    g_feFade.m_result = 0;
                    g_feFade.m_startFlag = false;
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
        g_feFade.m_result = 0x49;
    backTail:
        g_feFade.m_timer = g_feFadeDuration;
        if (g_sfx.m_backStarted) {
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            g_feFade.m_startFlag = false;
            return;
        }
        {
            bool loop = true;
            if (!g_sfx.m_enabled) {
                loop = false;
                g_feFade.m_timer = g_feFadeDuration;
            }
            g_feFade.m_startFlag = false;
            g_feFade.m_phase = 4;
            g_sfx.m_backStarted = true;
            g_feFadeDuration = g_feFade.m_timer;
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
            if (g_soundMgr.m_musicMode != 3)
                g_soundMgr.m_musicMode = 3;
            if (*(signed char *)&g_widgetMgr.m_w0070.m_8e4 != 3)
                return;
        }
        if (m_12)
            Func_74750(true, true);
        if (g_game.input.MenuAccept(0) && !g_widgetMgr.m_w0070.IsSelectedLocked()) {
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 0;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            if (g_sfx.m_started) {
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                return;
            }
            g_sfx.m_started = true;
            if (g_sfx.m_enabled) {
                g_feFade.m_startFlag = false;
                g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                return;
            }
        startTail:
            g_feFade.m_startFlag = false;
            g_feFade.m_result = 0;
            g_feFade.m_phase = 3;
            g_sfx.m_started = true;
            g_feFade.m_timer = g_feFadeDuration;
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
#endif

// FUNCTION: 0x000755d0
void C_vt_003AC0D8::Slot1()
{
    m_10 = false;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const unsigned short g_feBlankText[2] = { 32, 0 }; // 0x0038F358
bool g_fe_4A1D46 = false;                                // 0x004A1D46
// ==== end of data ====
