// Stand-ins for src/audio/audio_014.cpp's callees.
#include "common/conv.h"
#include "common/pin.h"
#include "audio/audio014.h"

static void (*volatile g_abFp)();
volatile int g_abSink;
void *volatile g_abEscape;

// RenderWare audio: cdecl library code outside LTCG (pointer arguments escape).
extern "C" void RwSoundStop(RwSound *sound, int flags) { g_abEscape = sound; g_abSink = flags; g_abFp(); }
extern "C" void RwSoundSetCallback(RwSound *sound, void *cb) { g_abEscape = sound; g_abEscape = cb; g_abFp(); g_abSink = 2; }
PIN_FUNC(RwSoundStop);
PIN_FUNC(RwSoundSetCallback);

// 0x1CCDD0: this=EAX, returns AL (a jump-table leaf over the voice state; clobbers ECX/EDX).
bool CVoice::IsPlaying()
{
    unsigned char state = flags31;
    unsigned char flags = flags37;
    g_abFp();
    if (state == 3)
        return (flags & 0x40) != 0;
    return state != 0;
}

// 0x147700: this=EDI (preserved; ESI/EBX are its own).
void CAmbientSlot::Release()
{
    int a = g_abSink;
    g_abFp();
    g_abSink = m_00 + a;
    g_abFp();
    g_abSink = (int)m_level + a;
}

// 0x142890: this=EAX (copied to EDI).
void CAmbientLoop::Release()
{
    int a = g_abSink;
    g_abSink = m_04 + a;
    g_abFp();
    g_abSink = a;
    g_abFp();
    g_abSink = a + 1;
}

// 0x148C10: this=EAX, preserves EBX/ESI/EDI.
void CWaveBank::Init()
{
    g_abSink = m_5e;
    g_abFp();
}
