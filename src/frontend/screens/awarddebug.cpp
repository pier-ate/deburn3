// Award debug menu helpers (config/tu_split.csv, 0x7ADF0-0x7B730). Only the counter step is
// decompiled so far.
#include "frontend/p17_fe.h"
#include "core/maths.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "core/textbank.h"
#include "cg1/unicode.h"
#include "game/savegame.h"
#include "gamemodes/racestats.h"
#include <string.h>
#include <stdio.h>
#include "cg1/wstring.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "audio/sfxplayer.h"

extern unsigned short *g_feTextHeap;    // 0x00559278 bump allocator for screen texts
extern float g_fe_56B3D8;               // 0x0056B3D8 (placeholder: the menu width)

// FUNCTION: 0x0007adf0 ?Activate@C_vt_003ABFBC@@ (NONMATCHING only the position of `m_10 = -1`: the game stores it after loading g_fe_56B3D8 and pushing the width/0 for Setup, ours before the load; everything else identical; tried: width local (spilled), items local, list pointer local (fixed the EBX/EDI homes), do-while loop (fixed the unroll))
// The debug unlock menu: becomes the current screen, fills in its four choices and lays the list out.
bool C_vt_003ABFBC::Activate()
{
    SetCurrentScreen(this);
    CFeListPos *list = &m_list;
    list->pos = m_04;
    list->count = 9;
    int i = 0;
    do {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 64;
        m_texts[i] = text;
        i++;
    } while (i < 9);
    Utf8ToUnicode("Unlock All", m_texts[0], 0x40);
    Utf8ToUnicode("Lock All", m_texts[1], 0x40);
    Utf8ToUnicode("Show All Race Awards", m_texts[2], 0x40);
    Utf8ToUnicode("Show All Crash Awards", m_texts[3], 0x40);
    BuildItems();
    m_10 = -1;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, m_menu, false, g_fe_56B3D8, false);
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0xCE]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

extern const int g_modeTextIds3[];      // 0x0039FB60 text id per mode
extern const int g_goalTextIds[];       // 0x0039EA18 text id per goal
extern unsigned g_dnasError;            // 0x004A1D88 (next to g_netClock)

// FUNCTION: 0x0007b320 ?BuildItems@C_vt_003ABFBC@@QAEXXZ (NONMATCHING everything up to the nine item copies matches (this arrives in ESI); the game does load text i, store its two bytes, store the dword, per item in order, ours batches the loads of the next items above the byte stores and the byte stores at the end; tried: text/enabled/highlight statement orders, a rolled loop (unroll fails, this goes to EAX), per-item local pointers; permuter candidate)
// Fills the debug menu's text lines (two profile counters, the mode and goal descriptions with
// their locked/unlocked tag, the DNAS error) and copies the nine texts into the menu items.
void C_vt_003ABFBC::BuildItems()
{
    char buf[0x40];
    SProfileRecord *profile = g_profile;
    unsigned bonus = *(unsigned *)((char *)profile + 0x40);
    unsigned cash = *(unsigned *)((char *)profile + 0x44);
    _snprintf(buf, 0x40, "BPs : %u", bonus);
    Utf8ToUnicode(buf, m_texts[4], 0x40);
    _snprintf(buf, 0x40, "C$s: %u", cash);
    Utf8ToUnicode(buf, m_texts[5], 0x40);
    _snprintf(buf, 0x36, "[%s] ", g_savedGoalMet[m_08] ? "UL" : "L");
    Utf8ToUnicode(buf, m_texts[6], 0xA);
    WStrNCat(m_texts[6], g_textBank->strings[g_modeTextIds3[m_08]], 0x36);
    _snprintf(buf, 0x36, "[%s] ", profile->goalDone[m_0C] ? "UL" : "L");
    Utf8ToUnicode(buf, m_texts[7], 0xA);
    WStrNCat(m_texts[7], g_textBank->strings[g_goalTextIds[m_0C]], 0x36);
    _snprintf(buf, 0x40, "DNAS err : %u", g_dnasError);
    Utf8ToUnicode(buf, m_texts[8], 0x40);
    {
        unsigned short *t0 = m_texts[0];
        m_menu[0].enabled = false;
        m_menu[0].highlight = false;
        m_menu[0].text = t0;
    }
    {
        unsigned short *t1 = m_texts[1];
        m_menu[1].enabled = false;
        m_menu[1].highlight = false;
        m_menu[1].text = t1;
    }
    {
        unsigned short *t2 = m_texts[2];
        m_menu[2].enabled = false;
        m_menu[2].highlight = false;
        m_menu[2].text = t2;
    }
    {
        unsigned short *t3 = m_texts[3];
        m_menu[3].enabled = false;
        m_menu[3].highlight = false;
        m_menu[3].text = t3;
    }
    {
        unsigned short *t4 = m_texts[4];
        m_menu[4].enabled = false;
        m_menu[4].highlight = false;
        m_menu[4].text = t4;
    }
    {
        unsigned short *t5 = m_texts[5];
        m_menu[5].enabled = false;
        m_menu[5].highlight = false;
        m_menu[5].text = t5;
    }
    {
        unsigned short *t6 = m_texts[6];
        m_menu[6].enabled = false;
        m_menu[6].highlight = false;
        m_menu[6].text = t6;
    }
    {
        unsigned short *t7 = m_texts[7];
        m_menu[7].enabled = false;
        m_menu[7].highlight = false;
        m_menu[7].text = t7;
    }
    {
        unsigned short *t8 = m_texts[8];
        m_menu[8].enabled = false;
        m_menu[8].highlight = false;
        m_menu[8].text = t8;
    }
}

extern const int g_goalTypes[20];       // 0x0039FBB0 profile counter picked by each goal
extern const int g_goalTargets[20];     // 0x0039FC00
extern bool g_carUnlocked[0x58 * 4 + 2];    // 0x0044CFC8 start of the profile blocks
extern bool g_profileCopyB[0x58 * 4 + 2];   // 0x0044D4B8 their copy

// FUNCTION: 0x0007b4d0 ?RaiseGoalCounter@@YAXH@Z
// Debug unlock of one goal: raises the profile counter the goal tests to at least its target
// (unless the saved goal flag is already set), re-applies the profile and refreshes the copy.
#pragma inline_depth(0)             // the game calls Max (0x11510) out of line here
void RaiseGoalCounter(int goal)
{
    SProfileRecord *rec = g_profile;
    if (g_savedGoalMet[goal])
        return;
    int target = g_goalTargets[goal];
    switch (g_goalTypes[goal]) {
    case 0:  rec->goalCounts[5]  = Max(rec->goalCounts[5], target);  break;
    case 1:  rec->goalCounts[0]  = Max(rec->goalCounts[0], target);  break;
    case 3:  rec->goalCounts[1]  = Max(rec->goalCounts[1], target);  break;
    case 2:  rec->goalCounts[3]  = Max(rec->goalCounts[3], target);  break;
    case 5:  rec->goalCounts[4]  = Max(rec->goalCounts[4], target);  break;
    case 4:  rec->goalCounts[2]  = Max(rec->goalCounts[2], target);  break;
    case 6:  rec->goalCounts[9]  = Max(rec->goalCounts[9], target);  break;
    case 7:  rec->goalCounts[10] = Max(rec->goalCounts[10], target); break;
    case 8:  rec->goalCounts[11] = Max(rec->goalCounts[11], target); break;
    case 9:  rec->goalCounts[12] = Max(rec->goalCounts[12], target); break;
    case 10: rec->goalCounts[6]  = Max(rec->goalCounts[6], target);  break;
    case 11: rec->goalCounts[13] = Max(rec->goalCounts[13], target); break;
    case 12: rec->goalCounts[14] = Max(rec->goalCounts[14], target); break;
    case 13: rec->goalCounts[7]  = Max(rec->goalCounts[7], target);  break;
    case 14: *(int *)((char *)rec + 0x154) = Max(*(int *)((char *)rec + 0x154), target); break;
    }
    ApplyProfile(rec);
    memcpy(g_profileCopyB, g_carUnlocked, 0x58 * 4 + 2);
}
#pragma inline_depth()

// FUNCTION: 0x0007b6c0 ?Adjust@CAwardCounter@@QAEXH@Z
// Adds `delta` to the counter, scaled by tens while the counter has more digits than the step,
// and keeps the add from wrapping (the step falls to a tenth when it would overflow).
void CAwardCounter::Adjust(int delta)
{
    for (unsigned step = 10; step < 0xFFFFFFFF; step *= 10) {
        if (m_value < step)
            break;
        delta *= 10;
    }
    unsigned inc = delta;
    if (AbsInt(delta) + m_value < m_value) {
        inc = delta / 10;
    }
    m_value += inc;
}

extern bool g_fe_4A1D44;                // 0x004A1D44 (the HUD flag next to g_hudMaxPools)
void Profile_1BFD0(SProfileRecord *record);     // 0x0001BFD0 (record=EAX): unlock everything
void Profile_1C1D0(SProfileRecord *record);     // 0x0001C1D0 (record=EDX): fresh profile
void RaiseGoalCounter(int goal);

// 16-bit input words of a player's pad block that the debug menu reads (+0x10 left, +0x1C right,
// +0x40 accept, +0x58 back; +0x28 up and +0x34 down are in COnlinePlayerInput).
static __forceinline short PadWord(COnlinePlayerInput *in, int offset) { return *(short *)((char *)in + offset); }

// FeStartScreenForward (0x63A80) and FeStartScreenBack (0x63B00) inlined with a constant result:
// the fade phase and timer restart, and the start/back cue played once.
static __forceinline void StartForward(int result, bool flag)
{
    float restart = g_fe_557838;
    g_fe_557A68 = result;
    g_feFlag_55927F = flag;
    g_feScreenTimer = restart;
    g_feScreenPhase = 3;
    if (!g_sfx.m_started) {
        g_sfx.m_started = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}

static __forceinline void StartBack(int result, bool flag)
{
    float restart = g_fe_557838;
    g_fe_557A68 = result;
    g_feFlag_55927F = flag;
    g_feScreenTimer = restart;
    g_feScreenPhase = 4;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x0007af50 ?Slot0@C_vt_003ABFBC@@UAEXXZ (NONMATCHING structure differs only in the forward-fade tails: the game has one copy of the phase stores for cases 0/1 (laid out right after case 0, case 1 jumps to it), one for cases 2/3 (after case 3) and one shared sound tail, we expand StartForward in each case; the remaining arms (back, cursor, the five value rows) match; tried: separate vs shared case bodies, direct g_dnasError reads (fixed the DNAS arm))
// Per-frame input of the debug unlock menu: accept runs the chosen row (unlock/lock all, show the
// award screens, step a goal), back leaves, up/down move the cursor and left/right change the
// value of the row (two profile counters, the goal index, the mode index, the DNAS error).
void C_vt_003ABFBC::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    COnlinePlayerInput *in = &g_onlinePlayers[g_onlineActivePlayer];
    if (PadWord(in, 0x40)) {
        m_04 = m_list.pos;
        switch (m_list.pos) {
        case 0:
            Profile_1BFD0(g_profile);
            g_fe_557A6C = *(signed char *)&g_onlinePlayers[4];
            StartForward(2, false);
            break;
        case 1:
            Profile_1C1D0(g_profile);
            g_fe_557A6C = *(signed char *)&g_onlinePlayers[4];
            StartForward(2, false);
            break;
        case 2:
            g_fe_557A6C = *(signed char *)&g_onlinePlayers[4];
            g_fe_4A1D44 = true;
            StartForward(2, false);
            break;
        case 3:
            g_fe_557A6C = *(signed char *)&g_onlinePlayers[4];
            g_fe_4A1D44 = true;
            StartForward(2, false);
            break;
        case 6:
            RaiseGoalCounter(m_08);
            BuildItems();
            break;
        case 7: {
            char *flag = (char *)(m_0C + (int)g_profile + 0x433);
            *flag = *flag == 0;
            BuildItems();
            break;
        }
        }
        return;
    }
    if (PadWord(in, 0x58)) {
        StartBack(3, false);
        return;
    }
    if (in->m_28) {
        unsigned short pos = m_list.pos;
        if (pos) {
            m_list.pos = pos - 1;
            return;
        }
    }
    if (in->m_34) {
        if (m_list.Next())
            return;
    }
    unsigned short left = PadWord(in, 0x10);
    if (!left && !PadWord(in, 0x1c))
        return;
    SProfileRecord *rec = g_profile;
    switch (m_list.pos) {
    case 4: {
        CAwardCounter *c = (CAwardCounter *)((char *)rec + 0x40);
        if (left && c->m_value > 0) {
            c->Adjust(-1);
            BuildItems();
            return;
        }
        if (PadWord(in, 0x1c) && c->m_value < 0xFFFFFFFF) {
            c->Adjust(1);
            BuildItems();
            return;
        }
        BuildItems();
        return;
    }
    case 5: {
        CAwardCounter *c = (CAwardCounter *)((char *)rec + 0x44);
        if (left && c->m_value > 0) {
            c->Adjust(-1);
            BuildItems();
            return;
        }
        if (PadWord(in, 0x1c) && c->m_value < 0xFFFFFFFF) {
            c->Adjust(1);
            BuildItems();
            return;
        }
        BuildItems();
        return;
    }
    case 6:
        if (left && m_08 > 0) {
            m_08--;
            BuildItems();
            return;
        }
        if (PadWord(in, 0x1c) && m_08 < 19) {
            m_08++;
            BuildItems();
            return;
        }
        BuildItems();
        return;
    case 7:
        if (left && m_0C > 0) {
            m_0C--;
            BuildItems();
            return;
        }
        if (PadWord(in, 0x1c) && m_0C < 19) {
            m_0C++;
            BuildItems();
            return;
        }
        BuildItems();
        return;
    case 8:
        if (left && g_dnasError > 0) {
            g_dnasError--;
            BuildItems();
            return;
        }
        if (PadWord(in, 0x1c) && g_dnasError < 1000)
            g_dnasError++;
        BuildItems();
        return;
    }
}
