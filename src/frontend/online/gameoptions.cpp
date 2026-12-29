// The online game's options screen: race type, region, track (or crash event), laps (or rounds) and the allowed car
// classes. A player who makes a game sets it up here, and its owner can change it from the lobby. The words chosen for the two
// cases (m_acceptText, "CREATE" and "CONFIRM") are never shown: the prompt for A is "Continue" in both.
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
#include "frontend/online/gameoptions.h"
#include "frontend/online/lobbypage.h"  // SLobbyGameInfo
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "game/savegame.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "assets/progressiondata.h"
#include "frontend/barsprites.h"
#include "frontend/online/terms.h"
#include "frontend/online/lobbyflow.h"
#include "frontend/online/boardinput.h"
#include "camera/tracktables.h"
#include "frontend/textpanel.h"
#include "assets/trackregion.h"         // TrackIdRegion
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
extern const int g_raceTypeTextIds[5] = { TEXT_MODE_SINGLE_RACE, TEXT_MODE_ROAD_RAGE, TEXT_MODE_TEAM_CRUSH, TEXT_MODE_DOUBLE_IMPACT, TEXT_MODE_PARTY_CRASH }; // 0x00393758
extern const int g_categoryTextIds[9] = { TEXT_SERIES_NONE, TEXT_SERIES_SAME_AS_HOST, TEXT_COMPACT, TEXT_MUSCLE, TEXT_COUPE, TEXT_SPORT, TEXT_SUPER, TEXT_RACE_SPECIAL, TEXT_HEAVYWEIGHT }; // 0x0039376C
const float krHelpTextHeight = 26.0f;

const CVec2 kHelpPosition(320.0f, 352.0f);                              // 0x004052F0
const CVec2 kHelpPivot(0.5f, 0.5f);                                     // 0x004052F8
const CVec2 kHelpPanelAnchor(64.0f, 304.0f);                            // 0x00405300
const CVec2 kHelpPanelSize(512.0f, 96.0f);                              // 0x00405308

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants256(float r) { return r * krPopupWidth; }

// FUNCTION: 0x00099510 ?BuildOptionList@CB3OnlineGameOptionsPage@@
// Builds the list of the car classes a game can be limited to: "None", "Same as Host", then every class (2-8)
// of which the player has at least one car (8 not in a race or a road rage).
void CB3OnlineGameOptionsPage::BuildOptionList()
{
    m_numCarClasses = 0;
    m_carClassTexts[m_numCarClasses] = TEXT_SERIES_NONE;
    m_carClasses[m_numCarClasses] = 0;
    m_numCarClasses++;
    m_carClassTexts[m_numCarClasses] = TEXT_SERIES_SAME_AS_HOST;
    m_carClasses[m_numCarClasses] = 1;
    m_numCarClasses++;
    int cat = 0;
    do {
        int id = cat + 2;
        if (cat != 7) {
            int i = 0;
            do {
                if (g_vehicleCategory[i] == cat && g_calculatedData.m_carUnlocked[i]) goto add;
                i++;
            } while (i < ONL_NUM_VEHICLES);
            continue;
        }
    add:
        int mode = m_mode;
        if (id != 8 || (mode != MODE_RACE && mode != MODE_ROAD_RAGE)) {
            m_carClassTexts[m_numCarClasses] = g_categoryTextIds[id];
            m_carClasses[m_numCarClasses] = id;
            m_numCarClasses++;
        }
    } while (++cat < 7);
}
extern const float krValueColumnX[9];  // 0x00572104 where the value's text is centred, per kind of row

// The lobby game's track.
static __forceinline CgsID OnlGameTrack(const SLobbyGameInfo *game)
{
    union { struct { unsigned lo, hi; } p; CgsID id; } u;
    u.p.lo = game->m_trackLo;
    u.p.hi = game->m_trackHi;
    return u.id;
}

// The lobby game's crash event.
static __forceinline CgsID OnlGameCrashEvent(const SLobbyGameInfo *game)
{
    union { struct { unsigned lo, hi; } p; CgsID id; } u;
    u.p.lo = game->m_eventLo;
    u.p.hi = game->m_eventHi;
    return u.id;
}

// The last step of opening the screen, for a new game and for an existing one: the row of the laps. On a track without laps,
// from a start to an end (CIdList::flags), it shows 1 and can't be changed.
static __forceinline void OpenScreenPickTail(CB3OnlineGameOptionsPage *screen)
{
    enum { ROW_LAPS = CB3OnlineGameOptionsPage::ROW_LAPS };
    if (g_game.trackList.IsFlagged(screen->m_tracks[screen->m_trackChoice])) {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_LAPS].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(ROW_LAPS, 1, krValueColumnX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_LAPS, false);
    } else {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_LAPS].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(ROW_LAPS, screen->m_numLaps, krValueColumnX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_LAPS, true);
    }
}
CgsID PickRandomTrackB();
CgsID __stdcall PickRandomTrackInRegion(int region);
void __stdcall SelectOnlineTrack(CB3OnlineGameOptionsPage *screen, CgsID id);

// FUNCTION: 0x000995f0 ?OpenOnlineGameOptions@@YG_NPAX0_N@Z
// Opens the options screen for the lobby game record `request`. `newGame`: "CREATE GAME", with a random track or
// event; else the choices in the record are selected again. Returns true.
bool __stdcall OpenOnlineGameOptions(void *request, void *screenArg, bool newGame)
{
    CB3OnlineGameOptionsPage *screen = (CB3OnlineGameOptionsPage *)screenArg;
    // SetCurrentScreen (frontend/screenmgr.h) written out: a text buffer, which nothing uses, is taken between its two halves.
    // The four stores must go through references.
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    unsigned short *unusedText = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 3;
    void *&current = *(void **)&g_frontEndShared.m_screen;
    bool &startFlag = g_frontEndShared.m_startFlag;
    float &timer = g_frontEndShared.m_timer;
    int &phase = g_frontEndShared.m_phase;
    current = screen;
    startFlag = false;
    timer = 0.0f;
    phase = CFrontEndShared::PHASE_FADE_IN;
    screen->m_unusedText = unusedText;
    if (newGame) {
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_CREATE_GAME]);
        screen->m_acceptText = TEXT_OPTION_CREATE;
    } else {
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_XBOX_LIVE]);
        screen->m_acceptText = TEXT_OPTION_CONFIRM;
    }
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONTINUE | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    // Take the choices from the record, and grey out the modes that its limit of players does not allow.
    screen->m_game = (SLobbyGameInfo *)request;
    screen->m_state = CB3OnlineGameOptionsPage::STATE_MENU;
    screen->m_mode = ((SLobbyGameInfo *)request)->m_mode;
    screen->m_numLaps = ((SLobbyGameInfo *)request)->m_numLaps;
    screen->m_infiniteBoost = ((SLobbyGameInfo *)request)->m_redTeamInfiniteBoost == 1;
    screen->m_region = 0;
    screen->m_trackChoice = 0;
    screen->m_trackTexts[0] = TEXT_RANDOM;
    screen->m_tracks[0] = PickRandomTrackB();
    screen->m_numTracks = 1;
    screen->m_minLaps = 1;
    screen->m_maxLaps = 6;
    screen->m_modeDisabled[CB3OnlineGameOptionsPage::MODE_RACE] = screen->m_game->m_maxPlayers > 6;
    screen->m_modeDisabled[CB3OnlineGameOptionsPage::MODE_ROAD_RAGE] = screen->m_game->m_maxPlayers > 6;
    screen->m_modeDisabled[CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH] = screen->m_game->m_maxPlayers != 2;
    screen->m_modeDisabled[CB3OnlineGameOptionsPage::MODE_DOUBLE_IMPACT] = screen->m_game->m_maxPlayers != 2;
    screen->m_modeDisabled[CB3OnlineGameOptionsPage::MODE_PARTY_CRASH] = false;
    if (screen->m_game->m_maxPlayers > 6)
        screen->m_mode = CB3OnlineGameOptionsPage::MODE_PARTY_CRASH;
    if (screen->m_game->m_maxPlayers != 2) {
        if (screen->m_mode == CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH || screen->m_mode == CB3OnlineGameOptionsPage::MODE_DOUBLE_IMPACT)
            screen->m_mode = CB3OnlineGameOptionsPage::MODE_RACE;
    }
    // Build the rows for the mode.
    screen->m_list.pos = 0;
    screen->m_list.count = 5;
    screen->BuildOptionList();
    screen->m_carClass = 0;
    screen->m_redTeamCarClass = 0;
    for (int i = 0; i < screen->m_numCarClasses; i++) {
        if (screen->m_carClasses[i] == (unsigned char)screen->m_game->m_seriesLock)
            screen->m_carClass = i;
        if (screen->m_carClasses[i] == (unsigned char)screen->m_game->m_redTeamSeriesLock)
            screen->m_redTeamCarClass = i;
    }
    switch (screen->m_mode) {
    case CB3OnlineGameOptionsPage::MODE_RACE:
        screen->SetupRaceOptions();
        break;
    case CB3OnlineGameOptionsPage::MODE_ROAD_RAGE:
        screen->SetupRoadRageOptions();
        break;
    case CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH:
    case CB3OnlineGameOptionsPage::MODE_DOUBLE_IMPACT:
    case CB3OnlineGameOptionsPage::MODE_PARTY_CRASH:
        screen->SetupCrashOptions();
        break;
    }
    // Select the track or the event. A choice that was random is drawn again.
    if (newGame) {
        screen->m_trackChoice = 0;
        switch (screen->m_mode) {
        case CB3OnlineGameOptionsPage::MODE_RACE:
        case CB3OnlineGameOptionsPage::MODE_ROAD_RAGE:
            screen->m_tracks[0] = PickRandomTrackB();
            OpenScreenPickTail(screen);
            break;
        case CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH:
        case CB3OnlineGameOptionsPage::MODE_DOUBLE_IMPACT:
        case CB3OnlineGameOptionsPage::MODE_PARTY_CRASH:
            screen->m_crashEvents[0] = PickRandomCrashEvent();
            return true;
        }
    } else {
        switch (screen->m_mode) {
        case CB3OnlineGameOptionsPage::MODE_RACE:
        case CB3OnlineGameOptionsPage::MODE_ROAD_RAGE:
            if (screen->m_randomRegion) {
                if (screen->m_randomTrack)
                    screen->m_tracks[0] = PickRandomTrackB();
                else
                    SelectOnlineTrack(screen, OnlGameTrack(screen->m_game));
            } else if (screen->m_randomTrack) {
                SLobbyGameInfo *game = screen->m_game;
                int region = GetTrackRegion(FindTrackIndex(OnlGameTrack(game)));
                CgsID pick;
                pick = PickRandomTrackInRegion(region);
                screen->m_tracks[0] = pick;
                for (int i = 0; i < 4; i++) {
                    if (screen->m_regions[i] == g_game.trackList.GetRegion(screen->m_tracks[0])) {
                        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[CB3OnlineGameOptionsPage::ROW_REGION].kind;
                        if (type != OPTION_ACTION && type != OPTION_YES_NO)
                            g_widgetMgr.m_vOptionsSelect.SetItem(CB3OnlineGameOptionsPage::ROW_REGION, i, krValueColumnX[type]);
                        screen->m_region = i;
                        break;
                    }
                }
                g_widgetMgr.m_vOptionsSelect.SetItemEnabled(CB3OnlineGameOptionsPage::ROW_REGION, true);
            } else {
                SelectOnlineTrack(screen, OnlGameTrack(screen->m_game));
            }
            OpenScreenPickTail(screen);
            break;
        case CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH:
        case CB3OnlineGameOptionsPage::MODE_DOUBLE_IMPACT:
        case CB3OnlineGameOptionsPage::MODE_PARTY_CRASH:
            if (screen->m_randomTrack)
                screen->m_crashEvents[0] = PickRandomCrashEvent();
            else
                SelectOnlineTrack(screen, OnlGameCrashEvent(screen->m_game));
            break;
        }
    }
    return true;
}

// FUNCTION: 0x00099b20 ?Update@CB3OnlineGameOptionsPage@@
// The screen's update: hands the pad to the input routine for the current race type.
void CB3OnlineGameOptionsPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        switch (m_state) {
        case STATE_SCROLL:
            if (m_mode == MODE_ROAD_RAGE || m_mode == MODE_RACE)
                ChangeTrackOption();
            else
                ChangeCrashOption();
            break;
        case STATE_MENU:
            if (m_mode == MODE_ROAD_RAGE)
                UpdateRoadRageMenu();
            else if (m_mode == MODE_RACE)
                UpdateRaceMenu();
            else
                UpdateCrashMenu();
            break;
        }
    }
}

// Whether choice `mode` of a row can't be picked.
static __forceinline bool BodyDisabled(const COption *b, int mode)
{
    if (b->choiceDisabled && mode >= 0 && mode <= b->count)
        return b->choiceDisabled[mode];
    return false;
}

// FUNCTION: 0x00099b90 ?UpdateRaceMenu@CB3OnlineGameOptionsPage@@
// Option list input (MODE_RACE): accept stores the choice into the game's record and fades out, back
// leaves, up/down move the cursor, left/right change the value (0x9A3A0).
// The accept part is OnlineScreenAccept written out: g_frontEndShared.m_pad must be stored last. Same in 0x9A0D0.
void CB3OnlineGameOptionsPage::UpdateRaceMenu()
{
    if (g_game.input.MenuAccept(0)) {
        int mode = m_mode;
        if (!BodyDisabled(&m_options[ROW_MODE], mode)) {
            m_randomRegion = m_region == 0;
            m_randomTrack = m_trackChoice == 0;
            m_game->m_mode = mode;
            CgsID track = m_tracks[m_trackChoice];
            SLobbyGameInfo *game = m_game;
            game->SetTrack(track);
            m_game->SetNumLaps(m_numLaps);
            m_game->SetSeriesLock(m_carClasses[m_carClass]);
            m_game->SetLanguage(g_language);
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        OnlineScreenBack(CFrontEndShared::RESULT_BACK);
        return;
    }
    int cmode = m_mode;
    if (!BodyDisabled(&m_options[ROW_MODE], cmode)) {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (m_options[m_list.pos].disabled)
        return;
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        ChangeTrackOption();
}

// FUNCTION: 0x00099e20 ?UpdateCrashMenu@CB3OnlineGameOptionsPage@@
// Option list input (the crash modes): like 0x99B90, but the accept stores the picked event and that event's
// track; left/right change the value (0x9A8D0). The locals `event` and `game` must stay.
void CB3OnlineGameOptionsPage::UpdateCrashMenu()
{
    if (g_game.input.MenuAccept(0)) {
        int amode = m_mode;
        if (!BodyDisabled(&m_options[ROW_MODE], amode)) {
            int mode = amode;
            m_randomRegion = false;
            m_randomTrack = m_trackChoice == 0;
            m_game->m_mode = mode;
            CgsID event = m_crashEvents[m_trackChoice];
            SLobbyGameInfo *game = m_game;
            game->SetCrashEvent(event);
            CgsID track = GetEventTrack(m_crashEvents[m_trackChoice]);
            m_game->SetTrack(track);
            m_game->SetNumLaps(m_numLaps);
            m_game->SetSeriesLock(m_carClasses[m_carClass]);
            m_game->SetLanguage(g_language);
            // OnlineScreenAccept written out: the timer must be stored through a pointer.
            float *timer = &g_frontEndShared.m_timer;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            *timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        OnlineScreenBack(CFrontEndShared::RESULT_BACK);
        return;
    }
    int mode = m_mode;
    if (!BodyDisabled(&m_options[ROW_MODE], mode)) {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (m_options[m_list.pos].disabled)
        return;
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        ChangeCrashOption();
}

// FUNCTION: 0x0009a0d0 ?UpdateRoadRageMenu@CB3OnlineGameOptionsPage@@
// Option list input (MODE_ROAD_RAGE): like 0x99B90, with the red team's two choices as well.
void CB3OnlineGameOptionsPage::UpdateRoadRageMenu()
{
    if (g_game.input.MenuAccept(0)) {
        int mode = m_mode;
        if (!BodyDisabled(&m_options[ROW_MODE], mode)) {
            m_randomRegion = m_region == 0;
            m_randomTrack = m_trackChoice == 0;
            m_game->m_mode = mode;
            CgsID track = m_tracks[m_trackChoice];
            m_game->SetTrack(track);
            m_game->SetNumLaps(m_numLaps);
            m_game->SetSeriesLock(m_carClasses[m_carClass]);
            m_game->SetRedTeamSeriesLock(m_carClasses[m_redTeamCarClass]);
            m_game->SetLanguage(g_language);
            if (m_infiniteBoost == 1) {
                SLobbyGameInfo *game = m_game;
                game->m_redTeamInfiniteBoost = 0;
                game->m_word18 |= 0x10000;
            } else {
                m_game->m_redTeamInfiniteBoost = 0;
            }
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            PlayFeStartSound();
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        OnlineScreenBack(CFrontEndShared::RESULT_BACK);
        return;
    }
    int cmode = m_mode;
    if (!BodyDisabled(&m_options[ROW_MODE], cmode)) {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
    }
    if (m_options[m_list.pos].disabled)
        return;
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        ChangeTrackOption();
}

extern const int g_raceTypeTextIds[];         // 0x00393758 (.rdata: text ids of the modes' names, by EMode)

extern CVec2 g_gameOptionsPanelPivot;               // 0x004A2F90 (0, 0) the panel pivot

// COption::InitChoice (0x78D50) as the game inlines it into the menu builders.
static __forceinline void InitBodyChoice(COption *b, const unsigned short *label, const int *texts, unsigned char count, bool disabled, const bool *choiceDisabled)
{
    b->label = label;
    b->choices = texts;
    b->count = count;
    b->kind = OPTION_CHOICE;
    b->disabled = disabled;
    b->choiceDisabled = choiceDisabled;
    b->shortened = 0;
}

// COption::InitRange (0x78D90) inlined: a range entry over min..max.
static __forceinline void InitBodyRange(COption *b, const COptionRange *range, const unsigned short *label, bool disabled, const bool *choiceDisabled)
{
    b->label = label;
    b->choices = range;
    b->count = (unsigned char)(range->max - range->min);
    b->kind = OPTION_RANGE;
    b->disabled = disabled;
    b->choiceDisabled = choiceDisabled;
    b->shortened = 0;
}

// BodyDisabled with the table (and below also the mode) in locals. SetupRoadRageOptions needs all three forms.
static __forceinline bool BodyDisabledT(const COption *b, int mode)
{
    const bool *table = b->choiceDisabled;
    if (table && mode >= 0 && mode <= b->count)
        return table[mode];
    return false;
}

static __forceinline bool BodyDisabledTM(const COption *b, int mode)
{
    const bool *table = b->choiceDisabled;
    int m = mode;
    if (table && m >= 0 && m <= b->count)
        return table[m];
    return false;
}

// InitBodyChoice with an int count.
static __forceinline void InitBodyChoiceN(COption *b, const unsigned short *label, const int *texts, int count, bool disabled, const bool *choiceDisabled)
{
    b->label = label;
    b->choices = texts;
    b->count = count;
    b->kind = OPTION_CHOICE;
    b->disabled = disabled;
    b->choiceDisabled = choiceDisabled;
    b->shortened = 0;
}

// A yes / no entry.
static __forceinline void InitBodyToggle(COption *b, const unsigned short *label, bool disabled, const bool *choiceDisabled)
{
    b->label = label;
    b->choices = 0;
    b->count = 0;
    b->kind = OPTION_YES_NO;
    b->disabled = disabled;
    b->choiceDisabled = choiceDisabled;
    b->shortened = 0;
}

// A text entry: one line of text instead of a choice.
static __forceinline void InitBodyText(COption *b, const unsigned short *label, const unsigned short *text, bool disabled, const bool *choiceDisabled)
{
    b->label = label;
    b->choices = text;
    b->count = 1;
    b->kind = OPTION_TEXT;
    b->disabled = disabled;
    b->choiceDisabled = choiceDisabled;
    b->shortened = 0;
}

// SProfileRecord::IsTrackOpen (0x1BCC0) inlined: an unknown track counts as open.
static __forceinline bool TrackIsOpen(CgsID id)
{
    int t = TrackIndexOf(id);
    if (t == -1)
        return true;
    return g_calculatedData.m_trackOpen[t];
}

extern const int g_trackTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)

// These two statements must stand in helpers of their own: written straight into ChangeTrackOption / ChangeCrashOption they change
// the code of functions called further down.
static __forceinline void PlayOptionsSelect() { g_sfx.PlaySelect(); }
static __forceinline void PanelTextBoxOffset() { g_feTextBoxParams.offset = CVec2(0.0f, 0.0f); }

extern const int g_trackTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)
CgsID PickRandomTrackB();
CgsID __stdcall PickRandomTrackInRegion(int region);

// FUNCTION: 0x0009a3a0 ?ChangeTrackOption@CB3OnlineGameOptionsPage@@
// Left/right on one row of the menu of a race or a road rage (the row picked by m_list.pos, up to seven): steps the
// value with wrap-around and redraws the row. A new mode builds the menu for that mode, a new region its list of tracks. For
// a mode that needs a lower player limit it shows a text box saying so and takes the "Continue" prompt away.
// The `profile` local must come before `region`.
void CB3OnlineGameOptionsPage::ChangeTrackOption()
{
    // The value that the row changes, from lo to hi - 1.
    int *sel;
    int hi;
    int lo;
    switch (m_list.pos) {
    case ROW_MODE:
        sel = &m_mode;
        hi = MODES;
        lo = 0;
        break;
    case ROW_REGION:
        hi = m_numRegions;
        sel = &m_region;
        lo = 0;
        break;
    case ROW_TRACK:
        hi = m_numTracks;
        sel = &m_trackChoice;
        lo = 0;
        break;
    case ROW_LAPS:
        lo = m_minLaps;
        hi = m_maxLaps;
        sel = &m_numLaps;
        hi++;
        break;
    case ROW_CAR_CLASS:
        hi = m_numCarClasses;
        sel = &m_carClass;
        lo = 0;
        break;
    case ROW_RED_TEAM_CAR_CLASS:
        hi = m_numCarClasses;
        sel = &m_redTeamCarClass;
        lo = 0;
        break;
    case ROW_RED_TEAM_BOOST:
        sel = &m_infiniteBoost;
        hi = 2;
        lo = 0;
        break;
    default:
        return;
    }
    int old = *sel;
    if (g_game.input.MenuLeft(0)) {
        if (--*sel < lo)
            *sel = hi - 1;
    } else if (g_game.input.MenuRight(0)) {
        if (++*sel >= hi)
            *sel = lo;
    }
    if (*sel == old)
        return;
    if (m_list.pos != ROW_MODE) {
        m_state = STATE_MENU;
        PlayOptionsSelect();
        if (m_list.pos == ROW_RED_TEAM_BOOST) {
            // SetYesNo (0xF0CF0) expanded: only a yes / no row (OPTION_YES_NO) takes the value.
            if (m_infiniteBoost == 1) {
                if (g_widgetMgr.m_vOptionsSelect.Items()[ROW_RED_TEAM_BOOST].kind == OPTION_YES_NO)
                    g_widgetMgr.m_vOptionsSelect.SetItem(ROW_RED_TEAM_BOOST, 0, krValueColumnX[OPTION_YES_NO]);
            } else {
                if (g_widgetMgr.m_vOptionsSelect.Items()[ROW_RED_TEAM_BOOST].kind == OPTION_YES_NO)
                    g_widgetMgr.m_vOptionsSelect.SetItem(ROW_RED_TEAM_BOOST, 1, krValueColumnX[OPTION_YES_NO]);
            }
        } else {
            g_widgetMgr.m_vOptionsSelect.SetItemValue(m_list.pos, *sel);
        }
    }
    // Another mode has other rows, another region other tracks: build the menu again.
    if (m_list.pos == ROW_MODE) {
        // Always 0, MODE_RACE: nothing writes it. So the number of the chosen track stays, even for a crash mode, where it then
        // selects a crash event.
        unsigned char oldMode = m_oldMode;
        m_state = STATE_MENU;
        if (oldMode != MODE_RACE && oldMode != MODE_ROAD_RAGE) {
            m_region = 0;
            m_trackChoice = 0;
            CgsID pick = PickRandomTrackB();
            m_tracks[0] = pick;
            m_numTracks = 1;
        }
        PlayOptionsSelect();
        g_widgetMgr.m_vOptionsSelect.SetItemValue(m_list.pos, *sel);
        if (g_widgetMgr.m_text.m_active)
            g_widgetMgr.m_text.Release();
        switch (*sel) {
        case MODE_RACE:
            SetupRaceOptions();
            break;
        case MODE_ROAD_RAGE:
            SetupRoadRageOptions();
            break;
        case MODE_TEAM_CRUSH:
        case MODE_DOUBLE_IMPACT:
        case MODE_PARTY_CRASH:
            SetupCrashOptions();
            break;
        }
    } else if (m_list.pos == ROW_TRACK) {
        goto rebuild;
    } else if (m_list.pos == ROW_REGION) {
        m_trackChoice = 0;
        if (m_region == 0) {
            CgsID pick = PickRandomTrackB();
            m_tracks[0] = pick;
            m_numTracks = 1;
        } else {
            SProfileRecord *profile = g_profile;
            int region = m_regions[m_region];
            CgsID pick = PickRandomTrackInRegion(region);
            m_tracks[0] = pick;
            m_numTracks = 1;
            for (int i = 0; i < g_game.trackList.count; i++) {
                CgsID id = g_game.trackList.ids[i];
                if (profile->IsTrackOpen(id) && g_game.trackList.GetRegion(id) == region) {
                    m_tracks[m_numTracks] = id;
                    int t = FindTrackIndex(id);
                    int text = t > -1 ? g_trackTextIds[t] : TEXT_UNKNOWN_TRACK;
                    m_trackTexts[m_numTracks] = text;
                    m_numTracks++;
                }
            }
        }
    rebuild:
        switch (m_mode) {
        case MODE_RACE:
            SetupRaceOptions();
            break;
        case MODE_ROAD_RAGE:
            SetupRoadRageOptions();
            break;
        }
    }
    if (m_list.pos != ROW_MODE)
        return;
    if (g_widgetMgr.m_text.m_active)
        g_widgetMgr.m_text.Release();
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (BodyDisabled(&m_options[ROW_MODE], *sel)) {
        unsigned __int64 flags = w.m_prompts & ~(unsigned __int64)HINT_CONTINUE;
        w.SetPrompts(flags, PADARROW_UP_DOWN);
        int textId = (*sel == MODE_RACE || *sel == MODE_ROAD_RAGE) ? TEXT_MODE_MAX_6_PLAYERS : TEXT_MODE_MAX_2_PLAYERS;     // "requires a maximum of 6 (2) players"
        // ShowTextPanel (frontend/textpanel.h) written out, as the compiler would not inline it here. The texture id
        // must be read twice: `root` for the panel, `texture` for the text.
        const unsigned short *text = g_textBank->strings[textId];
        float width = kHelpPanelSize.x - 16.0f;
        int root = g_frontEndShared.m_spritePool.m_rootNode;
        {
            g_widgetMgr.m_text.m_active = true;
            g_widgetMgr.m_text.m_0B = false;
            int texture = g_frontEndShared.m_spritePool.m_rootNode;
            PanelTextBoxOffset();
            g_feTextBoxParams.lineGap = 1.0f;
            g_feTextBoxParams.font = g_graphicsManager.m_font;
            g_feTextBoxParams.size = krHelpTextHeight;
            g_feTextBoxParams.firstLine = -1;
            g_feTextBoxParams.lastLine = -1;
            g_widgetMgr.m_text.m_text = g_frontEndShared.m_spritePool.Alloc(texture, g_widgetMgr.m_text.m_layer + 1);
            g_widgetMgr.m_text.m_text->SetupTextBox(width, &kHelpPosition, &kHelpPivot, &g_frontEndShared,
                                                                        text, &g_feTextBoxParams, 3, 0);
            g_widgetMgr.m_text.m_panel = 0;
        }
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(root, g_widgetMgr.m_text.m_layer);
        g_widgetMgr.m_text.m_panel = panel;
        panel->SetupPanelEx(&kHelpPanelAnchor, &g_gameOptionsPanelPivot, &kHelpPanelSize, 0x11b, 0);
        return;
    }
    unsigned __int64 flags = w.m_prompts | HINT_CONTINUE;
    w.SetPrompts(flags, PADARROW_UP_DOWN);
}
CgsID PickRandomTrackB();

// FUNCTION: 0x0009a8d0 ?ChangeCrashOption@CB3OnlineGameOptionsPage@@
// Left/right on one row of the menu of the crash modes (modes 2-4, four rows): as ChangeTrackOption, but on the second row the
// value 0 ("random") rolls a new random event.
void CB3OnlineGameOptionsPage::ChangeCrashOption()
{
    int *sel;
    int hi;
    int lo;
    switch (m_list.pos) {
    case ROW_MODE:
        sel = &m_mode;
        hi = MODES;
        lo = 0;
        break;
    case CRASH_ROW_EVENT:
        hi = m_numCrashEvents;
        sel = &m_trackChoice;
        lo = 0;
        break;
    case CRASH_ROW_ROUNDS:
        sel = &m_numLaps;
        lo = m_minLaps;
        hi = m_maxLaps;
        hi++;
        break;
    case CRASH_ROW_CAR_CLASS:
        hi = m_numCarClasses;
        sel = &m_carClass;
        lo = 0;
        break;
    default:
        return;
    }
    int old = *sel;
    if (g_game.input.MenuLeft(0)) {
        if (--*sel < lo)
            *sel = hi - 1;
    } else if (g_game.input.MenuRight(0)) {
        if (++*sel >= hi)
            *sel = lo;
    }
    if (*sel == old)
        return;
    if (m_list.pos != ROW_MODE) {
        m_state = STATE_MENU;
        PlayOptionsSelect();
        g_widgetMgr.m_vOptionsSelect.SetItemValue(m_list.pos, *sel);
    }
    if (m_list.pos == ROW_MODE) {
        // Always 0 here too: every change of the mode goes back to "random".
        unsigned char oldMode = m_oldMode;
        m_state = STATE_MENU;
        if (oldMode == MODE_RACE || oldMode == MODE_ROAD_RAGE) {
            m_region = 0;
            m_trackChoice = 0;
            CgsID pick = PickRandomTrackB();
            m_tracks[0] = pick;
            m_numTracks = 1;
        }
        PlayOptionsSelect();
        g_widgetMgr.m_vOptionsSelect.SetItemValue(m_list.pos, *sel);
        if (g_widgetMgr.m_text.m_active)
            g_widgetMgr.m_text.Release();
        switch (*sel) {
        case MODE_RACE:
            SetupRaceOptions();
            break;
        case MODE_ROAD_RAGE:
            SetupRoadRageOptions();
            break;
        case MODE_TEAM_CRUSH:
        case MODE_DOUBLE_IMPACT:
        case MODE_PARTY_CRASH:
            SetupCrashOptions();
            break;
        }
    } else if (m_list.pos == CRASH_ROW_EVENT && *sel == 0) {
        CgsID pick = PickRandomCrashEvent();
        m_crashEvents[0] = pick;
    }
    if (m_list.pos != ROW_MODE)
        return;
    if (g_widgetMgr.m_text.m_active)
        g_widgetMgr.m_text.Release();
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (BodyDisabled(&m_options[ROW_MODE], *sel)) {
        unsigned __int64 flags = w.m_prompts & ~(unsigned __int64)HINT_CONTINUE;
        w.SetPrompts(flags, PADARROW_UP_DOWN);
        int textId = (*sel == MODE_RACE || *sel == MODE_ROAD_RAGE) ? TEXT_MODE_MAX_6_PLAYERS : TEXT_MODE_MAX_2_PLAYERS;     // "requires a maximum of 6 (2) players"
        // ShowTextPanel written out, as in ChangeTrackOption.
        const unsigned short *text = g_textBank->strings[textId];
        float width = kHelpPanelSize.x - 16.0f;
        int root = g_frontEndShared.m_spritePool.m_rootNode;
        {
            g_widgetMgr.m_text.m_active = true;
            g_widgetMgr.m_text.m_0B = false;
            int texture = g_frontEndShared.m_spritePool.m_rootNode;
            PanelTextBoxOffset();
            g_feTextBoxParams.lineGap = 1.0f;
            g_feTextBoxParams.font = g_graphicsManager.m_font;
            g_feTextBoxParams.size = krHelpTextHeight;
            g_feTextBoxParams.firstLine = -1;
            g_feTextBoxParams.lastLine = -1;
            g_widgetMgr.m_text.m_text = g_frontEndShared.m_spritePool.Alloc(texture, g_widgetMgr.m_text.m_layer + 1);
            g_widgetMgr.m_text.m_text->SetupTextBox(width, &kHelpPosition, &kHelpPivot, &g_frontEndShared,
                                                                        text, &g_feTextBoxParams, 3, 0);
            g_widgetMgr.m_text.m_panel = 0;
        }
        CFeSpriteSetup *panel = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(root, g_widgetMgr.m_text.m_layer);
        g_widgetMgr.m_text.m_panel = panel;
        panel->SetupPanelEx(&kHelpPanelAnchor, &g_gameOptionsPanelPivot, &kHelpPanelSize, 0x11b, 0);
        return;
    }
    unsigned __int64 flags = w.m_prompts | HINT_CONTINUE;
    w.SetPrompts(flags, PADARROW_UP_DOWN);
}

// FUNCTION: 0x0009ac40
// Picks a random one of the game's tracks that are open in the profile. (PickRandomTrackA 0x79BF0, for two players on one
// console, also leaves out the tracks without laps and those with an 'M' as the fourth character of the name.)
CgsID PickRandomTrackB()
{
    CgsID id;
    int count = 0;
    int i;
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        int f = -1;
        for (int j = 0; j < g_game.trackList.count; j++) {
            if (g_game.trackList.ids[j] == id) {
                f = j;
                break;
            }
        }
        if (f < 0)
            continue;
        int t = -1;
        for (int j = 0; j < kNumTrackVariants; j++) {
            if (g_trackVariants[j] == id) {
                t = j;
                break;
            }
        }
        if (t == -1 || g_calculatedData.m_trackOpen[t])
            count++;
    }
    int pick = g_feRandom.Int() % count;
    int n = 0;
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        int f = -1;
        for (int j = 0; j < g_game.trackList.count; j++) {
            if (g_game.trackList.ids[j] == id) {
                f = j;
                break;
            }
        }
        if (f < 0)
            continue;
        int t = -1;
        for (int j = 0; j < kNumTrackVariants; j++) {
            if (g_trackVariants[j] == id) {
                t = j;
                break;
            }
        }
        if (t == -1 || g_calculatedData.m_trackOpen[t]) {
            if (pick == n)
                break;
            n++;
        }
    }
    return id;
}

// FUNCTION: 0x0009adb0
// Same as PickRandomTrackB but only counts/picks tracks of the given region.
CgsID __stdcall PickRandomTrackInRegion(int region)
{
    CgsID id;
    int count = 0;
    int i;
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        if (TrackIdRegion(id) == region) {
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
                    f = j;
                    break;
                }
            }
            if (f >= 0) {
                int t = -1;
                for (int j = 0; j < kNumTrackVariants; j++) {
                    if (g_trackVariants[j] == id) {
                        t = j;
                        break;
                    }
                }
                if (t == -1 || g_calculatedData.m_trackOpen[t])
                    count++;
            }
        }
    }
    int pick = g_feRandom.Int() % count;
    int n = 0;
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        if (TrackIdRegion(id) == region) {
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
                    f = j;
                    break;
                }
            }
            if (f >= 0) {
                int t = -1;
                for (int j = 0; j < kNumTrackVariants; j++) {
                    if (g_trackVariants[j] == id) {
                        t = j;
                        break;
                    }
                }
                if (t == -1 || g_calculatedData.m_trackOpen[t]) {
                    if (pick == n)
                        break;
                    n++;
                }
            }
        }
    }
    return id;
}

// FUNCTION: 0x0009afe0 ?SetupRaceOptions@CB3OnlineGameOptionsPage@@
// Rebuilds the five-row option menu of a single race: the region list ("random", then each region that has an open
// track), the cursor and the five rows, then redraws the values and sets the button prompts.
// Row 0 must be written through the member and read through a pointer (`body`), here and in the two builders below.
void CB3OnlineGameOptionsPage::SetupRaceOptions()
{
    CONV_STACK_THIS();
    m_regions[0] = REGION_NONE;
    m_regionTexts[0] = TEXT_RANDOM;
    m_numRegions = 1;
    for (int region = 0; region < 3; region++) {
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
                    f = j;
                    break;
                }
            }
            if (f < 0)
                continue;
            int t = -1;
            for (int j = 0; j < kNumTrackVariants; j++) {
                if (g_trackVariants[j] == id) {
                    t = j;
                    break;
                }
            }
            if (t == -1 || g_calculatedData.m_trackOpen[t]) {
                if (TrackIdRegion(id) == region) {
                    m_regions[m_numRegions] = region;
                    int text;
                    switch (region) {
                    case REGION_US: text = TEXT_USA; break;
                    case REGION_EU: text = TEXT_EUROPE; break;
                    case REGION_AS: text = TEXT_FAR_EAST; break;
                    default: text = 0; break;
                    }
                    m_regionTexts[m_numRegions] = text;
                    m_numRegions++;
                    break;
                }
            }
        }
    }
    CFeListPos *list = &m_list;
    unsigned short n = m_list.pos;
    if (n >= 5) {
        list->count = 5;
        list->pos = 4;
    } else {
        list->count = 5;
        list->pos = n;
    }
    // The rows.
    COption *body = m_options;
    InitBodyChoice(&m_options[ROW_MODE], g_textBank->strings[TEXT_OPTION_GAME_MODE], g_raceTypeTextIds, MODES, false, m_modeDisabled);
    InitBodyChoice(&m_options[ROW_REGION], g_textBank->strings[TEXT_OPTION_REGION], m_regionTexts, m_numRegions, BodyDisabled(&m_options[ROW_MODE], m_mode), 0);
    if (m_numTracks > 1)
        InitBodyChoice(&m_options[ROW_TRACK], g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, m_numTracks, BodyDisabled(body, m_mode), 0);
    else
        InitBodyChoice(&m_options[ROW_TRACK], g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, m_numTracks, true, 0);
    InitBodyRange(&m_options[ROW_LAPS], (const COptionRange *)&m_minLaps, g_textBank->strings[TEXT_OPTION_LAPS], BodyDisabled(body, m_mode), 0);
    BuildOptionList();
    InitBodyChoiceN(&m_options[ROW_CAR_CLASS], g_textBank->strings[TEXT_OPTION_SERIES_LOCK], m_carClassTexts, m_numCarClasses, BodyDisabled(body, m_mode), 0);
    if (g_widgetMgr.m_vOptionsSelect.m_active)
        g_widgetMgr.m_vOptionsSelect.Release();
    g_widgetMgr.m_vOptionsSelect.OpenList((CFeListPos *)list, 240.0f, body);
    if (m_carClass >= m_numCarClasses)
        m_carClass = 0;
    // Switches the rows to the values the screen holds.
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_MODE].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_MODE, m_mode, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_REGION].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_REGION, m_region, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_TRACK].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_TRACK, m_trackChoice, krValueColumnX[type]);
    if (g_game.trackList.IsFlagged(m_tracks[m_trackChoice])) {
        type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_LAPS].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(ROW_LAPS, 1, krValueColumnX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_LAPS, false);
    } else {
        type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_LAPS].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(ROW_LAPS, m_numLaps, krValueColumnX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_LAPS, !BodyDisabled(body, m_mode));
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_CAR_CLASS].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_CAR_CLASS, m_carClass, krValueColumnX[type]);
    // "Continue" is offered only when the game's limit of players fits this mode.
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.m_prompts;
        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags & ~(unsigned __int64)HINT_CONTINUE, PADARROW_UP_DOWN);
    } else {
        unsigned __int64 flags = w.m_prompts;
        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags | HINT_CONTINUE, PADARROW_UP_DOWN);
    }
}

// FUNCTION: 0x0009b530 ?SetupRoadRageOptions@CB3OnlineGameOptionsPage@@
// Rebuilds the seven-row option menu of a road rage (region list as in 0x9AFE0, then the cursor and
// the seven rows, the item values and the hint). The number of rows must be stored in both arms.
void CB3OnlineGameOptionsPage::SetupRoadRageOptions()
{
    m_regions[0] = REGION_NONE;
    m_regionTexts[0] = TEXT_RANDOM;
    m_numRegions = 1;
    for (int region = 0; region < 3; region++) {
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            if (IdListIndexOf(&g_game.trackList, id) < 0)
                continue;
            if (TrackIsOpen(id)) {
                if (TrackIdRegion(id) == region) {
                    m_regions[m_numRegions] = region;
                    int text;
                    switch (region) {
                    case REGION_US: text = TEXT_USA; break;
                    case REGION_EU: text = TEXT_EUROPE; break;
                    case REGION_AS: text = TEXT_FAR_EAST; break;
                    default: text = 0; break;
                    }
                    m_regionTexts[m_numRegions] = text;
                    m_numRegions++;
                    break;
                }
            }
        }
    }
    CFeListPos *list = &m_list;
    unsigned short n = m_list.pos;
    if (n >= ROWS) {
        list->count = ROWS;
        list->pos = ROWS - 1;
    } else {
        list->count = ROWS;
        list->pos = n;
    }
    // The rows.
    COption *body = m_options;
    InitBodyChoice(&m_options[ROW_MODE], g_textBank->strings[TEXT_OPTION_GAME_MODE], g_raceTypeTextIds, MODES, false, m_modeDisabled);
    InitBodyChoice(&m_options[ROW_REGION], g_textBank->strings[TEXT_OPTION_REGION], m_regionTexts, m_numRegions, BodyDisabled(&m_options[ROW_MODE], m_mode), 0);
    if (m_numTracks > 1)
        InitBodyChoice(&m_options[ROW_TRACK], g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, m_numTracks, BodyDisabled(body, m_mode), 0);
    else
        InitBodyChoice(&m_options[ROW_TRACK], g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, m_numTracks, true, 0);
    InitBodyRange(&m_options[ROW_LAPS], (const COptionRange *)&m_minLaps, g_textBank->strings[TEXT_OPTION_LAPS], BodyDisabled(body, m_mode), 0);
    BuildOptionList();
    InitBodyChoiceN(&m_options[ROW_CAR_CLASS], g_textBank->strings[TEXT_OPTION_BLUE_SERIES_LOCK], m_carClassTexts, m_numCarClasses, BodyDisabledTM(body, m_mode), 0);
    InitBodyChoiceN(&m_options[ROW_RED_TEAM_CAR_CLASS], g_textBank->strings[TEXT_OPTION_RED_SERIES_LOCK], m_carClassTexts, m_numCarClasses, BodyDisabledT(body, m_mode), 0);
    InitBodyToggle(&m_options[ROW_RED_TEAM_BOOST], g_textBank->strings[TEXT_OPTION_RED_INFINITE_BOOST], BodyDisabledT(body, m_mode), 0);
    if (g_widgetMgr.m_vOptionsSelect.m_active)
        g_widgetMgr.m_vOptionsSelect.Release();
    g_widgetMgr.m_vOptionsSelect.OpenList((CFeListPos *)list, 240.0f, body);
    if (m_carClass >= m_numCarClasses)
        m_carClass = 0;
    if (m_redTeamCarClass >= m_numCarClasses)
        m_redTeamCarClass = 0;
    // Switches the rows to the values the screen holds.
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_MODE].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_MODE, m_mode, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_REGION].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_REGION, m_region, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_TRACK].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_TRACK, m_trackChoice, krValueColumnX[type]);
    if (g_game.trackList.IsFlagged(m_tracks[m_trackChoice])) {
        type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_LAPS].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(ROW_LAPS, 1, krValueColumnX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_LAPS, false);
    } else {
        type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_LAPS].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(ROW_LAPS, m_numLaps, krValueColumnX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_LAPS, !BodyDisabledTM(body, m_mode));
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_CAR_CLASS].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_CAR_CLASS, m_carClass, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_RED_TEAM_CAR_CLASS].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_RED_TEAM_CAR_CLASS, m_redTeamCarClass, krValueColumnX[type]);
    if (m_infiniteBoost == 1) {
        if (g_widgetMgr.m_vOptionsSelect.Items()[ROW_RED_TEAM_BOOST].kind == OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(ROW_RED_TEAM_BOOST, 0, krValueColumnX[OPTION_YES_NO]);
    } else {
        if (g_widgetMgr.m_vOptionsSelect.Items()[ROW_RED_TEAM_BOOST].kind == OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(ROW_RED_TEAM_BOOST, 1, krValueColumnX[OPTION_YES_NO]);
    }
    // "Continue" is offered only when the game's limit of players fits this mode.
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.m_prompts;
        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags & ~(unsigned __int64)HINT_CONTINUE, PADARROW_UP_DOWN);
    } else {
        unsigned __int64 flags = w.m_prompts;
        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags | HINT_CONTINUE, PADARROW_UP_DOWN);
    }
}

// FUNCTION: 0x0009bba0 ?SetupCrashOptions@CB3OnlineGameOptionsPage@@
// Rebuilds the four-row option menu of the crash modes: the table of unlocked events, the
// cursor and the four rows, then redraws the item values and sets the hint for the current mode.
// The number of rows must be stored in both arms. A team crush has no rounds.
void CB3OnlineGameOptionsPage::SetupCrashOptions()
{
    bool teamCrush = false;
    if (m_mode == MODE_TEAM_CRUSH)
        teamCrush = true;
    // The crash events: "random" first, then the unlocked ones.
    m_crashEventTexts[0] = TEXT_RANDOM;
    CgsID first = PickRandomCrashEvent();
    m_crashEvents[0] = first;
    m_numCrashEvents = 1;
    int i = 0;
    do {
        if (IsCrashEventLocked(i))
            continue;
        m_crashEvents[m_numCrashEvents] = g_crashEventIds[i];
        m_crashEventTexts[m_numCrashEvents] = i >= 0 ? TEXT_CRASH_EVENT_NAME + i : TEXT_LOBBY_INVALID_GAME_ID;
        m_numCrashEvents++;
    } while (++i < 100);
    CFeListPos *list = &m_list;
    unsigned short n = m_list.pos;
    if (n >= CRASH_ROWS) {
        list->count = CRASH_ROWS;
        list->pos = CRASH_ROWS - 1;
    } else {
        list->count = CRASH_ROWS;
        list->pos = n;
    }
    // The rows.
    COption *body = m_options;
    InitBodyChoice(&m_options[ROW_MODE], g_textBank->strings[TEXT_OPTION_GAME_MODE], g_raceTypeTextIds, MODES, false, m_modeDisabled);
    InitBodyChoice(&m_options[CRASH_ROW_EVENT], g_textBank->strings[TEXT_OPTION_JUNCTION], m_crashEventTexts, m_numCrashEvents, BodyDisabled(&m_options[ROW_MODE], m_mode), 0);
    COption *rounds = &m_options[CRASH_ROW_ROUNDS];
    if (teamCrush) {
        InitBodyText(rounds, g_textBank->strings[TEXT_OPTION_ROUNDS], g_textBank->strings[TEXT_DASH], true, 0);
    } else {
        InitBodyRange(&m_options[CRASH_ROW_ROUNDS], (const COptionRange *)&m_minLaps, g_textBank->strings[TEXT_OPTION_ROUNDS], BodyDisabled(body, m_mode), 0);
    }
    BuildOptionList();
    InitBodyChoiceN(&m_options[CRASH_ROW_CAR_CLASS], g_textBank->strings[TEXT_OPTION_SERIES_LOCK], m_carClassTexts, m_numCarClasses, BodyDisabled(body, m_mode), 0);
    if (g_widgetMgr.m_vOptionsSelect.m_active)
        g_widgetMgr.m_vOptionsSelect.Release();
    g_widgetMgr.m_vOptionsSelect.OpenList((CFeListPos *)list, 240.0f, body);
    // Switches the rows to the values the screen holds.
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_MODE].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_MODE, m_mode, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[CRASH_ROW_EVENT].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(CRASH_ROW_EVENT, m_trackChoice, krValueColumnX[type]);
    if (!teamCrush) {
        type = g_widgetMgr.m_vOptionsSelect.Items()[CRASH_ROW_ROUNDS].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(CRASH_ROW_ROUNDS, m_numLaps, krValueColumnX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[CRASH_ROW_CAR_CLASS].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(CRASH_ROW_CAR_CLASS, m_carClass, krValueColumnX[type]);
    // "Continue" is offered only when the game's limit of players fits this mode.
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    if (BodyDisabled(body, m_mode)) {
        unsigned __int64 flags = w.m_prompts;
        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags & ~(unsigned __int64)HINT_CONTINUE, PADARROW_UP_DOWN);
    } else {
        unsigned __int64 flags = w.m_prompts;
        if (w.m_active) {
            CFeWidget *base = &w;
            base->Release();
        }
        w.Prepare(flags | HINT_CONTINUE, PADARROW_UP_DOWN);
    }
}

// CIdList::IsFlagged (0x1575A0) inlined, for a track: whether it has no laps. An ID that is not in the list counts as such.
static __forceinline bool TrackHasNoLaps(const CIdList *list, CgsID id)
{
    for (int i = 0; i < list->count; i++) {
        if (list->ids[i] == id)
            return list->flags[i] != 0;
    }
    return true;
}

// The text id of a track variant.
static __forceinline int TrackTextId(CgsID id)
{
    int t = TrackIndexOf(id);
    return t > -1 ? g_trackTextIds[t] : TEXT_UNKNOWN_TRACK;
}

// FUNCTION: 0x0009bf20 ?SelectOnlineTrack@@YGXPAVCB3OnlineGameOptionsPage@@_K@Z
// Selects the screen's entries for one id. In a race or a road rage it is a track: finds the track's region (m_region),
// then rebuilds the list of listed, open tracks of that region and selects the entry holding `id`. In the other modes
// it is a crash event. On a track without laps the row of the laps should always be closed, but is opened here when the game's
// limit of players does not fit the mode; OpenScreenPickTail then closes it.
void __stdcall SelectOnlineTrack(CB3OnlineGameOptionsPage *screen, CgsID id)
{
    if (screen->m_mode != CB3OnlineGameOptionsPage::MODE_RACE && screen->m_mode != CB3OnlineGameOptionsPage::MODE_ROAD_RAGE) {
        for (int i = 1; i < screen->m_numCrashEvents; i++) {
            if (screen->m_crashEvents[i] == id) {
                unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[CB3OnlineGameOptionsPage::CRASH_ROW_EVENT].kind;
                if (type != OPTION_ACTION && type != OPTION_YES_NO)
                    g_widgetMgr.m_vOptionsSelect.SetItem(CB3OnlineGameOptionsPage::CRASH_ROW_EVENT, i, krValueColumnX[type]);
                screen->m_trackChoice = i;
                return;
            }
        }
        return;
    }
    // The track's region.
    for (int k = 0; k < 4; k++) {
        // ONLY-MATCHING: the id's low half is read from memory in every round.
        union { struct { unsigned lo, hi; } half; CgsID id; } key;
        key.half.lo = *(MATCH_VOLATILE unsigned *)&id;
        key.half.hi = ((unsigned *)&id)[1];
        if (screen->m_regions[k] == TrackIdRegion(key.id)) {
            unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[CB3OnlineGameOptionsPage::ROW_REGION].kind;
            if (type != OPTION_ACTION && type != OPTION_YES_NO)
                g_widgetMgr.m_vOptionsSelect.SetItem(CB3OnlineGameOptionsPage::ROW_REGION, k, krValueColumnX[type]);
            screen->m_region = k;
            break;
        }
    }
    // The open tracks of that region, after the first entry ("random").
    int region = screen->m_regions[screen->m_region];
    screen->m_numTracks = 1;
    // Must be a do-while, not a `for`.
    int track = 0;
    if (g_game.trackList.count > 0) {
        do {
            CgsID tid = g_game.trackList.ids[track];
            if (IdListIndexOf(&g_game.trackList, tid) < 0)
                continue;
            if (TrackIsOpen(tid)) {
                if (TrackIdRegion(tid) == region) {
                    screen->m_tracks[screen->m_numTracks] = tid;
                    int text = TrackTextId(tid);
                    screen->m_trackTexts[screen->m_numTracks] = text;
                    screen->m_numTracks++;
                }
            }
        } while (++track < g_game.trackList.count);
    }
    InitBodyChoice(&screen->m_options[CB3OnlineGameOptionsPage::ROW_TRACK], g_textBank->strings[TEXT_OPTION_TRACK], screen->m_trackTexts, screen->m_numTracks,
                   BodyDisabledT(&screen->m_options[CB3OnlineGameOptionsPage::ROW_MODE], screen->m_mode), 0);
    // Selects the track.
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(CB3OnlineGameOptionsPage::ROW_TRACK, true);
    for (int i = 1; i < screen->m_numTracks; i++) {
        if (screen->m_tracks[i] == id) {
            unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[CB3OnlineGameOptionsPage::ROW_TRACK].kind;
            if (type != OPTION_ACTION && type != OPTION_YES_NO)
                g_widgetMgr.m_vOptionsSelect.SetItem(CB3OnlineGameOptionsPage::ROW_TRACK, i, krValueColumnX[type]);
            screen->m_trackChoice = i;
            break;
        }
    }
    if (TrackHasNoLaps(&g_game.trackList, id)) {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[CB3OnlineGameOptionsPage::ROW_LAPS].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(CB3OnlineGameOptionsPage::ROW_LAPS, 1, krValueColumnX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(CB3OnlineGameOptionsPage::ROW_LAPS, BodyDisabled(&screen->m_options[CB3OnlineGameOptionsPage::ROW_MODE], screen->m_mode));
    } else {
        unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[CB3OnlineGameOptionsPage::ROW_LAPS].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(CB3OnlineGameOptionsPage::ROW_LAPS, screen->m_numLaps, krValueColumnX[type]);
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(CB3OnlineGameOptionsPage::ROW_LAPS, true);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CVec2 g_gameOptionsPanelPivot(0.0f, 0.0f);                           // 0x004A2F90
// ==== end of data ====
