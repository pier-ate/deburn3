// Front-end screen C_vt_003ABFD4 (g_screenMgr+0x185C), the sound-options screen
// (config/tu_split.csv, 0x828F0-0x82F5F). Not yet decompiled: Slot0 (0x82BB0, 850 bytes), 0x828F0
// (700 bytes) and 0x82F30.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 227 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants227(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "app/feloadtask.h"
#include "game/savegame.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "frontend/felist.h"
#include "frontend/feheap.h"
#include "frontend/C_vt_003AB4C8.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "game/eventrequest.h"
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"
#include "game/input.h"
#include "frontend/flow.h"
#include "net/netsession_min.h"

extern const float krItemTextCentreX[9];  // 0x00572104 the scale per item type
int g_soundMenuTexts[2] = { 414, 413 };   // 0x003EAFD0 text numbers of the second list's two entries (q27x: was read as the bare address 0x3EAFD0)

// Leaving the screen: where to go next (g_feFade.m_result), its flag, and the restarted timer in the
// fade-out phase (4).
__forceinline void LeaveSoundScreen(int next, bool flag)
{
    g_feFade.m_result = next;
    g_feFade.m_startFlag = flag;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 4;
}

// This screen's members: the cursor/count pair, three menu descriptions (the first two are
// headings, the last one lists the options) and the kind of each row.
struct CSoundScreenView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04 cursor and item count (also the header the widget takes)
    SMenuBody   m_body0;                // +0x08
    SMenuBody   m_body1;                // +0x1C
    SMenuBody   m_body2;                // +0x30
    int         m_rows[3];              // +0x44 what each row does (Func_82F30 switches on it)
    int         m_mode;                 // +0x50
    bool        m_54;                   // +0x54
};
typedef char CheckSize_SoundScreenView[sizeof(CSoundScreenView) == 0x58 ? 1 : -1];

// The 16-aligned frame of 0x828F0 without an __m128-class object in the body itself: a dead CVec4 written
// in Func_828F0 made it an aligned holder (esc570) and took FindSound 0x1C9E50's EBX id away in the whole
// program (through StartEffectsTest 0x141D20); in a forceinline helper it still gives `and esp,-16` (esc591).
static __forceinline void SoundScreenAlign16()
{
    CVec4 align16;
    (void)align16;
}

// FUNCTION: 0x000828f0 ?Func_828F0@C_vt_003ABFD4@@ (MATCH m5b 2 -> 0: the first title in equal arms. History: m1c 17 -> 2, ~80 forms: count is a plain int whose last store (3) alone is volatile; all three volatile 59, `= 2` and `= 3` 116. Left: the first title in EAX (ours EDX). No gain (all 2-3): equal arms on the title, the text bank or its table, a title / table local, one title local shared by the three rows, the body set-up in a helper. Older: h17d 17 unchanged, 37 forms: a plain int count 116 wherever it is set, a `short` count 58 (zero stays in EDI, count in memory; a movsx too many); the whole of Open expanded with mode 7 (backgroundopen.h) also 17 and needs no SoundScreenAlign16. h16d 28 -> 17: the list through a pointer, the last loop's bound read once into a local; two of the three `volatile` locals dropped (a, c: same code). Left: the title in EAX (ours EDX), the three set-up instructions of the fill loop. In the game count is an ordinary local spilled to [esp+0x14] (EAX keeps it over the fill, reloaded only where rep stosd clobbers it), with 0 in EDI and 3 in EDX; a plain int takes EDI (116-121 in 15 forms), CONV_EXPOSE 65. MATCH_VOLATILE `count` stays for review. h10d 44 -> 28: `count = 2` before the first row. h6d (44 kept): 37 with the row count and the prompt mask as
// `volatile int` (then zero stays in EDI and 3 in EDX as in the game), not kept: volatile without a match; plain ints 76 at best over 1,000
// forms. Older: prologue/this=EBX/and esp,-16 reproduced via a dead CVec4 local, but the original keeps a live 16-byte object (sub esp,0x18 with count/a/c at [esp+0x14..0x1c]) and shares edi=0 / edx=3 constant registers; ours uses eax/ecx for the zeros and keeps a/c in registers; tried: no CVec4 (and esp,-8 only), ALIGN_UNTRUSTED_CALL driver, dead CVec4; esc390: the driver's IsShowingReplay stand-in now reads `this` (+0x2E1D0) so it keeps the game's this=EAX (`mov eax,0x4A71A0` before the call): 115 -> 106; left: ours hoists the m_rows[1]/m_rows[2] = 1/2 stores above the m_body1/m_body2 stores (the game keeps them last, constant in ECX), the rep-stosd tail order and the case-1 SetText argument registers)
// h2l (44, unchanged). Tried: count / a / c as plain ints (160; only count plain 155), as one aligned array, struct or
// union (160), exposed (122); each case with its own copy of the body or of the last call (164..414); the first title in
// a local (44); the count re-read for the list store (60).
// f12d 106 -> 44:the row kinds stored through one walking pointer (`int *row = &v->m_rows[1]; *row++ = 1; .. *row = 2`:
// the stores then stay after each body's stores and share the mode's constant register, 76), `a` assigned before
// each SetText call (the game stores [esp+0x1c] before the call: 60), the list count read into a `short rows` local
// before pos is cleared (44). Left: body0/body1's title load reuses EAX in the game (ours takes the third register),
// the fill loop computes `3 - count` after the `lea edi`, count is re-read before the `xor edi,edi`, and the last
// loop keeps count in EDI (ours re-reads the volatile each pass). Lead, not tried (needs an ltcgfull run, esc570):
// count/a/c sit at +4/+8/+0xC of the 16-aligned 16-byte slot at [esp+8], read like plain members (cached in EDI
// across Func_82F30): one aligned local aggregate {?, count, a, c} instead of three volatiles + SoundScreenAlign16.
// Activation (this EBX, `x` on the stack): lays out the headings and the option rows by game mode
// (replay / crash set-up: one row; options: two rows; else three), opens the header widgets and
// starts the speaker or effects test, then shows the value of every row.
bool C_vt_003ABFD4::Func_828F0(bool x)
{
    CSoundScreenView *v = (CSoundScreenView *)this;
    SoundScreenAlign16();
    SetCurrentScreen(this);
    v->m_54 = false;
    v->m_mode = 0;
    SMenuBody *body = &v->m_body0;
    {
        // matching: the equal arms emit no instruction, but take this load out of the EAX / ECX / EDX rotation (m5b)
        const unsigned short *t = g_textBank->strings[0x187];
        body->title = t ? t : t;
    }
    body->kind = 7;
    body->items = 0;
    body->style = 0x13;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    v->m_rows[0] = 0;
    int count = 1;
    if (!g_game.IsShowingReplay() && !(g_session && (void *)g_session == (void *)&g_game.crashSetup2P)) {
        int *row = &v->m_rows[1];
        v->m_mode = 1;
        v->m_body1.title = g_textBank->strings[0x186];
        v->m_body1.kind = 7;
        v->m_body1.items = 0;
        v->m_body1.style = 0x13;
        v->m_body1.m_0e = 0;
        v->m_body1.m_10 = 0;
        v->m_body1.m_04 = 0;
        count = 2;
        *row++ = 1;
        if (!g_fe_5A3759) {
            v->m_mode = 2;
            v->m_body2.title = g_textBank->strings[0x9ED];
            v->m_body2.style = 2;
            v->m_body2.items = g_soundMenuTexts;
            v->m_body2.kind = 4;
            v->m_body2.m_0e = 0;
            v->m_body2.m_10 = 0;
            v->m_body2.m_04 = 0;
            *row = 2;
            *(volatile int *)&count = 3;        // matching (m1c): count is stored in its stack slot here
            if (!x)
                v->m_mode = 3;
        }
    }
    for (int i = count; i < 3; i++)
        v->m_rows[i] = 3;
    CFeListPos *list = &v->m_list;
    int rows = count;
    list->pos = 0;
    list->count = (short)rows;
    int a;
    int c = 0xF;
    switch (v->m_mode) {
    case 0:
        c = 0xC;
    case 1:
    case 2: {
        a = 0x18A;
        g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[0x183]);
        CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
        int lo = g_widgetMgr.m_w0000.m_layer + 1;
        int hi = g_widgetMgr.m_w0000.m_layer + 2;
        fader.m_64 = g_feFade.m_19fd;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = 7;
        fader.m_fade = -1.0f;
        fader.m_fadeTime = -1.0f;
        fader.m_68 = false;
        g_feFade.m_texDict.m_layers[hi].mode = 16;
        g_feFade.m_texDict.m_layers[lo].mode = 8;
        g_sfx.StartEffectsTest();
        break;
    }
    case 3:
        a = 0x10A;
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x183]);
        g_widgetMgr.m_w0000.Open(0);
        g_sfx.StartSpeakerTest();
        break;
    }
    g_widgetMgr.m_w0D80.Func_D4700(PromptMask(a, 0), c);
    g_widgetMgr.m_w0B9C.Func_EF170((SMenuHeader *)&v->m_list, 240.0f, &v->m_body0);
    g_widgetMgr.m_w0A7C.Refresh();
    int shown = count;
    for (int i = 0; i < shown; i++)
        Func_82F30(i);
    return true;
}

// FUNCTION: 0x00082bb0 ?Slot0@C_vt_003ABFD4@@UAEXXZ
// Idle input of the sound-options screen: runs the sound test of the row under the cursor, then (once the
// screen is showing) up/down move the cursor, left/right change the volume or toggle the option under it, and
// select/back/accept leave.
void C_vt_003ABFD4::Slot0()
{
    CSoundScreenView *v = (CSoundScreenView *)this;
    int row = v->m_rows[v->m_list.pos];
    char who = 0;
    if (row == 0) {
        if (v->m_mode != 3)
            g_sfx.StartEffectsTest();
        else
            g_sfx.StartSpeakerTest();
    } else {
        g_sfx.m_testTimer = 1;
    }
    if (g_feFade.m_phase != 5)
        return;
    if (v->m_mode != 3 && !g_fe_5A3759)
        who = (char)g_game.feLocalPlayer;
    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[who]];

    if (pad->menu.rep[kMenuUp].pressed && v->m_list.pos != 0) {
        v->m_list.pos--;
        return;
    }
    if (pad->menu.rep[kMenuDown].pressed && v->m_list.pos + 1 < v->m_list.count) {
        v->m_list.pos++;
        return;
    }
    if (pad->menu.rep[kMenuLeft].pressed) {
        bool beep = false;
        switch (row) {
        case 2:
            if (g_options.m_39-- == 0)
                g_options.m_39 = 1;
            beep = true;
            break;
        case 1:
            if (g_audioVolumeA >= 5) {
                g_audioVolumeA -= 5;
                beep = true;
            }
            break;
        case 0:
            if (g_audioVolumeB > 5) {
                g_audioVolumeB -= 5;
                beep = true;
            }
            break;
        }
        if (beep)
            g_sfx.Func_141400();
        Func_82F30(v->m_list.pos);
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, 0x4B, 0);
    } else if (pad->menu.rep[kMenuRight].pressed) {
        bool beep = false;
        switch (v->m_list.pos) {
        case 2:
            g_options.m_39++;
            if (g_options.m_39 > 1)
                g_options.m_39 = 0;
            beep = true;
            break;
        case 1:
            g_audioVolumeA += 5;
            if (g_audioVolumeA > 100) {
                g_audioVolumeA = 100;
                break;
            }
            beep = true;
            break;
        case 0:
            g_audioVolumeB += 5;
            if (g_audioVolumeB > 100) {
                g_audioVolumeB = 100;
                break;
            }
            beep = true;
            break;
        }
        if (beep)
            g_sfx.Func_141400();
        Func_82F30(v->m_list.pos);
        if (g_menuFlow.m_current)
            g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, 0x4B, 0);
    } else if (pad->menu.rep[5].pressed) {
        float t = g_feFadeDuration;
        v->m_54 = true;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = t;
        g_feFade.m_phase = 4;
        g_feFade.m_pad = g_game.input.m_b38;
        PlayFeBackSound();
    } else if ((char)pad->Button12(true)) {
        if (v->m_mode == 3) {
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeBackSound();
        } else {
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            g_feFade.m_result = 6;
            g_feFade.m_startFlag = true;
            PlayFeBackSound();
        }
    } else if (pad->menu.rep[6].pressed) {
        v->m_54 = true;
        g_menuFlow.Notify(0x4A, 0);
        LeaveSoundScreen(3, false);
        PlayFeBackSound();
    }
}

// FUNCTION: 0x00082f10
// Restarts the sound-test countdown; the screen's "busy" flag is cleared again unless it is
// being left.
void C_vt_003ABFD4::Slot1()
{
    g_sfx.m_testTimer = 1;
    if (!m_54)
        g_feFade.m_19fe = false;
}

// FUNCTION: 0x00082f30
// Shows the value of option row i (selected by the row's kind) on the sound-options menu.
void C_vt_003ABFD4::Func_82F30(int i)
{
    int value;
    int type;
    int volume;
    switch (((int *)this)[0x11 + i]) {
    case 2: {
        unsigned char t = g_widgetMgr.m_w0B9C.Items()[i].type;
        if (t == 0 || t == 6)
            return;
        type = t;
        value = (int)((char *)&g_options)[0x39];
        break;
    }
    case 1:
        volume = g_audioVolumeA;
        value = volume / 5;
        g_widgetMgr.m_w0B9C.Items()[i].m_00[0xc] = (char)value;
        type = g_widgetMgr.m_w0B9C.Items()[i].type;
        break;
    case 0:
        volume = g_audioVolumeB;
        value = volume / 5;
        g_widgetMgr.m_w0B9C.Items()[i].m_00[0xc] = (char)value;
        type = g_widgetMgr.m_w0B9C.Items()[i].type;
        break;
    default:
        return;
    }
    g_widgetMgr.m_w0B9C.SetItem(i, value, krItemTextCentreX[type]);
}
