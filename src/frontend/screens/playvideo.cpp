// The screen that plays a film (CB3PlayVideoPage, g_screenMgr+0x37F8, 0x55CB88): the logos and the title film at the start, and
// the training films:
//  - with TEXT_NONE the film fills the screen;
//  - with any other text ("RACE TRAINING", "CRASH TRAINING") the film is 352 lines high, with the text as heading.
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
inline float UnplacedConstants235(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "frontend/fescreen.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/femisc.h"
#include "app/feloader.h"
#include "audio/musicplayer.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "core/textbank.h"

#define g_movieNumber IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248 (g_frontEnd+0x240: the film, an index into the names in app/feloadtask.cpp)
#define g_acceptPad IN_OBJECT(g_game, 0x7ba4, signed char *)  // 0x004AED44 (g_game+0x7BA4: g_game.input.acceptPad)
extern const float krBackgroundMenuExtentY;     // 0x0056FDE8 (background.cpp's copy of the screen height)

// Update must call StartButtonPressed through this helper: called directly, it takes its parameters in other registers.
static __forceinline bool NoticeAccept()
{
    return g_game.input.MenuAccept(0) || g_game.input.StartButtonPressed(true, 0);
}

// Opens the background (g_widgetMgr.m_background) in `style`, STYLE_, without its pictures; returns its lowest layer. The first
// lines of CB3BackgroundComponent::Open, which the movie screen (0x782F0, 0x787C0) and the awards (0x64BD0) have written out too.
// The layers must be read from g_widgetMgr.m_background, not through `w`.
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();     // ONLY-MATCHING: 16-aligns the caller's stack
    int layer = g_widgetMgr.m_background.m_layer;
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    w->m_loadingShown = g_frontEndShared.m_loading;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = style;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    return layer;
}

// FUNCTION: 0x00086f70 ?Show@CB3PlayVideoPage@@
// Becomes the current screen and chooses film number `film` (FEMOVIE_); Update loads and plays it. textId: the heading,
// TEXT_NONE for a film over the whole screen; `canSkip`: a button may end the film; `seconds`: its length. Returns true.
// The backdrop's rectangle must be float pairs, not CVec2, and its texture must be read before FeFaderBegin.
bool CB3PlayVideoPage::Show(int textId, int film, bool canSkip, float seconds)
{
    CB3PlayVideoPage *s = this;
    SetCurrentScreen(this);
    if (g_movieState != MOVIESTATE_CLOSED && g_movieState != MOVIESTATE_OPENING) {
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovieSound();
    }
    g_movieNumber = film;
    s->m_step = STEP_LOAD;
    s->m_canSkip = canSkip;
    s->m_streaming = false;
    s->m_loaded = false;
    bool message = textId != TEXT_NONE;
    s->m_message = message;
    s->m_length = seconds;
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    if (message) {
        g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[textId]);
        g_widgetMgr.m_promptBar.Refresh();
        FeFaderBegin(w, CB3BackgroundComponent::STYLE_PATTERN);
        w->Start(CB3BackgroundComponent::STYLE_DARK_MOVIE);
        w->LayPattern();
        if (s->m_canSkip)
            g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
    } else {
        // A black screen with the loading bar, until the film begins.
        int tex = g_frontEndShared.m_spritePool.m_rootNode;
        int layer = FeFaderBegin(w, CB3BackgroundComponent::STYLE_BLACK);
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(tex, layer);
        w->m_picture = spr;
        float size[2] = { g_feBackgroundWidth, krBackgroundMenuExtentY };
        float pivot[2] = { 0.0f, 0.0f };
        float anchor[2] = { 0.0f, 0.0f };
        spr->SetupRect((CVec2 *)anchor, (CVec2 *)pivot, (CVec2 *)size, &g_frontEndShared.m_black);
        g_widgetMgr.m_loadingBar.Prepare(0);
    }
    return true;
}

// Update must call OpenMovieFile (0x151D0) through this helper: called directly, CMovieFrame::Create (0x1C9200) below it
// takes its parameters in other registers.
static __forceinline bool VideoStreamReady()
{
    return g_frontEnd.OpenMovieFile();
}

static __forceinline void NoticeAcceptCue()
{
    g_sfx.PlaySelect();
}

// FUNCTION: 0x000871d0 ?Update@CB3PlayVideoPage@@UAEXXZ
// Per-frame step while the screen is shown: stops the front-end music and waits for the movie
// to load and its stream to start; shows it (a training film between two bars, 352 lines high) or, for a film
// over the whole screen, without anything around it; waits for the film's end, or for a button if Show allowed
// it; closes the film and leaves with RESULT_DONE_2 after the end, RESULT_DONE_0 after a button, at once and without a fade.
// The equal stores in both result arms at the end, and their order, must stay.
void CB3PlayVideoPage::Update()
{
    CB3PlayVideoPage *s = this;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CB3BackgroundComponent *w = &g_widgetMgr.m_background;
    switch (s->m_step) {
    case STEP_LOAD:
        g_musicPlayer.SetModeReread(MUSICMODE_NONE);
        if (!s->m_loaded)
            s->m_loaded = g_frontEnd.OpenMovieSound();
        else if (!s->m_streaming)
            s->m_streaming = VideoStreamReady();
        if (s->m_streaming && s->m_loaded)
            s->m_step = STEP_SHOW;
        return;
    case STEP_SHOW:
        w->m_active = false;
        w->Close();
        if (s->m_message) {
            int textureId = g_frontEndShared.m_spritePool.m_rootNode;
            int layer = FeFaderBegin(w, CB3BackgroundComponent::STYLE_FADING_MOVIE);
            w->m_movieStarted = true;
            w->m_movieLoaded = true;
            w->m_fade = 0.0f;
            CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(textureId, layer);
            w->m_picture = spr;
            CVec2 size(g_feBackgroundWidth, 352.0f);
            CVec2 pivot(0.0f, 0.0f);
            CVec2 anchor(0.0f, 64.0f);
            SetupMovieSprite(spr, &anchor, &g_frontEndShared.m_white, &pivot, &size, &g_frontEnd.m_movie);
            w->FadeTo(-1.0f);
            w->LayPattern();
            w->m_fadeTime = s->m_length;
        } else {
            g_widgetMgr.m_loadingBar.Release();
            w->Open(CB3BackgroundComponent::STYLE_FULL_MOVIE);
        }
        s->m_step = STEP_PLAY;
        return;
    case STEP_PLAY:
        if (g_frontEnd.m_movie.m_finished) {
            s->m_step = STEP_ENDED;
            return;
        }
        if (NoticeAccept() && s->m_canSkip) {
            // The logos and the title film (number 0) end without a sound.
            int film = g_movieNumber;
            if (film != 0 && film != FEMOVIE_LOGOS_DUTCH && film != FEMOVIE_LOGOS_ENGLISH && film != FEMOVIE_LOGOS_FRENCH &&
                film != FEMOVIE_LOGOS_GERMAN && film != FEMOVIE_LOGOS_ITALIAN && film != FEMOVIE_LOGOS_JAPANESE &&
                film != FEMOVIE_LOGOS_SPANISH && film != FEMOVIE_LOGOS_SWEDISH && film != FEMOVIE_LOGO_MAKERS)
                NoticeAcceptCue();
            s->m_step = STEP_SKIPPED;
        }
        return;
    case STEP_ENDED:
    case STEP_SKIPPED:
        w->m_active = false;
        w->Close();
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovieSound();
        w->Open(CB3BackgroundComponent::STYLE_BLACK);
        if (s->m_step == STEP_ENDED) {
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_timer = 0.0f;     // must be set before m_progress
            g_frontEndShared.m_progress = 0.0f;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_2;
            g_frontEndShared.m_pad = g_acceptPad;
        } else {
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_timer = 0.0f;
            g_frontEndShared.m_progress = 0.0f;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
            g_frontEndShared.m_pad = g_acceptPad;
        }
        return;
    }
}
