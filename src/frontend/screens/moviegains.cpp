// Front-end screen C_vt_003ABFF4 (g_screenMgr+0x37D0), the movie / music-gain screen
// (config/tu_split.csv, 0x71000-0x717B0: headers H1 H2 H3 H5 H4 H6). Slot0 (0x714A0) and Slot1 (0x715F0).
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 189 of config/xcu/header_profiles.csv).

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
#include "frontend/C_vt_003AB4C0.h"
#include "camera/cartables.h"
#include "core/valuedb.h"
#include "core/textbank.h"
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C (the single help entry)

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

// CMusicPlayer::SetMode (audio/musicplayer.h) with the default of the switch leaving at once: here the
// game's jump table sends old modes 0 and > 5 straight to the end (MERGE ITEM: add `default: return;`).
static __forceinline bool StopMusicTrack(bool &restarted)
{
    CMusicPlayer &p = g_musicPlayer;
    if (p.m_state == 1)
        return false;
    p.Func_155330();
    if (p.m_mode != 3) {
        if (p.IsIdle() || !p.IsReady()) {
            p.Restart();
            restarted = true;
        }
        if (p.m_d0)
            p.m_state = 11;
        else {
            p.Func_153230();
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
    p.m_fade = g_sfxScaleC;     // esc632: the music fade global (game movss [0x3EC930]; written at 0x153BA5), not 0.455f
    g_musicFlag_40FBAE = false;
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
        p.Func_1552E0();
        if (!restarted && (!p.m_538 || p.m_566 || !p.IsReady()))
            p.Restart();
        p.m_state = 0;
    }
}

// The car-unlock screen (this = C_vt_003ABFF4 at g_screenMgr+0x37D0 = 0x55CB60): Show is not a vtable slot.
// FlowStepA (flow_003.cpp) declares the same one-method view. The original returns true (mov al,1).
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

// A call-free helper for the CVec4 copy: the aligned temporary of operator= stays out of Show's own body
// (R11/esc43: it re-homes the EBX `this` of Stop 0x153310 and others onto the stack).
// The game calls CVec4::operator= (0x116A0) out of line here: inline_depth(0) inside the helper keeps the
// operator a call while the helper itself inlines (esc254 from ddc; as ClearRow's OnlineCopyColour).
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
bool g_feGainsRegistered = false;       // 0x004A1D45 (g_fe_4A1D44+1: the two gains are registered once)

extern const int g_carDescIds[NUM_CARS];    // 0x003A0508 (per car, the text bank id of its description)
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C

// FUNCTION: 0x00071000 ?Show@CCarUnlockScreen@@QAE_N_KHH@Z
// (esc254 from ddc 128 -> 19: CopyVec4 under #pragma inline_depth(0) gives the game's out-of-line CVec4::operator=
// 0x116A0 call and its sub esp,0x14 frame, nameId as a ternary, lo/hi read before the widget stores; esc328 19 -> MATCH,
// harness stand-ins only: Setup 0xB8850 in the esc127 store form (eax/ecx/edx, caller-pop), Func_BFCB0 with two
// locals in ESI/EDI so `this` arrives in EBX, Func_BA1C0 using `this` twice (it went to the stack) and the
// AudioBeginFrame/AudioEndFrame stand-ins given distinct bodies (they folded into one address))
// Shows the car-unlock screen: registers the movie gains once, switches the music to mode 3 and stops it,
// starts both unlock streams (intro bank song 1, movie bank song 0x21), then sets up the showroom car view
// (m_w60C0), the name help line, the description text and the fader.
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
        g_feFade.m_19fd = false;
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

    g_widgetMgr.m_w60C0.Func_BFCB0(true, 0);        // Open
    g_widgetMgr.m_w60C0.m_vehicle = car;
    g_widgetMgr.m_w60C0.m_a0 = (char)colour;
    g_widgetMgr.m_w60C0.m_ec = 0.0f;
    g_widgetMgr.m_w60C0.m_e8 = 0;
    g_widgetMgr.m_w6868.Setup(7, idx);
    g_widgetMgr.m_w0A98.SetText(kind, g_textBank->strings[descId]);

    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    g_widgetMgr.m_w0000.m_64 = g_feFade.m_19fd;
    g_widgetMgr.m_w0000.m_active = true;
    g_widgetMgr.m_w0000.m_0B = false;
    g_widgetMgr.m_w0000.m_style = 0xB;
    g_widgetMgr.m_w0000.m_fade = -1.0f;
    g_widgetMgr.m_w0000.m_fadeTime = -1.0f;
    g_widgetMgr.m_w0000.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    g_widgetMgr.m_w0000.m_handle = 0;
    CopyVec4(At<CVec4>(&g_widgetMgr.m_w0000, 0x10), g_feFade.m_white);   // 0x54FF40 (the game calls CVec4::operator= 0x116A0 out of line here)
    g_widgetMgr.m_w0000.FadeTo(-1.0f);
    g_widgetMgr.m_w0000.Func_BA1C0(-1.0f);

    const unsigned short *help = g_textBank->strings[nameId];   // esc142 help-bar form
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.text = help;
    g_fe_46889C.list.count = 1;
    g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);
    g_widgetMgr.m_w0D80.Func_D4700(0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// FUNCTION: 0x000714a0
void C_vt_003ABFF4::Slot0()
{
    CMovieGainsView *v = (CMovieGainsView *)this;
    if (!g_widgetMgr.m_w60C0.m_0c) {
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
    if (g_feFade.m_phase == 5 && g_widgetMgr.m_w6868.m_time > At<float>(&g_widgetMgr.m_w6868, 0x74)) {
        CB3PromptsComponent &w = g_widgetMgr.m_w0D80;
        unsigned __int64 bits = 0x10;
        if ((At<unsigned __int64>(&w, 0x10) & bits) != bits) {
            unsigned __int64 mask = At<unsigned __int64>(&w, 0x10);
            if (w.m_active)
                w.Release();
            w.Func_D4700(mask | bits, 3);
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
void C_vt_003ABFF4::Slot1()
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
