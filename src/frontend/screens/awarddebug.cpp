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
    list->count = NUM_ROWS;
    int item = 0;
    do {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 64;
        m_texts[item] = text;
        item++;
    } while (item < NUM_ROWS);
    Utf8ToUnicode("Unlock All", m_texts[ROW_UNLOCK_ALL], 0x40);
    Utf8ToUnicode("Lock All", m_texts[ROW_LOCK_ALL], 0x40);
    Utf8ToUnicode("Show All Race Awards", m_texts[ROW_RACE_AWARDS], 0x40);
    Utf8ToUnicode("Show All Crash Awards", m_texts[ROW_CRASH_AWARDS], 0x40);
    BuildItems();
    m_10 = -1;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, m_menu, false, krMenuTotalWidth, false);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_DRIVER_DETAILS]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}
extern unsigned g_dnasError;            // 0x004A1D88 (next to g_netClock)

extern bool g_showAllAwards;                // 0x004A1D44: the award screens after an event show everything there is
void UnlockEverything(SProfileRecord *record);     // 0x0001BFD0: unlock everything
void LockEverything(SProfileRecord *record);     // 0x0001C1D0: fresh profile
void RaiseGoalCounter(int goal);

// The same as FeStartScreenForward (0x63A80) and FeStartScreenBack (0x63B00), but expanded here: leave the screen with
// a result, and play the start or back sound once.
static __forceinline void StartForward(int result, bool flag)
{
    float restart = g_feFadeDuration;
    g_frontEndShared.m_result = result;
    g_frontEndShared.m_startFlag = flag;
    g_frontEndShared.m_timer = restart;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    if (result < CFrontEndShared::RESULT_BACK)
        g_frontEndShared.m_pad = g_game.input.acceptPad;
    if (!g_sfx.m_selectStarted) {
        g_sfx.m_selectStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
    }
}

static __forceinline void StartBack(int result, bool flag)
{
    float restart = g_feFadeDuration;
    g_frontEndShared.m_result = result;
    g_frontEndShared.m_startFlag = flag;
    g_frontEndShared.m_timer = restart;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x0007af50 ?Update@CB3MyBurnoutDevelopmentPage@@UAEXXZ
// Per-frame input of the debug unlock menu: accept runs the chosen row, back leaves, up/down move the cursor and
// left/right change the row's value. On a takedown target accept raises its count to the target, on a signature
// takedown it turns it on or off.
void CB3MyBurnoutDevelopmentPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN) {
        return;
    }
    CPad *input = (g_pads + g_padOfPlayer1);
    // A runs the row.
    if (input->menu.rep[kMenuAccept].pressed) {
        m_startPos = m_list.pos;
        switch (m_list.pos) {
        case ROW_UNLOCK_ALL :
            UnlockEverything(g_profile);
            StartForward(CFrontEndShared::RESULT_DONE_2, false);
            break;
        case ROW_LOCK_ALL :
            LockEverything(g_profile);
            StartForward(CFrontEndShared::RESULT_DONE_2, false);
            break;
        case ROW_RACE_AWARDS :
            g_showAllAwards = true;
            StartForward(CFrontEndShared::RESULT_DONE_2, false);
            break;
        case ROW_CRASH_AWARDS :
            g_showAllAwards = true;
            StartForward(CFrontEndShared::RESULT_DONE_2, false);
            break;
        case ROW_TAKEDOWN_TARGET :
            RaiseGoalCounter(m_target);
            BuildItems();
            break;
        case ROW_SIGNATURE :
            {
                SProfileRecord *profile = g_profile;    // must stay
                profile->signatureDone[m_signature] = !profile->signatureDone[m_signature];
                BuildItems();
                break;
            }
        }
        return;
    }
    if (input->menu.rep[kMenuBack].pressed) {
        StartBack(CFrontEndShared::RESULT_BACK, false);
        return;
    }
    // Up and down move the cursor.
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
    // Left and right change the value of the row.
    unsigned short left = input->menu.rep[kMenuLeft].pressed;
    if (!left) {
        if (!input->menu.rep[kMenuRight].pressed) {
            return;
        }
    }
    SProfileRecord *profile = g_profile;
    switch (m_list.pos) {
    case ROW_BURNOUT_POINTS :
        if (left && *(unsigned *)&profile->burnoutPoints > 0)
            ((CAwardCounter *)&profile->burnoutPoints)->Adjust(-1);
        else if (input->menu.rep[kMenuRight].pressed && ((CAwardCounter *)&profile->burnoutPoints)->m_value < 0xFFFFFFFF)
            ((CAwardCounter *)&profile->burnoutPoints)->Adjust(1);
        BuildItems();
        break;
    case ROW_CRASH_DAMAGE :
        if (left && *(unsigned *)&profile->crashDamage > 0)
            ((CAwardCounter *)&profile->crashDamage)->Adjust(-1);
        else if (input->menu.rep[kMenuRight].pressed && ((CAwardCounter *)&profile->crashDamage)->m_value < 0xFFFFFFFF)
            ((CAwardCounter *)&profile->crashDamage)->Adjust(1);
        BuildItems();
        break;
    case ROW_TAKEDOWN_TARGET :
        if (left && m_target > 0)
            m_target--;
        else if (input->menu.rep[kMenuRight].pressed && m_target < 19)
            m_target++;
        BuildItems();
        break;
    case ROW_SIGNATURE :
        if (left && m_signature > 0)
            m_signature--;
        else if (input->menu.rep[kMenuRight].pressed && m_signature < 19)
            m_signature++;
        BuildItems();
        break;
    case ROW_DNAS_ERROR :
        if (left && g_dnasError > 0)
            --g_dnasError;
        else if (input->menu.rep[kMenuRight].pressed && g_dnasError < 1000)
            g_dnasError++;
        BuildItems();
        break;
    }
}

extern const int g_takedownTargetTextIds[];      // 0x0039FB60 text id per takedown target
extern const int g_signatureShortTextIds[];       // 0x0039EA18 text id per signature takedown

static __forceinline void Fill(CMenuItem *item, unsigned short *text)
{
    item->disabled = false;
    item->isNew = false;
    item->text = text;
}

// FUNCTION: 0x0007b320 ?BuildItems@CB3MyBurnoutDevelopmentPage@@QAEXXZ
// Fills the debug menu's text lines (two profile counters, the takedown target and signature takedown with "UL" for won or
// "L", the DNAS error) and copies the nine texts into the menu items.
void CB3MyBurnoutDevelopmentPage::BuildItems()
{
    char text[0x40];
    SProfileRecord *profile = g_profile;
    unsigned burnoutPoints = profile->burnoutPoints;
    unsigned crashDamage = profile->crashDamage;
    _snprintf(text, 0x40, "BPs : %u", burnoutPoints);
    Utf8ToUnicode(text, m_texts[ROW_BURNOUT_POINTS], 0x40);
    _snprintf(text, 0x40, "C$s: %u", crashDamage);
    Utf8ToUnicode(text, m_texts[ROW_CRASH_DAMAGE], 0x40);
    _snprintf(text, 0x36, "[%s] ", g_calculatedData.m_targetMet[m_target] ? "UL" : "L");
    Utf8ToUnicode(text, m_texts[ROW_TAKEDOWN_TARGET], 0xA);
    WStrNCat(m_texts[ROW_TAKEDOWN_TARGET], 0x36, g_textBank->strings[g_takedownTargetTextIds[m_target]]);
    _snprintf(text, 0x36, "[%s] ", profile->signatureDone[m_signature] ? "UL" : "L");
    Utf8ToUnicode(text, m_texts[ROW_SIGNATURE], 0xA);
    WStrNCat(m_texts[ROW_SIGNATURE], 0x36, g_textBank->strings[g_signatureShortTextIds[m_signature]]);
    _snprintf(text, 0x40, "DNAS err : %u", g_dnasError);
    Utf8ToUnicode(text, m_texts[ROW_DNAS_ERROR], 0x40);
    for (int i = 0; i < NUM_ROWS; i++) {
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
    case GOALTYPE_WALL:       rec->goalCounts[TDCOUNT_WALL]       = Max(rec->goalCounts[TDCOUNT_WALL], target);       break;
    case GOALTYPE_CAR:        rec->goalCounts[TDCOUNT_CAR]        = Max(rec->goalCounts[TDCOUNT_CAR], target);        break;
    case GOALTYPE_BUS:        rec->goalCounts[TDCOUNT_BUS]        = Max(rec->goalCounts[TDCOUNT_BUS], target);        break;
    case GOALTYPE_BIG_RIG:    rec->goalCounts[TDCOUNT_BIG_RIG]    = Max(rec->goalCounts[TDCOUNT_BIG_RIG], target);    break;
    case GOALTYPE_TRAILER:    rec->goalCounts[TDCOUNT_TRAILER]    = Max(rec->goalCounts[TDCOUNT_TRAILER], target);    break;
    case GOALTYPE_TRAM:       rec->goalCounts[TDCOUNT_TRAM]       = Max(rec->goalCounts[TDCOUNT_TRAM], target);       break;
    case GOALTYPE_RACE:       rec->goalCounts[TDCOUNT_RACE]       = Max(rec->goalCounts[TDCOUNT_RACE], target);       break;
    case GOALTYPE_ROAD_RAGE:  rec->goalCounts[TDCOUNT_ROAD_RAGE]  = Max(rec->goalCounts[TDCOUNT_ROAD_RAGE], target);  break;
    case GOALTYPE_DOUBLE:     rec->goalCounts[TDCOUNT_DOUBLE]     = Max(rec->goalCounts[TDCOUNT_DOUBLE], target);     break;
    case GOALTYPE_TRIPLE:     rec->goalCounts[TDCOUNT_TRIPLE]     = Max(rec->goalCounts[TDCOUNT_TRIPLE], target);     break;
    case GOALTYPE_AFTERTOUCH: rec->goalCounts[TDCOUNT_AFTERTOUCH] = Max(rec->goalCounts[TDCOUNT_AFTERTOUCH], target); break;
    case GOALTYPE_RAMPAGE:    rec->goalCounts[TDCOUNT_RAMPAGE]    = Max(rec->goalCounts[TDCOUNT_RAMPAGE], target);    break;
    case GOALTYPE_REVENGE:    rec->goalCounts[TDCOUNT_REVENGE]    = Max(rec->goalCounts[TDCOUNT_REVENGE], target);    break;
    case GOALTYPE_PSYCHE_OUT: rec->goalCounts[TDCOUNT_PSYCHE_OUT] = Max(rec->goalCounts[TDCOUNT_PSYCHE_OUT], target); break;
    case GOALTYPE_TOTAL:      rec->takedownsPerClass[0] = Max(rec->takedownsPerClass[0], target); break;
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
