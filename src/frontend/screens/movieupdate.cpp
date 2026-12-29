// The per-frame update of the movie screen (CB3MoviePage): load, fade in, play until skipped or done, leave. The film is
// started by CB3MoviePage::Play (mainmenuupdate.cpp). m_keepMusic is set only for the credits, whose music plays on.
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "audio/musicplayer.h"

// Update must make these three calls through the helpers: called directly, functions further down (CMovieFrame::Create
// 0x1C9200, FindSound 0x1C9E50, StartButtonPressed 0x179D0) take their parameters in other registers.
static __forceinline bool MovieStreamReady()
{
    return g_frontEnd.OpenMovieFile();
}

static __forceinline void MovieSkipSound()
{
    g_sfx.PlaySelect();
}

static __forceinline bool MovieAccept()
{
    return g_game.input.MenuAccept(0) || g_game.input.StartButtonPressed(true, 0);
}

// ONLY-MATCHING: gives Update its 16-byte aligned stack frame.
static __forceinline void MovieFaderFrame()
{
    CONV_ALIGN16_OBJ();
}

// FUNCTION: 0x000787c0 ?Update@CB3MoviePage@@UAEXXZ
// Per-frame update: load the movie, show it, play, leave at its end (RESULT_DONE_2) or when skipped (RESULT_DONE_0).
void CB3MoviePage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;

    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    switch (m_phase) {
    case PHASE_LOAD:
        if (!m_keepMusic)
            g_musicPlayer.SetModeReread(MUSICMODE_SILENT);
        if (!m_movieReady)
            m_movieReady = g_frontEnd.OpenMovieSound();
        else if (!m_streamReady)
            m_streamReady = MovieStreamReady();
        if (m_streamReady && m_movieReady)
            m_phase = PHASE_SHOW;
        break;

    // The film in the background, between two bars.
    case PHASE_SHOW: {
        fader.m_active = false;
        fader.Close();
        int parent = g_frontEndShared.m_spritePool.m_rootNode;
        int layer = g_widgetMgr.m_background.m_layer;
        int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
        int upperLayer = g_widgetMgr.m_background.m_layer + 2;
        fader.m_loadingShown = g_frontEndShared.m_loading;
        fader.m_fadeTime = -1.0f;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = CB3BackgroundComponent::STYLE_FADING_MOVIE;
        fader.m_68 = false;
        g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 0x10;
        g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
        fader.m_movieStarted = true;
        fader.m_movieLoaded = true;
        fader.m_fade = 0.0f;
        fader.m_picture = g_frontEndShared.m_spritePool.Alloc(parent, layer);
        MovieFaderFrame();
        CVec2 size(g_feBackgroundWidth, 352.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 64.0f);
        SetupMovieSprite(fader.m_picture, &anchor, &g_frontEndShared.m_white, &pivot, &size, &g_frontEnd.m_movie);
        fader.FadeTo(-1.0f);
        fader.LayPattern();
        fader.m_fadeTime = m_fadeTime;
        m_phase = PHASE_PLAY;
        break;
    }

    // Until a button, the end of the film or, with the credits, their end.
    case PHASE_PLAY:
        if (!g_frontEnd.m_movie.m_finished) {
            if (MovieAccept() && m_skippable) {
                MovieSkipSound();
                m_phase = PHASE_SKIPPED;
                return;
            }
            if (!m_keepMusic)
                return;
            if (!g_widgetMgr.m_credits.IsDone())
                return;
        }
        m_phase = PHASE_ENDED;
        break;

    // The normal background again, the menu music, and leave.
    case PHASE_ENDED:
    case PHASE_SKIPPED: {
        fader.m_active = false;
        fader.Close();
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovieSound();
        g_musicPlayer.SetMode(MUSICMODE_MENU);
        int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
        int upperLayer = g_widgetMgr.m_background.m_layer + 2;
        fader.m_loadingShown = g_frontEndShared.m_loading;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = CB3BackgroundComponent::STYLE_PATTERN;
        fader.m_fade = -1.0f;
        fader.m_fadeTime = -1.0f;
        fader.m_68 = false;
        g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 0x10;
        g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
        fader.Start(CB3BackgroundComponent::STYLE_DARK_MOVIE);
        fader.LayPattern();
        // Each arm must do all of its own stores, in this order.
        if (m_phase == PHASE_ENDED) {
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_timer = 0.0f;
            g_frontEndShared.m_progress = 0.0f;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_2;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
        } else {
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_timer = 0.0f;
            g_frontEndShared.m_progress = 0.0f;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
        }
        break;
    }
    }
}
