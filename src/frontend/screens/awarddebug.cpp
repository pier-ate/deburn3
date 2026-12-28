// A debug menu left in the game (CB3MyBurnoutDevelopmentPage): unlocks or locks everything, shows all awards, and changes the
// points, the crash damage, single takedown targets and signature takedowns of the profile.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants211(float r) { return r * krPopupWidth; }
#include "frontend/flowviews.h"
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
#include "frontend/online/lobbypage.h"
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "profile/calculateddata.h"


// FUNCTION: 0x0007adf0 ?Activate@CB3MyBurnoutDevelopmentPage@@
// Opens the debug unlock menu: makes it the current screen, allocates the nine item texts,
// fills in the four choice labels, builds the item list and sets up the list widget.
bool CB3MyBurnoutDevelopmentPage::Activate()
{
    SetCurrentScreen(this);
    CFeListPos *list = &m_list;
    list->pos = m_startPos;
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
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, m_menu, false, krMenuTotalWidth, false);
    g_widgetMgr.m_heading.SetText(14, g_textBank->strings[TEXT_DRIVER_DETAILS]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}
extern unsigned g_dnasError;            // 0x004A1D88 (next to g_netClock)

extern bool g_showAllAwards;                // 0x004A1D44 (the HUD flag next to g_hudMaxPools)
void UnlockEverything(SProfileRecord *record);     // 0x0001BFD0: unlock everything
void LockEverything(SProfileRecord *record);     // 0x0001C1D0: fresh profile
void RaiseGoalCounter(int goal);

// The same as FeStartScreenForward (0x63A80) and FeStartScreenBack (0x63B00), but expanded here: leave the screen with
// a result, and play the start or back sound once.
static __forceinline void StartForward(int result, bool flag)
{
    float restart = g_feFadeDuration;
    g_feFade.m_result = result;
    g_feFade.m_startFlag = flag;
    g_feFade.m_timer = restart;
    g_feFade.m_phase = CFeFade::PHASE_FORWARD;
    if (result < 3)
        g_feFade.m_pad = g_game.input.acceptPad;
    if (!g_sfx.m_started) {
        g_sfx.m_started = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
    }
}

static __forceinline void StartBack(int result, bool flag)
{
    float restart = g_feFadeDuration;
    g_feFade.m_result = result;
    g_feFade.m_startFlag = flag;
    g_feFade.m_timer = restart;
    g_feFade.m_phase = CFeFade::PHASE_BACK;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x0007af50 ?Update@CB3MyBurnoutDevelopmentPage@@UAEXXZ
// Per-frame input of the debug unlock menu: accept runs the chosen row, back leaves, up/down move the cursor and
// left/right change the row's value. The rows: unlock all, lock all, show all awards of a race, show all awards of a
// crash event, Burnout points, crash damage, a takedown target (accept raises its count to the target), a signature
// takedown (accept turns it on or off), the DNAS error.
void CB3MyBurnoutDevelopmentPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN) {
        return;
    }
    CPad *input = (g_onlinePlayers + g_onlineActivePlayer);
    if (input->menu.rep[kMenuAccept].pressed) {
        m_startPos = m_list.pos;
        switch (m_list.pos) {
        case 0 :
            UnlockEverything(g_profile);
            StartForward(2, false);
            break;
        case 1 :
            LockEverything(g_profile);
            StartForward(2, false);
            break;
        case 2 :
            g_showAllAwards = true;
            StartForward(2, false);
            break;
        case 3 :
            g_showAllAwards = true;
            StartForward(2, false);
            break;
        case 6 :
            RaiseGoalCounter(m_target);
            BuildItems();
            break;
        case 7 :
            {
                SProfileRecord *profile = g_profile;    // must stay
                profile->goalDone[m_goal] = !profile->goalDone[m_goal];
                BuildItems();
                break;
            }
        }
        return;
    }
    if (input->menu.rep[kMenuBack].pressed) {
        StartBack(3, false);
        return;
    }
    if (input->menu.rep[kMenuUp].pressed) {
        if (m_list.pos) {
            m_list.pos -= 1;
            return;
        }
    }
    if (input->menu.rep[kMenuDown].pressed) {
        if (m_list.Next()) {
            return;
        }
    }
    unsigned short left = input->menu.rep[kMenuLeft].pressed;
    if (!left) {
        if (!input->menu.rep[kMenuRight].pressed) {
            return;
        }
    }
    SProfileRecord *profile = g_profile;
    switch (m_list.pos) {
    case 4 :
        if (left && *(unsigned *)&profile->burnoutPoints > 0)
            ((CAwardCounter *)&profile->burnoutPoints)->Adjust(-1);
        else if (input->menu.rep[kMenuRight].pressed && ((CAwardCounter *)&profile->burnoutPoints)->m_value < 0xFFFFFFFF)
            ((CAwardCounter *)&profile->burnoutPoints)->Adjust(1);
        BuildItems();
        break;
    case 5 :
        if (left && *(unsigned *)&profile->crashDamage > 0)
            ((CAwardCounter *)&profile->crashDamage)->Adjust(-1);
        else if (input->menu.rep[kMenuRight].pressed && ((CAwardCounter *)&profile->crashDamage)->m_value < 0xFFFFFFFF)
            ((CAwardCounter *)&profile->crashDamage)->Adjust(1);
        BuildItems();
        break;
    case 6 :
        if (left && m_target > 0)
            m_target--;
        else if (input->menu.rep[kMenuRight].pressed && m_target < 19)
            m_target++;
        BuildItems();
        break;
    case 7 :
        if (left && m_goal > 0)
            m_goal--;
        else if (input->menu.rep[kMenuRight].pressed && m_goal < 19)
            m_goal++;
        BuildItems();
        break;
    case 8 :
        if (left && g_dnasError > 0)
            --g_dnasError;
        else if (input->menu.rep[kMenuRight].pressed && g_dnasError < 1000)
            g_dnasError++;
        BuildItems();
        break;
    }
}

extern const int g_modeTextIds3[];      // 0x0039FB60 text id per takedown target
extern const int g_signatureShortTextIds[];       // 0x0039EA18 text id per signature takedown

static __forceinline void Fill(CMenuItem *m, unsigned short *t)
{
    m->disabled = false;
    m->isNew = false;
    m->text = t;
}

// FUNCTION: 0x0007b320 ?BuildItems@CB3MyBurnoutDevelopmentPage@@QAEXXZ
// Fills the debug menu's text lines (two profile counters, the takedown target and signature takedown with "UL" for won or
// "L", the DNAS error) and copies the nine texts into the menu items.
void CB3MyBurnoutDevelopmentPage::BuildItems()
{
    char text[0x40];
    SProfileRecord *profile = g_profile;
    unsigned bonusPoints = profile->burnoutPoints;
    unsigned cash = profile->crashDamage;
    _snprintf(text, 0x40, "BPs : %u", bonusPoints);
    Utf8ToUnicode(text, m_texts[4], 0x40);
    _snprintf(text, 0x40, "C$s: %u", cash);
    Utf8ToUnicode(text, m_texts[5], 0x40);
    _snprintf(text, 0x36, "[%s] ", g_calculatedData.m_targetMet[m_target] ? "UL" : "L");
    Utf8ToUnicode(text, m_texts[6], 0xA);
    WStrNCat(m_texts[6], 0x36, g_textBank->strings[g_modeTextIds3[m_target]]);
    _snprintf(text, 0x36, "[%s] ", profile->goalDone[m_goal] ? "UL" : "L");
    Utf8ToUnicode(text, m_texts[7], 0xA);
    WStrNCat(m_texts[7], 0x36, g_textBank->strings[g_signatureShortTextIds[m_goal]]);
    _snprintf(text, 0x40, "DNAS err : %u", g_dnasError);
    Utf8ToUnicode(text, m_texts[8], 0x40);
    for (int i = 0; i < 9; i++) {
        CMenuItem *item = &m_menu[i];
        item->text = m_texts[i];
        item->disabled = false;
        item->isNew = false;
    }
}

extern const int g_goalTypes[20];       // 0x0039FBB0 profile counter picked by each goal
extern const int g_goalTargets[20];     // 0x0039FC00

// FUNCTION: 0x0007b4d0 ?RaiseGoalCounter@@YAXH@Z
// Debug unlock of one takedown target: raises the profile counter it tests to at least the target
// (unless it is met already), re-applies the profile and refreshes the copy.
#pragma inline_depth(0)             // must stay: Max (0x11510) is a call here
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
    case 14: rec->takedownsPerClass[0] = Max(rec->takedownsPerClass[0], target); break;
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
