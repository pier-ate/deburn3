// Front-end screen C_vt_003ABFD4 (g_screenMgr+0x185C), the sound-options screen
// (config/tu_split.csv, 0x828F0-0x82F5F). Not yet decompiled: Slot0 (0x82BB0, 850 bytes), 0x828F0
// (700 bytes) and 0x82F30.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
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

extern float g_fe_572104[];             // 0x00572104 the scale per item type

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

// FUNCTION: 0x000828f0 ?Func_828F0@C_vt_003ABFD4@@ (NONMATCHING prologue/this=EBX/and esp,-16 reproduced via a dead CVec4 local, but the original keeps a live 16-byte object (sub esp,0x18 with count/a/c at [esp+0x14..0x1c]) and shares edi=0 / edx=3 constant registers; ours uses eax/ecx for the zeros and keeps a/c in registers; tried: no CVec4 (and esp,-8 only), ALIGN_UNTRUSTED_CALL driver, dead CVec4)
// Activation (this EBX, `x` on the stack): lays out the headings and the option rows by game mode
// (replay / crash set-up: one row; options: two rows; else three), opens the header widgets and
// starts the speaker or effects test, then shows the value of every row.
bool C_vt_003ABFD4::Func_828F0(bool x)
{
    CSoundScreenView *v = (CSoundScreenView *)this;
    CVec4 align16;  // the original realigns to 16 (and esp,-16)
    (void)align16;
    SetCurrentScreen(this);
    v->m_54 = false;
    v->m_mode = 0;
    SMenuBody *body = &v->m_body0;
    body->title = g_textBank->strings[0x187];
    body->kind = 7;
    body->items = 0;
    body->style = 0x13;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    v->m_rows[0] = 0;
    int count = 1;
    if (!g_race.IsShowingReplay() && !(g_session && (void *)g_session == (void *)&g_crashSetup2P)) {
        v->m_mode = 1;
        v->m_body1.title = g_textBank->strings[0x186];
        v->m_body1.kind = 7;
        v->m_body1.items = 0;
        v->m_body1.style = 0x13;
        v->m_body1.m_0e = 0;
        v->m_body1.m_10 = 0;
        v->m_body1.m_04 = 0;
        v->m_rows[1] = 1;
        count = 2;
        if (!g_fe_5A3759) {
            v->m_mode = 2;
            v->m_body2.title = g_textBank->strings[0x9ED];
            v->m_body2.style = 2;
            v->m_body2.items = (void *)0x3EAFD0;
            v->m_body2.kind = 4;
            v->m_body2.m_0e = 0;
            v->m_body2.m_10 = 0;
            v->m_body2.m_04 = 0;
            v->m_rows[2] = 2;
            count = 3;
            if (!x)
                v->m_mode = 3;
        }
    }
    for (int i = count; i < 3; i++)
        v->m_rows[i] = 3;
    v->m_list.pos = 0;
    v->m_list.count = count;
    int a;
    int c = 0xF;
    switch (v->m_mode) {
    case 0:
        c = 0xC;
        // fall through
    case 1:
    case 2: {
        g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[0x183]);
        a = 0x18A;
        C_vt_003AB4F0 &fader = g_widgetMgr.m_w0000;
        int layer = fader.m_layer;
        fader.m_64 = g_feFlag_55927D;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = 7;
        fader.m_fade = -1.0f;
        fader.m_fadeTime = -1.0f;
        fader.m_68 = false;
        g_feHeapLayers[layer + 2].mode = 16;
        g_feHeapLayers[layer + 1].mode = 8;
        g_sfx.StartEffectsTest();
        break;
    }
    case 3:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x183]);
        a = 0x10A;
        g_widgetMgr.m_w0000.Open(0);
        g_sfx.StartSpeakerTest();
        break;
    }
    g_widgetMgr.m_w0D80.Func_D4700(a, 0, c);
    g_widgetMgr.m_w0B9C.Func_EF170((SMenuHeader *)&v->m_list, 240.0f, &v->m_body0);
    g_widgetMgr.m_w0A7C.Refresh();
    for (int i = 0; i < count; i++)
        Func_82F30(i);
    return true;
}

// FUNCTION: 0x00082f10
// Restarts the sound-test countdown; the screen's "busy" flag is cleared again unless it is
// being left.
void C_vt_003ABFD4::Slot1()
{
    g_sfx.m_testTimer = 1;
    if (!m_54)
        g_feFlag_55927E = false;
}

// FUNCTION: 0x00082f30 (NONMATCHING: type kept in DL (mov dl / movzx edx,dl) instead of AL/direct movzx EDX, volume loads/tails scheduled differently; tried: separate cases, goto-shared volume, ternary if-chain, int/unsigned/unsigned char type)
// Shows the value of option row i (selected by the row's kind) on the sound-options menu.
void C_vt_003ABFD4::Func_82F30(int i)
{
    int value;
    unsigned char type;
    int volume;
    switch (((int *)this)[0x11 + i]) {
    case 2:
        type = g_widgetMgr.m_w0B9C.Items()[i].type;
        if (type == 0 || type == 6)
            return;
        value = (int)((char *)&g_options)[0x39];
        break;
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
    g_widgetMgr.m_w0B9C.SetItem(i, value, g_fe_572104[type]);
}
