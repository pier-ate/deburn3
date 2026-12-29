// The debug menu titled "CHEATS" (CB3InGameCheatPage, g_screenMgr+0xC0) and its four kinds of entry: a function, a number, a
// time and a yes/no switch. No code is known that opens it: its state (kMenuStateInGameCheat) is only in the table of states.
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

// The file's own constants, in the game's order: the title further down.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants202(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include <float.h>
#include "core/rdataconst.h"
#include <stdio.h>
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "game/racers.h"
#include "game/gamemodes.h"             // OFFLINETYPE_
#include "cg1/unicode.h"
#include "track/series.h"
#include "fx/fxtypes.h"
#include "gamemodes/onlinemodeglobals.h"
#include "audio/sfxplayer.h"
#include "frontend/fecommon.h"

enum { MENU_LEFT = 0, MENU_RIGHT = 1, MENU_UP = 2, MENU_DOWN = 3, MENU_ACCEPT = 4 };

// The debug switches the menu writes; nothing else reads them.
extern bool g_showRacePosition;       // 0x004A1D47
extern bool g_showLtMessages;       // 0x004A1D48
extern bool g_showLtCrash;       // 0x004A1D49
#define g_roadRageLogic IN_OBJECT(g_game, 0x2da88, CB3StageLogic *)  // 0x004D4C28 the rules of the offline Road Rage
#define g_roadRageCanEnd IN_OBJECT(g_game, 0x2dad4, bool *)  // 0x004D4C74 (its +0x4C)
#define g_localFinishReason IN_OBJECT(g_world, 0x12c8a8, int *)  // 0x0073B2A8 (non-zero: the player's race is over, no FORCE COMPLETION)

// The event descriptors g_seriesTable points at (only the type is read here).
struct CFeEventDef
{
    char pad00[0x14];
    int  type;                          // +0x14 OFFLINETYPE_
};

extern void ForceCompletion(int screen);        // 0x00076FD0 (the action entry's handler)

// CB3BackgroundComponent::Open (mode 7), written out. The two layers must be read from g_widgetMgr.m_background, not
// through `fader`.
static __forceinline void FeFaderOpen7()
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_frontEndShared.m_loading;
    fader.m_0B = false;
    fader.m_68 = false;
    fader.m_active = true;
    fader.m_style = CB3BackgroundComponent::STYLE_NOTHING;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
}

// Fill in one menu entry each. Activate must use these helpers, and the order of the stores must stay.
static __forceinline void SetFuncItem(CB3CheatFunctionItem &item, const char *name, void (*func)(int), int arg)
{
    item.m_name = name;
    item.m_func = func;
    item.m_arg = arg;
}

static __forceinline void SetIntItem(CB3CheatIntItem &item, const char *name, int value, int min, int max, int step)
{
    item.m_name = name;
    item.m_value = value;
    item.m_min = min;
    item.m_max = max;
    item.m_step = step;
}

static __forceinline void SetTimeItem(CB3CheatTimeItem &item, const char *name, float value, float min, float max, float step)
{
    item.m_name = name;
    item.m_value = value;
    item.m_min = min;
    item.m_max = max;
    item.m_step = step;
}

static __forceinline void SetBoolItem(CB3CheatBoolItem &item, const char *name, bool value)
{
    item.m_name = name;
    item.m_value = value;
}

// `count` must be an int.
static __forceinline void InitList(CFeListPos &list, int count)
{
    list.pos = 0;
    list.count = count;
}

extern const wchar_t kCheatsTitle[] = L"CHEATS";    // 0x0038F9D8

// FUNCTION: 0x000769f0
// Becomes the current screen, fills in the entries'
// names and limits, lays the list out and opens the plain backdrop.
bool CB3InGameCheatPage::Activate()
{
    SetCurrentScreen(this);

    SetFuncItem(m_forceCompletion, "FORCE COMPLETION", ForceCompletion, (int)this);
    SetIntItem(m_finPosition, "FIN. POSITION", 1, 1, g_raceState.numRacers, 1);
    SetIntItem(m_finScore, "FIN. SCORE", 0, 0, 0x7FFFFFFF, 100);
    SetIntItem(m_finCash, "FIN. CASH", 0, 0, 0x7FFFFFFF, 1000);
    SetIntItem(m_finTakedowns, "FIN. TAKEDOWNS", 0, 0, 0x7FFFFFFF, 1);
    SetTimeItem(m_finTime, "FIN. TIME", 60.0f, 0.0f, 3600.0f, 1.0f);
    SetBoolItem(m_roadRageInvincible, "R.RAGE INVINCIBLE", !g_roadRageCanEnd);
    SetBoolItem(m_showPosition, "SHOW POSITION", g_showRacePosition);
    SetBoolItem(m_ltMessages, "LT. MESSAGES", g_showLtMessages);
    SetBoolItem(m_ltCrash, "LT. CRASH", g_showLtCrash);

    m_numShown = 0;
    BuildList();
    for (int i = 0; i < m_numShown; i++) {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 32;
        m_texts[i] = text;
        text[0] = 0;
    }
    InitList(m_list, m_numShown);
    RefreshTexts();

    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_menu, false, krScreenWidth, false);
    g_widgetMgr.m_heading.SetText(HEADING_PLAIN, kCheatsTitle);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_ALL);
    g_widgetMgr.m_promptBar.Refresh();

    FeFaderOpen7();
    return true;
}

// FUNCTION: 0x00076c90
// While idle: back applies the settings and leaves; up/down move; accept/left/right go to the
// highlighted entry (activate/decrease/increase) and refresh the texts.
void CB3InGameCheatPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;

    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[0]];
    if (g_game.input.MenuBack(0)) {
        Apply();
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        PlayFeStartSound();
    } else if (pad->menu.rep[MENU_UP].pressed && m_list.pos != 0) {
        m_list.pos--;
    } else if (pad->menu.rep[MENU_DOWN].pressed && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
    } else if (!m_menu[m_list.pos].disabled) {
        if (pad->menu.rep[MENU_ACCEPT].pressed) {
            m_shown[m_list.pos]->Activate();
            RefreshTexts();
        } else if (pad->menu.rep[MENU_LEFT].pressed) {
            m_shown[m_list.pos]->Decrease();
            RefreshTexts();
        } else if (pad->menu.rep[MENU_RIGHT].pressed) {
            m_shown[m_list.pos]->Increase();
            RefreshTexts();
        }
    }
}

// FUNCTION: 0x00076e10
void CB3InGameCheatPage::AddItem(CCheatItem *item)
{
    if (m_numShown < 9)
        m_shown[m_numShown++] = item;
}

// FUNCTION: 0x00076e30
void CB3InGameCheatPage::RefreshTexts()
{
    for (int i = 0; i < m_numShown; i++) {
        m_shown[i]->FormatText((int)m_texts[i]);
        CMenuItem *item = &m_menu[i];
        item->text = m_texts[i];
        item->disabled = false;
        item->isNew = false;
    }
}

// FUNCTION: 0x00076e80
// Picks the entries that apply to the current mode.
void CB3InGameCheatPage::BuildList()
{
    if (g_game.current) {
        if (g_game.current->owner == (CChallenge *)&g_game.series) {
            // AddItem must be written out here and at the four places below, and called at the others.
            if (!g_localFinishReason && m_numShown < 9)
                m_shown[m_numShown++] = &m_forceCompletion;
            switch (((CFeEventDef *)g_seriesTable[g_game.series.stage])->type) {
            case OFFLINETYPE_RACE:
            case OFFLINETYPE_ELIMINATOR:
                AddItem(&m_finTime);
                AddItem(&m_finPosition);
                AddItem(&m_finScore);
                AddItem(&m_finTakedowns);
                break;
            case OFFLINETYPE_ROAD_RAGE:
                AddItem(&m_finTakedowns);
                AddItem(&m_finScore);
                break;
            case OFFLINETYPE_BURNING_LAP:
                AddItem(&m_finTime);
                AddItem(&m_finScore);
                break;
            case OFFLINETYPE_CRASH:
                AddItem(&m_finCash);
                break;
            }
        }
        if (g_game.current && g_game.current->mode == &g_roadRageLogic && m_numShown < 9)
            m_shown[m_numShown++] = &m_roadRageInvincible;
    }
    if (m_numShown < 9)
        m_shown[m_numShown++] = &m_showPosition;
    if (m_numShown < 9)
        m_shown[m_numShown++] = &m_ltCrash;
    if (m_numShown < 9)
        m_shown[m_numShown++] = &m_ltMessages;
}

// The local racer's running score.
#define RACER0 g_raceState.racerPool[0].progress

// FUNCTION: 0x00076fd0
// "FORCE COMPLETION": copies the entered results (time, score, takedowns, position,
// cash) into the local racer's result block, according to the event type, and ends the race. The position goes into the first
// word of g_localFinishedScore, the finishing place. `screen` is the menu, as an address.
// The case of Road Rage must read the racer's fields again at every use, without locals.
void ForceCompletion(int screen)
{
    CB3InGameCheatPage *menu = (CB3InGameCheatPage *)screen;
    switch (((CFeEventDef *)g_seriesTable[g_game.series.stage])->type) {
    case OFFLINETYPE_RACE:
        RACER0.bestLapTime = menu->m_finTime.m_value;
        RACER0.points = menu->m_finScore.m_value;
        RACER0.takedowns = menu->m_finTakedowns.m_value;
        g_raceState.racerPool[0].Retire(FINISH_FINISHED);
        *(short *)&g_localFinishedScore = (short)menu->m_finPosition.m_value;
        break;
    case OFFLINETYPE_ELIMINATOR:
        RACER0.bestLapTime = menu->m_finTime.m_value;
        RACER0.points = menu->m_finScore.m_value;
        RACER0.takedowns = menu->m_finTakedowns.m_value;
        if (menu->m_finPosition.m_value == 1)
            g_raceState.racerPool[0].Retire(FINISH_WON);
        else
            g_raceState.racerPool[0].Retire(FINISH_OUT);
        *(short *)&g_localFinishedScore = (short)menu->m_finPosition.m_value;
        break;
    // Types 2 and 5 copy nothing (the game's table is at 0x771B0).
    case OFFLINETYPE_ROAD_RAGE: {
        // The best medal whose number of takedowns is reached.
        RACER0.points = menu->m_finScore.m_value;
        RACER0.takedowns = menu->m_finTakedowns.m_value;
        RACER0.takedowns = menu->m_finTakedowns.m_value;    // twice in the game
        if (RACER0.takedownTargets) {
            int medal = 3;
            do {
                if (RACER0.takedowns >= RACER0.takedownTargets[--medal] &&
                    (medal > RACER0.takedownMedal || RACER0.takedownMedal == MEDAL_NONE)) {
                    RACER0.takedownMedal = medal;
                    break;
                }
            } while (medal != 0);
        }
        if (RACER0.takedownMedal == MEDAL_NONE)
            g_raceState.racerPool[0].Retire(RACER0.takedownMedal);      // MEDAL_NONE is FINISH_LOST as well
        else
            g_raceState.racerPool[0].Retire(FINISH_WON);
        break;
    }
    case OFFLINETYPE_BURNING_LAP: {
        // The best medal whose time is reached.
        RACER0.points = menu->m_finScore.m_value;
        float time = menu->m_finTime.m_value;
        const float *thresholds = RACER0.lapTimeTargets;
        RACER0.bestLapTime = time;
        RACER0.time = menu->m_finTime.m_value;
        if (thresholds) {
            int medalSoFar = RACER0.lapTimeMedal;
            int medal = 3;
            do {
                if (thresholds[--medal] >= time && (medal > medalSoFar || medalSoFar == MEDAL_NONE)) {
                    RACER0.lapTimeMedal = medal;
                    break;
                }
            } while (medal != 0);
        }
        g_raceState.racerPool[0].Retire(FINISH_FINISHED);
        break;
    }
    case OFFLINETYPE_CRASH:
        g_crashScore.m_override = menu->m_finCash.m_value;
        g_raceState.racerPool[0].Retire(FINISH_CRASHED);
        break;
    }
    // Leave the menu.
    g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
    if (!g_sfx.m_selectStarted) {
        g_sfx.m_selectStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x000771d0
void CB3InGameCheatPage::Apply()
{
    if (g_game.current && g_game.current->mode == &g_roadRageLogic)
        g_roadRageCanEnd = !m_roadRageInvincible.m_value;
    g_showRacePosition = m_showPosition.m_value;
    g_showLtMessages = m_ltMessages.m_value;
    g_showLtCrash = m_ltCrash.m_value;
}

// FUNCTION: 0x00077220
void CB3CheatIntItem::Decrease()
{
    m_value -= m_step;
    if (m_value < m_min)
        m_value = m_min;
}

// FUNCTION: 0x00077240
void CB3CheatIntItem::Increase()
{
    m_value += m_step;
    if (m_value > m_max)
        m_value = m_max;
}

// FUNCTION: 0x00077260
void CB3CheatIntItem::FormatText(int arg)
{
    char text[32];
    _snprintf(text, sizeof(text), "%s: %d", m_name, m_value);
    Utf8ToUnicode(text, (UTF16 *)arg, sizeof(text));
}

// FUNCTION: 0x000772a0
void CB3CheatBoolItem::Decrease()
{
    m_value = false;
}

// FUNCTION: 0x000772b0
void CB3CheatBoolItem::Increase()
{
    m_value = true;
}

// FUNCTION: 0x000772c0
void CB3CheatBoolItem::FormatText(int arg)
{
    char text[32];
    _snprintf(text, sizeof(text), "%s: %s", m_name, m_value ? "YES" : "NO");
    Utf8ToUnicode(text, (UTF16 *)arg, sizeof(text));
}

// FUNCTION: 0x00077300
void CB3CheatTimeItem::Decrease()
{
    m_value -= m_step;
    if (m_value < m_min)
        m_value = m_min;
}

// FUNCTION: 0x00077320
void CB3CheatTimeItem::Increase()
{
    m_value += m_step;
    if (m_value > m_max)
        m_value = m_max;
}

// FUNCTION: 0x00077340
void CB3CheatTimeItem::FormatText(int arg)
{
    char text[32];
    int minutes, seconds, hundredths;
    if (m_value == FLT_MAX) {
        minutes = 0;
        seconds = 0;
        hundredths = 0;
    } else {
        minutes = (int)(m_value * (1.0f / 60.0f));
        float rest = m_value;
        rest -= (int)(rest / 60.0f) * 60.0f;
        seconds = (int)rest;
        hundredths = (int)((rest - seconds) * kHundred) % 100;
    }
    _snprintf(text, sizeof(text), "%s: %02d:%02d:%02d", m_name, minutes, seconds, hundredths);
    Utf8ToUnicode(text, (UTF16 *)arg, sizeof(text));
}

// FUNCTION: 0x000773f0
void CB3CheatFunctionItem::Activate()
{
    m_func(m_arg);
}

// FUNCTION: 0x00077400
void CB3CheatFunctionItem::FormatText(int arg)
{
    char text[32];
    _snprintf(text, sizeof(text), "%s", m_name);
    Utf8ToUnicode(text, (UTF16 *)arg, sizeof(text));
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
bool g_showRacePosition = false;                       // 0x004A1D47
bool g_showLtMessages = false;                       // 0x004A1D48
bool g_showLtCrash = false;                       // 0x004A1D49
// ==== end of data ====
