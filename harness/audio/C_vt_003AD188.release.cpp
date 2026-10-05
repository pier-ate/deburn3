// Stand-ins for CAudioGame::Release's callees (0x13F1D0).
#include "common/conv.h"
#include "common/pin.h"
#include "audio/audiogame.h"
struct CAmbientSlots { void ReleaseAll(); bool IsAnyAudible(); bool Reset(); char m_00[4]; };
#include "audio/musicplayerdata.h"
#include "audio/soundmgr.h"

static void (*volatile g_rlFp)();
volatile int g_rlSink;
volatile int g_rlA, g_rlB;
CMusicPlayer g_musicPlayer;
CAudioStreamPool g_audioStreamPool;
void *volatile harness_escape_release[] = {&g_musicPlayer, &g_audioStreamPool};

// 0x153310: this=EBX.
void CMusicPlayer::Stop()
{
    int a = g_rlA, b = g_rlB;
    g_rlFp();
    g_rlSink = ((int *)this)[0] + a + b;
    g_rlFp();
    g_rlSink = ((int *)this)[1] + a + b;
    g_rlFp();
    g_rlSink = ((int *)this)[2] + a + b;
}
// 0x1CD760: this on the stack, ret 4.
void CSoundPlayer::StopAll()
{
    CONV_STACK_THIS();
    g_rlFp();
    g_rlSink = m_pad[0];
}
// 0x1CC0C0: this=EAX.
void CVoicePool::StopAll()
{
    g_rlSink = m_pad[0];
    g_rlFp();
}
// 0x1CE1F0: this=EBX.
void CAudioStreamPool::StopAll()
{
    int a = g_rlA, b = g_rlB;
    g_rlFp();
    g_rlSink = ((char *)this)[0] + a + b;
    g_rlFp();
    g_rlSink = ((char *)this)[1] + a + b;
    g_rlFp();
    g_rlSink = ((char *)this)[2] + a + b;
}
extern "C" void AudioBeginFrame() { g_rlFp(); }
extern "C" void AudioEndFrame() { g_rlFp(); g_rlSink = 5; }
PIN_FUNC(AudioBeginFrame);
PIN_FUNC(AudioEndFrame);
// 0x14CEC0: this=EAX.
void CAudioGame1150::Release()
{
    g_rlSink = m_pad[0];
    g_rlFp();
    g_rlSink = 7;
    g_rlFp();
}
// 0x146280: this=EAX.
void CAmbientSlots::ReleaseAll()
{
    g_rlSink = m_00[0];
    g_rlFp();
    g_rlSink = 9;
}
// 0x146480: this=EAX.
bool CAmbientSlots::IsAnyAudible()
{
    g_rlSink = m_00[1];
    g_rlFp();
    return g_rlSink != 0;
}
// 0x153F80: this=EDI (a local with more uses takes ESI).
bool CMusicPlayer::Func_153F80()
{
    int a = g_rlA;
    g_rlFp();
    g_rlSink = ((int *)this)[0] + a;
    g_rlFp();
    g_rlSink = ((int *)this)[1] + a + a;
    g_rlFp();
    g_rlSink = a;
    return true;
}

// 0x145F00 (p314_audi): this on the stack, ret 4.
bool CAmbientSlots::Reset() { CONV_STACK_THIS(); g_rlSink = m_00[0]; g_rlFp(); return g_rlSink != 0; }
