// The per-frame update of the movie screen (CB3MoviePage): load, fade in, play until skipped or done, leave.
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "audio/musicplayer.h"

// Update must make these three calls through the helpers: called directly, functions further down (CMovieFrame::Create
// 0x1C9200, FindSound 0x1C9E50, StartButtonPressed 0x179D0) take their parameters in other registers.
static __forceinline bool MovieStreamReady()
{
    return g_frontEnd.StreamReady();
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
// Per-frame update: 0 load the movie, 1 fade in, 2 play, 3 leave at its end (result 2), 4 leave when skipped (result 0).
void CB3MoviePage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;

    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    switch (m_phase) {
    case 0:
        if (!m_keepMusic)
            g_musicPlayer.SetModeReread(3);
        if (!m_movieReady)
            m_movieReady = g_frontEnd.LoadMovie();
        else if (!m_streamReady)
            m_streamReady = MovieStreamReady();
        if (m_streamReady && m_movieReady)
            m_phase = 1;
        break;

    case 1: {
        fader.m_active = false;
        fader.Close();
        int texture = g_feFade.m_texDict.m_textureId;
        int layer = g_widgetMgr.m_background.m_layer;
        int lo = g_widgetMgr.m_background.m_layer + 1;
        int hi = g_widgetMgr.m_background.m_layer + 2;
        fader.m_loadingShown = g_feFade.m_loading;
        fader.m_fadeTime = -1.0f;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = 10;
        fader.m_68 = false;
        g_feFade.m_texDict.m_layers[hi].mode = 0x10;
        g_feFade.m_texDict.m_layers[lo].mode = 8;
        fader.m_movieStarted = true;
        fader.m_movieLoaded = true;
        fader.m_fade = 0.0f;
        fader.m_picture = g_feFade.m_texDict.Alloc(texture, layer);
        MovieFaderFrame();
        CVec2 size(g_feBackgroundWidth, 352.0f);
        CVec2 pivot(0.0f, 0.0f);
        CVec2 anchor(0.0f, 64.0f);
        SetupMovieSprite(fader.m_picture, &anchor, &g_feFade.m_white, &pivot, &size, &g_frontEnd.m_movie);
        fader.FadeTo(-1.0f);
        fader.LayPattern();
        fader.m_fadeTime = m_fadeTime;
        m_phase = 2;
        break;
    }

    case 2:
        if (!g_frontEnd.m_movie.m_finished) {
            if (MovieAccept() && m_skippable) {
                MovieSkipSound();
                m_phase = 4;
                return;
            }
            if (!m_keepMusic)
                return;
            if (!g_widgetMgr.m_credits.IsDone())
                return;
        }
        m_phase = 3;
        break;

    case 3:
    case 4: {
        fader.m_active = false;
        fader.Close();
        g_frontEnd.CloseMovie();
        g_frontEnd.StopMovie();
        g_musicPlayer.SetMode(1);
        int lo = g_widgetMgr.m_background.m_layer + 1;
        int hi = g_widgetMgr.m_background.m_layer + 2;
        fader.m_loadingShown = g_feFade.m_loading;
        fader.m_active = true;
        fader.m_0B = false;
        fader.m_style = 4;
        fader.m_fade = -1.0f;
        fader.m_fadeTime = -1.0f;
        fader.m_68 = false;
        g_feFade.m_texDict.m_layers[hi].mode = 0x10;
        g_feFade.m_texDict.m_layers[lo].mode = 8;
        fader.Start(0);
        fader.LayPattern();
        // Each arm must do all of its own stores, in this order.
        if (m_phase == 3) {
            g_feFade.m_startFlag = false;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            g_feFade.m_timer = 0.0f;
            g_feFade.m_progress = 0.0f;
            g_feFade.m_result = 2;
            g_feFade.m_pad = g_game.input.acceptPad;
        } else {
            g_feFade.m_startFlag = false;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            g_feFade.m_timer = 0.0f;
            g_feFade.m_progress = 0.0f;
            g_feFade.m_result = 0;
            g_feFade.m_pad = g_game.input.acceptPad;
        }
        break;
    }
    }
}
