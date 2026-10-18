// Stand-ins for CB3FrontEnd::StopMovie (0x152E0) and CB3FrontEnd::Stop (0x14D80): the music-player methods the
// inlined CMusicPlayer::SetMode calls (shaped like harness/frontend/flow/flow_013.music.cpp; g_musicPlayer
// itself is in the driver), the stream and voice pools, and the RenderWare stream state call.
#include "audio/musicplayer.h"
#include "audio/soundmgr.h"
#include "audio/trackaudio.h"
#include "cg1/audiostream.h"
#include "common/conv.h"
#include "common/pin.h"

bool g_musicFlag_40FBAE;                // 0x0040FBAE
float g_sfxScaleC = 0.455f, g_sfxScaleD = 0.6f;     // 0x3EC930/4 (.data; SetMode's fades)
static unsigned __int64 g_fmMusic73A190;
struct SFmPreset { int v[0x16]; };
static SFmPreset g_fmPreset;
static bool g_fmFlagA, g_fmFlagB;
static int g_fmRaceCheck;
static bool FmRaceCheck() { return g_fmRaceCheck == 3; }
static void (*volatile g_fmFp)();
static volatile int g_fmSink, g_fmSink2, g_fmSink3, g_fmSink4;

// 0x153A20 (this in EAX)
bool CMusicPlayer::IsIdle()
{
    if (!m_538)
        return true;
    return m_566;
}

// 0x153A40 (this in ESI)
bool CMusicPlayer::IsReady()
{
    if (m_554 == -1)
        return false;
    if (!m_538)
        return true;
    if ((unsigned)m_554 >= m_4e8)
        return false;
    char mask;
    if (g_fmMusic73A190 == 0)
        mask = 4;
    else
        mask = (FmRaceCheck() != 0) + 1;
    return (m_530[m_554 * 24 + 0x14] & mask) != 0;
}

static void FmHelper_153310(CMusicPlayer *p) { p->m_state = 0xd; }
static volatile int g_fm1553D0;

// 0x1553D0 (thiscall)
void CMusicPlayer::Func_1553D0()
{
    g_fm1553D0 = m_state;
    g_fmFp();
}
typedef void (CMusicPlayer::*PFN_FmMusicV)();
PIN_METHOD(CMusicPlayer, Func_1553D0, PFN_FmMusicV);

// 0x155330 (this in EAX)
void CMusicPlayer::Func_155330()
{
    m_554 = -1;
    m_state = 0xd;
    g_fmFp();
    m_4e8 = 0;
    Func_1552E0();
    m_530 = 0;
    Func_1553D0();
    for (int i = 0, n = g_fm1553D0; i < n; i++)
        g_fmFp();
}

// 0x155420 (this on the stack, ret 4)
void CMusicPlayer::Restart()
{
    CONV_STACK_THIS();
    SFmPreset preset;
    FmHelper_153310(this);
    if (m_554 < 1)
        preset = g_fmPreset;
    else
        preset.v[0] = m_554 - 1;
    bool b = g_fmFlagA;
    int n = (b != 0) + 1;
    m_4e8 = n;
    Func_153230();
    g_fmFlagB = b;
    m_530 = (char *)preset.v[n];
}

// 0x153230 (this in EAX)
void CMusicPlayer::Func_153230()
{
    if (m_554 != -1 && m_538 && m_564_4)
        m_state = 1;
}

// 0x1552E0 (this on the stack, ret 4)
void CMusicPlayer::Func_1552E0()
{
    CONV_STACK_THIS();
    if (m_530) {
        Func_153230();
        m_530 = 0;
    }
    m_566 = false;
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
    g_fmSink = m_pad[0];
    g_fmFp();
    g_fmSink = (int)voice;
}

// 0x1CB900: this=ESI (used twice after calls, never written).
bool CStreamVoice::Func_1CB900b()
{
    g_fmSink2 = (int)pad000[0];
    g_fmFp();
    g_fmSink2 = handle + state;
    g_fmFp();
    g_fmSink2 = m_196 + m_195;
    return true;
}

// 0x1F93C0: RenderWare audio, cdecl outside LTCG.
extern "C" void RwStreamSetState(int handle, int state) { g_fmSink3 = handle - state; g_fmFp(); g_fmSink3 = 5; }
PIN_FUNC(RwStreamSetState);
