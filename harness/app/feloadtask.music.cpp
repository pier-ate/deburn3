// Stand-ins for CB3FrontEnd::StopMovieSound (0x152E0) and CB3FrontEnd::Release (0x14D80): the music-player methods the
// inlined CMusicPlayer::SetMode calls (shaped like harness/frontend/flow/training.music.cpp; g_musicPlayer
// itself is in the driver), the stream and voice pools, and the RenderWare stream state call.
#include "audio/musicplayer.h"
#include "audio/soundmgr.h"
#include "audio/trackaudio.h"
#include "cg1/audiostream.h"
#include "common/conv.h"
#include "common/pin.h"

float g_menuMusicFadeScale = 0.455f, g_eventMusicFadeScale = 0.6f;     // 0x3EC930/4 (.data; SetMode's fades)
static unsigned __int64 g_fmMusic73A190;
struct SFmPreset { int v[0x16]; };
static SFmPreset g_fmPreset;
static bool g_fmFlagA, g_fmFlagB;
static int g_fmRaceCheck;
static bool FmRaceCheck() { return g_fmRaceCheck == 3; }
static void (*volatile g_fmFp)();
static volatile int g_fmSink, g_fmSink2, g_fmSink3, g_fmSink4;

// 0x153A20 (this in EAX)
bool CMusicPlayer::NeedsNewSong()
{
    if (!m_isBuiltIn)
        return true;
    return m_needsNewSong;
}

// 0x153A40 (this in ESI)
bool CMusicPlayer::IsSongAllowed()
{
    if (m_song == -1)
        return false;
    if (!m_isBuiltIn)
        return true;
    if ((unsigned)m_song >= m_numSongs)
        return false;
    char mask;
    if (g_fmMusic73A190 == 0)
        mask = 4;
    else
        mask = (FmRaceCheck() != 0) + 1;
    return (m_songs[m_song * 24 + 0x14] & mask) != 0;
}

static void FmHelper_153310(CMusicPlayer *p) { p->m_state = 0xd; }
static volatile int g_fm1553D0;

// 0x1553D0 (thiscall)
void CMusicPlayer::ShuffleDjOrder()
{
    g_fm1553D0 = m_state;
    g_fmFp();
}
typedef void (CMusicPlayer::*PFN_FmMusicV)();
PIN_METHOD(CMusicPlayer, ShuffleDjOrder, PFN_FmMusicV);

// 0x155330 (this in EAX)
void CMusicPlayer::StopAll()
{
    m_song = -1;
    m_state = 0xd;
    g_fmFp();
    m_numSongs = 0;
    StopDjStream();
    m_songs = 0;
    ShuffleDjOrder();
    for (int i = 0, n = g_fm1553D0; i < n; i++)
        g_fmFp();
}

// 0x155420 (this on the stack, ret 4)
void CMusicPlayer::ChooseNextSong()
{
    CONV_STACK_THIS();
    SFmPreset preset;
    FmHelper_153310(this);
    if (m_song < 1)
        preset = g_fmPreset;
    else
        preset.v[0] = m_song - 1;
    bool b = g_fmFlagA;
    int n = (b != 0) + 1;
    m_numSongs = n;
    PrepareSong();
    g_fmFlagB = b;
    m_songs = (char *)preset.v[n];
}

// 0x153230 (this in EAX)
void CMusicPlayer::PrepareSong()
{
    if (m_song != -1 && m_isBuiltIn && m_564_4)
        m_state = 1;
}

// 0x1552E0 (this on the stack, ret 4)
void CMusicPlayer::StopDjStream()
{
    CONV_STACK_THIS();
    if (m_songs) {
        PrepareSong();
        m_songs = 0;
    }
    m_needsNewSong = false;
}

// 0x1CE920: this=EAX.
bool CAudioStream::Close() { bool r = m_inUse; g_fmFp(); return r; }
// 0x1CE180: this=ESI, stream=EDI (copy of the real body).
void CAudioStreamPool::Free(CAudioStream *stream)
{
    for (int i = 0; i < m_count; i++) {
        if (&m_streams[i] == stream) {
            m_streams[i].m_inUse = false;
            return;
        }
    }
}

// 0x1CC010: this=EAX, the voice on the stack, ret 4.
void CVoicePool::Release(CStreamVoice *voice)
{
    CONV_STACK(voice);
    g_fmSink = *(char *)this;
    g_fmFp();
    g_fmSink = (int)voice;
}

// 0x1CB900: this=ESI (used twice after calls, never written).
bool CStreamVoice::Close()
{
    g_fmSink2 = (int)m_path[0];
    g_fmFp();
    g_fmSink2 = handle + state;
    g_fmFp();
    g_fmSink2 = m_wasPlaying + m_paused;
    return true;
}

// 0x1F93C0: RenderWare audio, cdecl outside LTCG.
extern "C" void RwStreamSetState(int handle, int state) { g_fmSink3 = handle - state; g_fmFp(); g_fmSink3 = 5; }
PIN_FUNC(RwStreamSetState);
