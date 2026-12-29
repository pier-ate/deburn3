// Two screens: the input of the main menu (CB3MainMenuPage, opened in mainmenu.cpp) and CB3MoviePage::Play, which shows one of
// the front-end's movies with a title and help text.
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
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "net/netsession.h"
#include "frontend/online/lobbypage.h"                  // g_pads
#include "frontend/online/boardinput.h"                 // g_frontEndShared.m_strings.m_next
#include "frontend/screenmgr.h"
#include "frontend/flowscreens.h"
#include "frontend/feheap.h"
#include "frontend/femisc.h"
#include "app/feloader.h"
#include "core/conv.h"
#include "cg1/wstring.h"
#include "score/crashmessage.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
extern const float krHeadlineMoviePlayTime = 254.0f * krSecondsPerFrame; // 0x0056B0A8 8.47514
extern const float krEventMovieSeconds = 300.0f * krSecondsPerFrame;    // 0x0056B0E8 10.01
extern const float krClassTakedownMovieTimeInSeconds = 360.0f * krSecondsPerFrame; // 0x0056B0E0 12.012
extern const float krIntroMovieSeconds = 510.0f * krSecondsPerFrame;    // 0x0056B0F4 17.017

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants206(float r) { return r * krPopupWidth; }

// FUNCTION: 0x000780d0
// Waits for OK on the message about XBOX LIVE (g_widgetMgr+0xE70), then leaves the screen for the chosen entry.
bool CB3MainMenuPage::PollPrompt()
{
    if (g_widgetMgr.m_messageBox.Poll(0, true) == ANSWER_OK) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    }
    return true;
}

// FUNCTION: 0x00078160 ?UpdateMenu@CB3MainMenuPage@@QAE_NXZ
// Accept picks the selected entry (if it may be picked; the first time a message is shown for XBOX LIVE: games of players with
// another television standard can't be joined), up / down move the selection.
bool CB3MainMenuPage::UpdateMenu()
{
    if (g_game.input.MenuAccept(0)) {
        unsigned pos = m_list.pos;
        if (m_items[pos].disabled)       // here a set flag means "can't be picked"
            return true;
        m_entry = pos;
        bool *netFlag = &g_netSession.m_liveWarningShown;
        if (pos == ENTRY_XBOX_LIVE && !*netFlag) {
            *netFlag = true;
            m_state = STATE_LIVE_WARNING;
            const unsigned short **strings = g_textBank->strings;
            const unsigned short *text = strings[TEXT_EUROPEAN_PLAYERS_WARNING];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_OK].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
            if (g_promptButtons[MSGBOX_OK].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_NONE, false);
            return true;
        }
        int player = g_game.input.acceptPad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        g_frontEndShared.m_pad = player;
        PlayFeStartSound();
        return true;
    }
    if (g_game.input.MenuUp(0)) {
        unsigned short pos = m_list.pos;
        if (pos != 0) {
            m_list.pos = pos - 1;
            return true;
        }
    }
    if (g_game.input.MenuDown(0)) {
        unsigned short pos = m_list.pos;
        if (pos + 1 < m_list.count)
            m_list.pos = pos + 1;
    }
    return true;
}

// FUNCTION: 0x000782c0
// Per-frame update (slot 0): the message about XBOX LIVE, or the menu.
void CB3MainMenuPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        switch (m_state) {
        case STATE_LIVE_WARNING:
            PollPrompt();
            return;
        case STATE_MENU:
            UpdateMenu();
            return;
        }
    }
}

// Per-movie tables of the movie screen (rdata 0x38FE70-0x38FFC0, 0x39DDF0-0x39E978, 0x39FB50), indexed by the
// movie's number within its kind; "mode" below is the kind of Play, KIND_. The movies are numbered as EFeMovie
// (app/feloader.h), kSpecialEventRegions holds the region (ERegion) that has the special event.
// kPlayTextSep must be defined in this file: the compiler must see in Play that it is not empty.
extern const int kSeriesFilms[5] = { 0x1B, 0x1C, 0x1D, 0x1E, 0x1F };             // 0x0038FE70 mode 6
extern const int kSeriesTitles[5] = { TEXT_COMPACT_UNLOCKED, TEXT_MUSCLE_UNLOCKED, TEXT_COUPE_UNLOCKED, TEXT_SPORTS_UNLOCKED, TEXT_SUPER_UNLOCKED };         // 0x0038FE84 mode 6: caption texts
extern const int kSpecialEventRegions[10] = { 1, 1, 1, 2, 2, 2, 0, 1, 0, 0 };              // 0x0038FE98 mode 3: the setup argument
extern const int kSpecialEventFilms[10] =                                              // 0x0038FEC0 mode 3
    { 0x23, 0x23, 0x23, 0x25, 0x25, 0x25, 0x24, 0x23, 0x24, 0x24 };
extern const int kPostcardFilms[10] =                                              // 0x0038FEE8 mode 4
    { 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F };
extern const int kSignatureFilms[20] =                                              // 0x0038FF10 mode 2
    { 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39,
      0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43 };
extern const int kTrophyFilms[4] = { 0x44, 0x45, 0x46, 0x47 };                   // 0x0038FF60 mode 1
extern const int kHeadlineFilms[10] =                                              // 0x0038FF70 mode 5
    { 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51 };
extern const int kUnlockedFilms[3] = { 0x20, 0x21, 0x22 };                         // 0x0038FF98 mode 8
extern const int kUnlockedTitles[3] = { TEXT_NONE, TEXT_NONE, TEXT_CREDITS };                       // 0x0038FFA4 mode 8: title texts
extern const int kUnlockedHelps[3] = { TEXT_NOW_WIN_GOLD_AFTER_RACE_TOUR, TEXT_NOW_WIN_GOLD_AFTER_CRASH_TOUR, TEXT_NONE };                       // 0x0038FFB0 mode 8: help texts
// 0x0038FFBC mode 5: a run of spaces between the two texts
extern const UTF16 kPlayTextSep[] = { ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 0 };
extern const int g_goalGroupTextIds[];           // 0x0039FB50 mode 1: title text
extern const int g_signatureTextIds[];          // 0x0039E978 mode 2: title text
extern const int g_headlineTextIds[];    // 0x0039DDF0
extern const int g_postcardTextIds[];    // 0x0039E8F8
extern const int g_headlineHelpTextIds[];         // 0x0039DE18 mode 5: the second text
extern const unsigned g_headlineCrashDamage[10];  // 0x0039DE4C
#define g_movieNumber IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (g_frontEnd+0x240: the film, an EFeMovie)

// Restarts the full-screen fader (g_widgetMgr.m_background) in `style`; the same block as playvideo.cpp's
// FeFaderBegin. The two layers must be read from g_widgetMgr.m_background, not through `fader`.
static __forceinline void FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = *w;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_frontEndShared.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = style;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
}

// FUNCTION: 0x000782f0 ?Play@CB3MoviePage@@QAE_NHH_N@Z
// Starts movie `movie` of `kind` (KIND_) on the movie screen (g_screenMgr.m_movie): makes it the current screen, stops the
// loader's movie, picks the title/help texts and fade time (seconds) of the kind, restarts the full-screen fader and
// sets up the caption widgets. canSkip = the player may skip the movie. The third of the unlocked films runs the credits.
bool CB3MoviePage::Play(int movie, int kind, bool canSkip)
{
    int  textId = TEXT_GET_READY_CAPITALS;                // no title text
    int  style = HEADING_PLAIN;
    bool show = true;
    int  number;                        // the movie's number; unset for a `kind` outside the cases, as in the game (0x7863B)
    SetCurrentScreen(this);
    m_keepMusic = false;
    if (g_movieState != MOVIESTATE_CLOSED && g_movieState != MOVIESTATE_OPENING) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovieSound();
    }
    m_fadeTime = krEventMovieSeconds;
    int arg = movie;                    // must stand after the m_fadeTime store
    // The film, title, text at the bottom and time of the kind.
    switch (kind) {
    case KIND_SERIES:
        textId = kSeriesTitles[movie];
        number = kSeriesFilms[movie];
        m_fadeTime = krIntroMovieSeconds;
        show = false;
        break;
    case KIND_TAKEDOWN_TARGET:
        textId = TEXT_TAKEDOWN_TARGET_ACHIEVED;
        style = HEADING_ICON_4;
        g_widgetMgr.m_helpBar.AwardPrepare(g_textBank->strings[g_goalGroupTextIds[movie]]);
        number = kTrophyFilms[movie];
        break;
    case KIND_SIGNATURE:
        textId = TEXT_SIGNATURE_TAKEDOWNS;
        style = HEADING_ICON_4;
        g_widgetMgr.m_helpBar.AwardPrepare(g_textBank->strings[g_signatureTextIds[movie]]);
        m_fadeTime = krClassTakedownMovieTimeInSeconds;
        number = kSignatureFilms[movie];
        break;
    case KIND_SPECIAL_EVENT:
        number = kSpecialEventFilms[movie];
        textId = TEXT_NEW_SPECIAL_EVENT;
        style = HEADING_ICON_1;
        arg = kSpecialEventRegions[movie];
        m_fadeTime = krHeadlineMoviePlayTime;
        break;
    case KIND_POSTCARD:
        textId = TEXT_SPECIAL_EVENT_POSTCARD;
        style = HEADING_ICON_1;
        g_widgetMgr.m_helpBar.AwardPrepare(g_textBank->strings[g_postcardTextIds[movie]]);
        number = kPostcardFilms[movie];
        break;
    case KIND_HEADLINE: {
        const UTF16 *name = g_textBank->strings[g_headlineTextIds[movie]];
        const UTF16 *format = g_textBank->strings[g_headlineHelpTextIds[movie]];
        textId = TEXT_NEW_CRASH_HEADLINE;
        style = HEADING_ICON_2;
        int need = g_headlineCrashDamage[movie];
        int len = WStrLen(name) + WStrLen(kPlayTextSep) + 0x42;
        UTF16 *dst = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += len;            // must stay `+=`, not `= dst + len`
        FormatInt(&need, dst, format);
        WStrCat(dst, kPlayTextSep);
        WStrCat(dst, name);
        g_widgetMgr.m_helpBar.SetHelpOne(dst, 0, krPopupTop);
        number = kHeadlineFilms[movie];
        break;
    }
    // The films of the regions are 0x23 Europe, 0x24 USA, 0x25 Far East: the first two the other way round than ETrackRegion.
    case KIND_CRASH_TOUR:
        textId = TEXT_BURNOUT_CRASH_TOUR;
        style = HEADING_ICON_2;
        number = 0x24;
        break;
    case KIND_REGION_CRASH: {
        textId = TEXT_BURNOUT_CRASH_TOUR;
        style = HEADING_ICON_2;
        if (movie < 2)
            movie = 1 - movie;
        number = movie + 0x23;
        break;
    }
    case KIND_REGION: {
        textId = TEXT_BURNOUT_WORLD_TOUR;
        style = HEADING_PLAIN;
        if (movie < 2)
            movie = 1 - movie;
        number = movie + 0x23;
        break;
    }
    case KIND_UNLOCKED_FILM:
        textId = kUnlockedTitles[movie];
        style = HEADING_PLAIN;
        number = kUnlockedFilms[movie];
        if (movie == 2) {
            m_keepMusic = true;
            m_fadeTime = -1.0f;
            show = false;
        } else if (!canSkip) {
            g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[kUnlockedHelps[movie]], 0, 80.0f);
        }
        break;
    }
    // The background with the film, "continue" if it can be skipped, else the text about the award, and the title.
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    FeFaderBegin(w, CB3BackgroundComponent::STYLE_PATTERN);
    w->Start(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    w->LayPattern();
    g_movieNumber = number;
    if (canSkip) {
        g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
        m_skippable = true;
    } else {
        g_widgetMgr.m_prompts.Prepare(0, PADARROW_UP_DOWN);
        m_skippable = false;
        if (show)
            g_widgetMgr.m_awardText.Setup(kind, arg);
    }
    if (m_keepMusic)
        g_widgetMgr.m_credits.Prepare(canSkip);
    if (textId == TEXT_GET_READY_CAPITALS || textId == TEXT_NONE)
        FeTitleSetStyle(&g_widgetMgr.m_heading, style);
    else
        g_widgetMgr.m_heading.SetText(style, g_textBank->strings[textId]);
    g_widgetMgr.m_promptBar.Refresh();
    m_phase = 0;
    m_streamReady = false;
    m_movieReady = false;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
