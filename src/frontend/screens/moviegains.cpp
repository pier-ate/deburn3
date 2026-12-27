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

// This screen's members: the two streams it plays (+4, +8).
struct CMovieGainsView
{
    void          *vptr;                // +0x00
    CAudioStream  *m_stream4;           // +0x04
    CAudioStream  *m_stream8;           // +0x08
};

template <class T> static inline T &At(void *base, int offset) { return *(T *)((char *)base + offset); }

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

// CMusicPlayer::SetMode (audio/musicplayer.h) with the default of the switch leaving at once: here old modes 0
// and > 5 go straight to the end.
static __forceinline bool StopMusicTrack(bool &restarted)
{
    CMusicPlayer &p = g_musicPlayer;
    if (p.m_state == 1)
        return false;
    p.StopAll();
    if (p.m_mode != 3) {
        if (p.IsIdle() || !p.IsReady()) {
            p.Restart();
            restarted = true;
        }
        if (p.m_noSongForMode)
            p.m_state = 11;
        else {
            p.PrepareSong();
            p.m_state = 0;
        }
    }
    return true;
}

static __forceinline void SetMusicMode(int mode)
{
    CMusicPlayer &p = g_musicPlayer;
    int old = p.m_mode;
    bool restarted = false;
    p.m_paused = 0;
    p.m_fade = g_menuMusicFadeScale;     // the music fade global (0x3EC930; written at 0x153BA5)
    g_musicOn = false;
    if (old == mode)
        return;

    p.m_mode = mode;
    switch (old) {
    case 1: if (!StopMusicTrack(restarted)) return; break;
    case 2: if (!StopMusicTrack(restarted)) return; break;
    case 3: if (!StopMusicTrack(restarted)) return; break;
    case 4: if (!StopMusicTrack(restarted)) return; break;
    case 5: if (!StopMusicTrack(restarted)) return; break;
    default: return;
    }
    if (p.m_mode == 4) {
        p.StopDjStream();
        if (!restarted && (!p.m_isBuiltIn || p.m_isIdle || !p.IsReady()))
            p.Restart();
        p.m_state = 0;
    }
}

// The car-unlock screen (this = CB3CarAwardPage at g_screenMgr+0x37D0 = 0x55CB60): Show is not a vtable slot.
// FlowStepA (flow/awards.cpp) declares the same one-method view.
struct CCarUnlockScreen
{
    bool Show(CgsID car, int colour, int kind);
};

// The stream view's third member: the 999 sentinel that says "streams not allocated yet".
struct CCarUnlockView
{
    void          *vptr;                // +0x00
    CAudioStream  *m_stream4;           // +0x04 intro stream
    CAudioStream  *m_stream8;           // +0x08 movie stream
    int            m_0c;                // +0x0C 999 once the streams are (re)allocated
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

extern const int g_carDescIds[NUM_CARS];    // 0x003A0508 (per car, the text bank id of its description)
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C

// FUNCTION: 0x00071000 ?Show@CCarUnlockScreen@@QAE_N_KHH@Z
// Shows the car-unlock screen: registers the movie gains once, switches the music to mode 3 and stops it,
// starts both unlock streams (intro bank song 1, movie bank song 0x21), then sets up the showroom car view
// (m_carView), the name help line, the description text and the fader.
bool CCarUnlockScreen::Show(CgsID car, int colour, int kind)
{
    CCarUnlockView *v = (CCarUnlockView *)this;
    if (!g_feGainsRegistered) {
        g_valueDB->m_registry.RegisterFloat("Intro Gain", s_movieGainData.group, &s_movieGainData.introGain, s_movieGainData.cfg,
                                            0, 0, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Movie Gain", s_movieGainData.group, &s_movieGainData.movieGain, s_movieGainData.cfg,
                                            0, 0, 0, 0);
        g_feGainsRegistered = true;
    }
    SetMusicMode(3);
    g_musicPlayer.Stop();
    if (v->m_0c != 999) {
        v->m_stream4 = 0;
        v->m_stream8 = 0;
        v->m_0c = 999;
    }
    if (!v->m_stream4)
        v->m_stream4 = g_audioStreamPool.Allocate();
    if (!v->m_stream8)
        v->m_stream8 = g_audioStreamPool.Allocate();
    do {
        g_soundMgr.Service();
    } while (!v->m_stream4->Play(s_movieGainData.bank, 1, 0));
    do {
        g_soundMgr.Service();
    } while (!v->m_stream8->Play(s_movieGainData.bank, 0x21, 0));

    if (g_feFade.m_screen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;

    int idx = FindCarIndex(car);
    int nameId = idx > -1 ? g_carNameIds[idx] : 0x4EA;
    int descId = 0x4EA;
    if (idx > -1)
        descId = g_carDescIds[idx];

    g_widgetMgr.m_carView.Prepare(true, 0);        // Open
    g_widgetMgr.m_carView.m_vehicle = car;
    g_widgetMgr.m_carView.m_colour = (char)colour;
    g_widgetMgr.m_carView.m_shotTime = 0.0f;
    g_widgetMgr.m_carView.m_shot = 0;
    g_widgetMgr.m_awardText.Setup(7, idx);
    g_widgetMgr.m_heading.SetText(kind, g_textBank->strings[descId]);

    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    g_widgetMgr.m_background.m_loadingShown = g_feFade.m_loading;
    g_widgetMgr.m_background.m_active = true;
    g_widgetMgr.m_background.m_0B = false;
    g_widgetMgr.m_background.m_style = 0xB;
    g_widgetMgr.m_background.m_fade = -1.0f;
    g_widgetMgr.m_background.m_fadeTime = -1.0f;
    g_widgetMgr.m_background.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    g_widgetMgr.m_background.m_handle = 0;
    CopyVec4(At<CVec4>(&g_widgetMgr.m_background, 0x10), g_feFade.m_white);   // 0x54FF40
    g_widgetMgr.m_background.FadeTo(-1.0f);
    g_widgetMgr.m_background.FadePatternTo(-1.0f);

    const unsigned short *help = g_textBank->strings[nameId];   // must stay a local
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
    g_widgetMgr.m_prompts.Prepare(0, 3);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x000714a0
// Per-frame update: plays the second stream while m_carView.m_0c is 0 and the first one after that; once the
// texts have run their time it shows the accept prompt, and accept leaves.
void CB3CarAwardPage::Update()
{
    CMovieGainsView *v = (CMovieGainsView *)this;
    if (!g_widgetMgr.m_carView.m_0c) {
        if (v->m_stream8) {
            v->m_stream8->Resume();
            v->m_stream8->m_volume = s_movieGainData.introGain;
        }
    } else {
        if (v->m_stream8)
            v->m_stream8->Stop();
        if (v->m_stream4) {
            v->m_stream4->Resume();
            v->m_stream4->m_volume = s_movieGainData.movieGain;
        }
    }
    if (g_feFade.m_phase == 5 && g_widgetMgr.m_awardText.m_time > At<float>(&g_widgetMgr.m_awardText, 0x74)) {
        CB3PromptsComponent &w = g_widgetMgr.m_prompts;
        unsigned __int64 bits = 0x10;
        if ((At<unsigned __int64>(&w, 0x10) & bits) != bits) {
            unsigned __int64 mask = At<unsigned __int64>(&w, 0x10);
            if (w.m_active)
                w.Release();
            w.Prepare(mask | bits, 3);
        }
        if (g_game.input.MenuAccept(0)) {
            g_feFade.m_result = 2;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            PlayFeStartSound();
        }
    }
}

// FUNCTION: 0x000715f0
// Leaving: stops and releases both streams and puts the music back to mode 1.
void CB3CarAwardPage::Release()
{
    CMovieGainsView *v = (CMovieGainsView *)this;
    v->m_stream4->Stop();
    v->m_stream4->Close();
    FreeStream(v->m_stream4);
    v->m_stream4 = 0;
    v->m_stream8->Stop();
    v->m_stream8->Close();
    FreeStream(v->m_stream8);
    v->m_stream8 = 0;
    SetMusicMode(1);
}
