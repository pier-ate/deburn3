#include "../../conv.h"
// Stand-ins for the music-player methods (src/audio, 0x153000-0x155720), shaped like the
// originals so that LTCG picks the same conventions.
#include "frontend/musicplayer.h"

bool         g_musicFlag_40FBAE;
CMusicPlayer g_musicPlayer;
unsigned __int64 g_music_73A190;
struct CMusicPreset { int v[0x16]; };
CMusicPreset g_musicPreset;
bool         g_music_4AE1DA;
bool         g_music_4AE1D7;
int          g_raceCheckFlag;
bool         RaceCheck() { return g_raceCheckFlag == 3; }   // 0x17310 stand-in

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
    if (g_music_73A190 == 0)
        mask = 4;
    else
        mask = (RaceCheck() != 0) + 1;
    return (m_530[m_554 * 24 + 0x14] & mask) != 0;
}

static void Helper_153310(CMusicPlayer *p) { p->m_state = 0xd; }

// 0x155330 (this in EAX)
// The real one ends in a tail call with this in ECX (`mov ecx,ebx; pop ebx; jmp 0x1553D0`), so EBX
// is restored before the jump and `this` must arrive in EAX and be copied (ltcg-conventions.md).
struct CTailSink { void Run(); };
static void (*volatile g_tailClobber)();
void CTailSink::Run() { g_tailClobber(); }
typedef void (CTailSink::*PFN_TailRun)();
PFN_TailRun volatile g_pinTailRun = &CTailSink::Run;
void CMusicPlayer::Func_155330()
{
    m_554 = -1;
    m_state = 0xd;
    Helper_153310(this);
    Func_1552E0();
    m_4e8 = 0;
    ((CTailSink *)this)->Run();
}

// 0x155420 (this on the stack, ret 4)
void CMusicPlayer::Restart()
{
    CONV_STACK_THIS();
    CMusicPreset preset;
    Helper_153310(this);
    if (m_554 < 1)
        preset = g_musicPreset;
    else
        preset.v[0] = m_554 - 1;
    bool b = g_music_4AE1DA;
    int n = (b != 0) + 1;
    m_4e8 = n;
    Func_153230();
    g_music_4AE1D7 = b;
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
