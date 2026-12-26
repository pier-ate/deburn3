// Award debug menu helpers (config/tu_split.csv, 0x7ADF0-0x7B730). Only the counter step is
// decompiled so far.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 211 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants211(float r) { return r * krPopupWidth; }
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
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "profile/calculateddata.h"


// FUNCTION: 0x0007adf0 ?Activate@C_vt_003ABFBC@@
// Opens the debug unlock menu: makes it the current screen, allocates the nine item texts,
// fills in the four choice labels, builds the item list and sets up the list widget.
bool C_vt_003ABFBC::Activate()
{
    SetCurrentScreen(this);
    CFeListPos *list = &m_list;
    list->pos = m_04;
    list->count = 9;
    int item = 0;
    do {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 64;
        m_texts[item] = text;
        item++;
    } while (item < 9);
    Utf8ToUnicode("Unlock All", m_texts[0], 0x40);
    Utf8ToUnicode("Lock All", m_texts[1], 0x40);
    Utf8ToUnicode("Show All Race Awards", m_texts[2], 0x40);
    Utf8ToUnicode("Show All Crash Awards", m_texts[3], 0x40);
    BuildItems();
    m_10 = -1;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, m_menu, false, krMenuTotalWidth, false);
    g_widgetMgr.m_w0A98.SetText(14, g_textBank->strings[0xCE]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}
extern unsigned g_dnasError;            // 0x004A1D88 (next to g_netClock)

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
    g_feFade.m_result = result;
    g_feFade.m_startFlag = flag;
    g_feFade.m_timer = restart;
    g_feFade.m_phase = 3;
    if (result < 3)
        g_feFade.m_pad = g_game.input.m_b38;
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
    g_feFade.m_result = result;
    g_feFade.m_startFlag = flag;
    g_feFade.m_timer = restart;
    g_feFade.m_phase = 4;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x0007af50 ?Slot0@C_vt_003ABFBC@@UAEXXZ
// (case 7's `profile` local copy of g_profile gives the game's load order: profile into EAX before m_0C.)
// Per-frame input of the debug unlock menu: accept runs the chosen row (unlock/lock all, show the
// award screens, step a goal), back leaves, up/down move the cursor and left/right change the
// value of the row (two profile counters, the goal index, the mode index, the DNAS error).
void C_vt_003ABFBC::Slot0()
{
    if (g_feFade.m_phase != 5) {
        return;
    }
    COnlinePlayerInput *input = (g_onlinePlayers + g_onlineActivePlayer);
    if (PadWord(input, 0x40)) {
        m_04 = m_list.pos;
        switch (m_list.pos) {
        case 0 :
            Profile_1BFD0(g_profile);
            StartForward(2, false);
            break;
        case 1 :
            Profile_1C1D0(g_profile);
            StartForward(2, false);
            break;
        case 2 :
            g_fe_4A1D44 = true;
            StartForward(2, false);
            break;
        case 3 :
            g_fe_4A1D44 = true;
            StartForward(2, false);
            break;
        case 6 :
            RaiseGoalCounter(m_08);
            BuildItems();
            break;
        case 7 :
            {
                SProfileRecord *profile = g_profile;
                profile->goalDone[m_0C] = !profile->goalDone[m_0C];
                BuildItems();
                break;
            }
        }
        return;
    }
    if (PadWord(input, 0x58)) {
        StartBack(3, false);
        return;
    }
    if (input->m_28) {
        if (m_list.pos) {
            m_list.pos -= 1;
            return;
        }
    }
    if (input->m_34) {
        if (m_list.Next()) {
            return;
        }
    }
    unsigned short left = PadWord(input, 0x10);
    if (!left) {
        if (!PadWord(input, 0x1c)) {
            return;
        }
    }
    SProfileRecord *profile = g_profile;
    switch (m_list.pos) {
    case 4 :
        if (left && *(unsigned *)((char *) profile + 0x40) > 0)
            ((CAwardCounter *)((char *) profile + 0x40))->Adjust(-1);
        else if (PadWord(input, 0x1c) && ((CAwardCounter *)((char *) profile + 0x40))->m_value < 0xFFFFFFFF)
            ((CAwardCounter *)((char *) profile + 0x40))->Adjust(1);
        BuildItems();
        break;
    case 5 :
        if (left && *(unsigned *)((char *) profile + 0x44) > 0)
            ((CAwardCounter *)((char *) profile + 0x44))->Adjust(-1);
        else if (PadWord(input, 0x1c) && ((CAwardCounter *)((char *) profile + 0x44))->m_value < 0xFFFFFFFF)
            ((CAwardCounter *)((char *) profile + 0x44))->Adjust(1);
        BuildItems();
        break;
    case 6 :
        if (left && m_08 > 0)
            m_08--;
        else if (PadWord(input, 0x1c) && m_08 < 19)
            m_08++;
        BuildItems();
        break;
    case 7 :
        if (left && m_0C > 0)
            m_0C--;
        else if (PadWord(input, 0x1c) && m_0C < 19)
            m_0C++;
        BuildItems();
        break;
    case 8 :
        if (left && g_dnasError > 0)
            --g_dnasError;
        else if (PadWord(input, 0x1c) && g_dnasError < 1000)
            g_dnasError++;
        BuildItems();
        break;
    }
}

extern const int g_modeTextIds3[];      // 0x0039FB60 text id per mode
extern const int g_goalTextIds[];       // 0x0039EA18 text id per goal

static __forceinline void Fill(CMenuItem *m, unsigned short *t)
{
    m->enabled = false;
    m->highlight = false;
    m->text = t;
}

// FUNCTION: 0x0007b320 ?BuildItems@C_vt_003ABFBC@@QAEXXZ
// Fills the debug menu's text lines (two profile counters, the mode and goal descriptions with
// their locked/unlocked tag, the DNAS error) and copies the nine texts into the menu items.
void C_vt_003ABFBC::BuildItems()
{
    char text[0x40];
    SProfileRecord *profile = g_profile;
    unsigned bonusPoints = *(unsigned *)((char *)profile + 0x40);
    unsigned cash = *(unsigned *)((char *)profile + 0x44);
    _snprintf(text, 0x40, "BPs : %u", bonusPoints);
    Utf8ToUnicode(text, m_texts[4], 0x40);
    _snprintf(text, 0x40, "C$s: %u", cash);
    Utf8ToUnicode(text, m_texts[5], 0x40);
    _snprintf(text, 0x36, "[%s] ", g_calculatedData.m_targetMet[m_08] ? "UL" : "L");
    Utf8ToUnicode(text, m_texts[6], 0xA);
    WStrNCat(m_texts[6], 0x36, g_textBank->strings[g_modeTextIds3[m_08]]);
    _snprintf(text, 0x36, "[%s] ", profile->goalDone[m_0C] ? "UL" : "L");
    Utf8ToUnicode(text, m_texts[7], 0xA);
    WStrNCat(m_texts[7], 0x36, g_textBank->strings[g_goalTextIds[m_0C]]);
    _snprintf(text, 0x40, "DNAS err : %u", g_dnasError);
    Utf8ToUnicode(text, m_texts[8], 0x40);
    for (int i = 0; i < 9; i++) {
        CMenuItem *item = &m_menu[i];
        item->text = m_texts[i];
        item->enabled = false;
        item->highlight = false;
    }
}

extern const int g_goalTypes[20];       // 0x0039FBB0 profile counter picked by each goal
extern const int g_goalTargets[20];     // 0x0039FC00

// FUNCTION: 0x0007b4d0 ?RaiseGoalCounter@@YAXH@Z
// Debug unlock of one goal: raises the profile counter the goal tests to at least its target
// (unless the saved goal flag is already set), re-applies the profile and refreshes the copy.
#pragma inline_depth(0)             // the game calls Max (0x11510) out of line here
void RaiseGoalCounter(int goal)
{
    SProfileRecord *rec = g_profile;
    if (g_calculatedData.m_targetMet[goal])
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
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
extern const int g_goalTextIds[20] = {                   // 0x0039EA18
    1688, 1690, 1692, 1694, 1696, 1698, 1700, 1702, 1704, 1706, 1708, 1710, 1712, 1714, 1716, 1718, 1720, 1722, 1724,
    1726,
};
unsigned g_dnasError;                                    // 0x004A1D88
// ==== end of data ====
