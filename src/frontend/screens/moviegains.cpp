// Front-end screen C_vt_003ABFF4 (g_screenMgr+0x37D0), the movie / music-gain screen
// (config/tu_split.csv, 0x71000-0x717B0: headers H1 H2 H3 H5 H4 H6). Slot0 (0x714A0) and Slot1 (0x715F0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "cg1/audiostream.h"
#include "audio/soundmgr.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"

// This screen's members: the two streams it plays (+4, +8).
struct CMovieGainsView
{
    void          *vptr;                // +0x00
    CAudioStream  *m_stream4;           // +0x04
    CAudioStream  *m_stream8;           // +0x08
};

template <class T> static inline T &At(void *base, int offset) { return *(T *)((char *)base + offset); }

// FUNCTION: 0x000714a0 (NONMATCHING the 64-bit mask's high dword (+0x14) is loaded up front into EDI and copied to EAX before the push; the game loads it after the m_active byte and pushes EDI directly (2 bytes); rest identical; tried: 64-bit mask local, two 32-bit halves (folds the hi&0 test away))
void C_vt_003ABFF4::Slot0()
{
    CMovieGainsView *v = (CMovieGainsView *)this;
    if (!g_widgetMgr.m_w60C0.m_0c) {
        if (v->m_stream8) {
            v->m_stream8->Resume();
            v->m_stream8->m_volume = 0.5f;
        }
    } else {
        if (v->m_stream8)
            v->m_stream8->Stop();
        if (v->m_stream4) {
            v->m_stream4->Resume();
            v->m_stream4->m_volume = 0.5f;
        }
    }
    if (g_feScreenPhase == 5 && g_widgetMgr.m_w6868.m_time > At<float>(&g_widgetMgr.m_w6868, 0x74)) {
        C_vt_003AB5D0 &w = g_widgetMgr.m_w0D80;
        unsigned __int64 mask = At<unsigned __int64>(&w, 0x10);
        unsigned __int64 bits = 0x10;
        if ((mask & bits) != bits) {
            if (w.m_active)
                w.Release();
            mask |= bits;
            w.Func_D4700((unsigned)mask, (int)(mask >> 32), 3);
        }
        if (g_race.input.MenuAccept(0))
            BeginScreenExit(false);
    }
}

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
    p.m_fade = 0.455f;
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
