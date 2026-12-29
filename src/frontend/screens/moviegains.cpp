// The car-unlock screen (CB3CarAwardPage, g_screenMgr+0x37D0): the new car turning in the showroom, with its name, its
// description and two sound streams, an intro and the sound under the car.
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
inline float UnplacedConstants189(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "cg1/audiostream.h"
#include "audio/soundmgr.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/helpbar.h"
#include "camera/cartables.h"
#include "core/valuedb.h"
#include "core/textbank.h"
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C (the single help entry)


// The stream pool's Free (0x1CE180), inlined here.
static __forceinline void FreeStream(CAudioStream *stream)
{
    for (int i = 0; i < g_audioStreamPool.m_count; i++) {
        if (&g_audioStreamPool.m_streams[i] == stream) {
            g_audioStreamPool.m_streams[i].m_inUse = false;
            return;
        }
    }
}

// CMusicPlayer::SetMode (audio/musicplayer.h) with the default of the switch leaving at once: here the old modes
// NONE and CRASH go straight to the end.
static __forceinline bool StopMusicTrack(bool &restarted)
{
    CMusicPlayer &p = g_musicPlayer;
    if (p.m_state == MUSICSTATE_START_SONG)
        return false;
    p.StopAll();
    if (p.m_mode != MUSICMODE_SILENT) {
        if (p.NeedsNewSong() || !p.IsSongAllowed()) {
            p.ChooseNextSong();
            restarted = true;
        }
        if (p.m_noSongForMode)
            p.m_state = MUSICSTATE_NO_SONG;
        else {
            p.PrepareSong();
            p.m_state = MUSICSTATE_WAIT_SONG;
        }
    }
    return true;
}

static __forceinline void SetMusicMode(int mode)
{
    CMusicPlayer &p = g_musicPlayer;
    int old = p.m_mode;
    bool restarted = false;
    p.m_inRace = 0;
    p.m_fade = g_menuMusicFadeScale;     // the music fade global (0x3EC930; written at 0x153BA5)
    g_musicOn = false;
    if (old == mode)
        return;

    p.m_mode = mode;
    switch (old) {
    case MUSICMODE_MENU:     if (!StopMusicTrack(restarted)) return; break;
    case MUSICMODE_MENU_2:   if (!StopMusicTrack(restarted)) return; break;
    case MUSICMODE_SILENT:   if (!StopMusicTrack(restarted)) return; break;
    case MUSICMODE_PRE_RACE: if (!StopMusicTrack(restarted)) return; break;
    case MUSICMODE_RACE:     if (!StopMusicTrack(restarted)) return; break;
    default: return;
    }
    if (p.m_mode == MUSICMODE_PRE_RACE) {
        p.StopDjStream();
        if (!restarted && (!p.m_isBuiltIn || p.m_needsNewSong || !p.IsSongAllowed()))
            p.ChooseNextSong();
        p.m_state = MUSICSTATE_WAIT_SONG;
    }
}

// The car-unlock screen (this = CB3CarAwardPage at g_screenMgr+0x37D0 = 0x55CB60): Show is not a vtable slot.
// ShowNextAwardTakedowns (flow/awards.cpp) declares the same one-method view.
struct CCarUnlockScreen
{
    bool Show(CgsID car, int colour, int headingStyle);
};

// ONLY-MATCHING: Show must copy the colour through this helper, and CVec4::operator= (0x116A0) must stay a call here,
// which the pragma ensures.
#pragma inline_depth(0)
static inline void CopyVec4(CVec4 &dst, const CVec4 &src) { dst = src; }
#pragma inline_depth()

// The screen's .data at 0x3EAF44: the audio bank and the two registered gains.
struct SMovieGainData
{
    const char *bank;                   // 0x3EAF44
    float       introGain;              // 0x3EAF48
    float       movieGain;              // 0x3EAF4C
    const char *cfg;                    // 0x3EAF50
    const char *group;                  // 0x3EAF54
};
SMovieGainData s_movieGainData = { "ovid\\movie.xwb", 0.5f, 0.5f, "../export/ValueDB/Sound/Movie.cfg", "Sound/Front End" };  // 0x3EAF44
bool g_feGainsRegistered = false;       // 0x004A1D45 (g_showAllAwards+1: the two gains are registered once)

extern const int g_carEarnedTitleIds[NUM_CARS];    // 0x003A0508 (per car, the title of its award: "SERIES UNLOCK" ..)

// FUNCTION: 0x00071000 ?Show@CCarUnlockScreen@@QAE_N_KHH@Z
// Shows the car-unlock screen: registers the movie gains once, silences the music,
// starts both streams (songs 1 and 0x21 of the movie bank), then sets up the showroom car view
// (m_carView), the award's title, what it is for as the help text ("AWARDED AT START OF COMPACT SERIES") and the
// background. `headingStyle`: HEADING_.
bool CCarUnlockScreen::Show(CgsID car, int colour, int headingStyle)
{
    CB3CarAwardPage *v = (CB3CarAwardPage *)this;
    if (!g_feGainsRegistered) {
        g_valueDB->m_registry.RegisterFloat("Intro Gain", s_movieGainData.group, &s_movieGainData.introGain, s_movieGainData.cfg,
                                            0, 0, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Movie Gain", s_movieGainData.group, &s_movieGainData.movieGain, s_movieGainData.cfg,
                                            0, 0, 0, 0);
        g_feGainsRegistered = true;
    }
    // The sound: no music, two streams for the intro and for the car.
    SetMusicMode(MUSICMODE_SILENT);
    g_musicPlayer.Stop();
    if (v->m_streamsInit != 999) {
        v->m_stream = 0;
        v->m_introStream = 0;
        v->m_streamsInit = 999;
    }
    if (!v->m_stream)
        v->m_stream = g_audioStreamPool.Allocate();
    if (!v->m_introStream)
        v->m_introStream = g_audioStreamPool.Allocate();
    do {
        g_soundMgr.Service();
    } while (!v->m_stream->Play(s_movieGainData.bank, 1, 0));
    do {
        g_soundMgr.Service();
    } while (!v->m_introStream->Play(s_movieGainData.bank, 0x21, 0));

    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;

    int carIndex = FindCarIndex(car);
    int reasonId = carIndex > -1 ? g_carEarnedTextIds[carIndex] : TEXT_UNKNOWN_TRACK_CAPITALS;
    int titleId = TEXT_UNKNOWN_TRACK_CAPITALS;
    if (carIndex > -1)
        titleId = g_carEarnedTitleIds[carIndex];

    // The car in the showroom, the text about it and the backdrop.
    g_widgetMgr.m_carView.Prepare(true, 0);        // Open
    g_widgetMgr.m_carView.m_vehicle = car;
    g_widgetMgr.m_carView.m_colour = (char)colour;
    g_widgetMgr.m_carView.m_shotTime = 0.0f;
    g_widgetMgr.m_carView.m_shot = 0;
    g_widgetMgr.m_awardText.Setup(CB3MoviePage::KIND_CAR, carIndex);
    g_widgetMgr.m_heading.SetText(headingStyle, g_textBank->strings[titleId]);

    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    g_widgetMgr.m_background.m_loadingShown = g_frontEndShared.m_loading;
    g_widgetMgr.m_background.m_active = true;
    g_widgetMgr.m_background.m_0B = false;
    g_widgetMgr.m_background.m_style = CB3BackgroundComponent::STYLE_BARS;
    g_widgetMgr.m_background.m_fade = -1.0f;
    g_widgetMgr.m_background.m_fadeTime = -1.0f;
    g_widgetMgr.m_background.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 0x10;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    g_widgetMgr.m_background.m_picture = 0;
    CopyVec4(g_widgetMgr.m_background.m_movieColour, g_frontEndShared.m_white);
    g_widgetMgr.m_background.FadeTo(-1.0f);
    g_widgetMgr.m_background.FadePatternTo(-1.0f);

    const unsigned short *help = g_textBank->strings[reasonId];   // must stay a local
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
    g_widgetMgr.m_prompts.Prepare(0, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x000714a0
// Per-frame update: plays the intro's stream while m_carView.m_introDone is 0 and the other one after that; once the
// texts have run their time it shows the accept prompt, and accept leaves.
void CB3CarAwardPage::Update()
{
    CB3CarAwardPage *v = this;
    if (!g_widgetMgr.m_carView.m_introDone) {
        if (v->m_introStream) {
            v->m_introStream->Resume();
            v->m_introStream->m_volume = s_movieGainData.introGain;
        }
    } else {
        if (v->m_introStream)
            v->m_introStream->Stop();
        if (v->m_stream) {
            v->m_stream->Resume();
            v->m_stream->m_volume = s_movieGainData.movieGain;
        }
    }
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN && g_widgetMgr.m_awardText.m_time > g_widgetMgr.m_awardText.m_length) {
        CB3PromptsComponent &w = g_widgetMgr.m_prompts;
        unsigned __int64 bits = HINT_CONTINUE;
        if ((w.m_prompts & bits) != bits) {
            unsigned __int64 mask = w.m_prompts;
            if (w.m_active)
                w.Release();
            w.Prepare(mask | bits, PADARROW_UP_DOWN);
        }
        if (g_game.input.MenuAccept(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_2;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            PlayFeStartSound();
        }
    }
}

// FUNCTION: 0x000715f0
// Leaving: stops and releases both streams and goes back to the menu music.
void CB3CarAwardPage::Release()
{
    CB3CarAwardPage *v = this;
    v->m_stream->Stop();
    v->m_stream->Close();
    FreeStream(v->m_stream);
    v->m_stream = 0;
    v->m_introStream->Stop();
    v->m_introStream->Close();
    FreeStream(v->m_introStream);
    v->m_introStream = 0;
    SetMusicMode(MUSICMODE_MENU);
}
