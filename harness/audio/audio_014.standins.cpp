// Stand-ins for src/audio/audio_014.cpp's callees.
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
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

// 0x1C9DE0: this=EBX, bank=EAX.
volatile int g_abA, g_abB;
void CSoundBankList::Unload(void *bank)
{
    g_abSink = (int)bank;
    int a = g_abA, b = g_abB;
    g_abFp();
    g_abSink = m_pad[0] + a + b;
    g_abFp();
    g_abSink = m_pad[1] + a + b;
    g_abFp();
    g_abSink = m_pad[2] + a + b;
}

// 0x148C10: this=EAX, preserves EBX/ESI/EDI.
void CWaveBank::Init()
{
    g_abSink = m_5e;
    g_abFp();
}

// 0x146DD0: this=ESI (used twice after a call).
void CAmbientSlot::Reset()
{
    g_abFp();
    g_abSink = m_00;
    g_abFp();
    g_abSink = m_00 + (int)m_level;
}

// 0x142550: this=EAX.
void CAmbientLoop::Init() { g_abSink = m_04; g_abFp(); }

// 0x1CCDA0: this=ESI (used twice after a call).
void CVoice::Stop() { g_abFp(); g_abSink = m_id; g_abFp(); g_abSink = m_id + flags37; }

// 0x1572C0: this=ECX, id on the stack, ret 8.
int CIdList::IndexOf(CgsID id) { g_abSink = count; g_abFp(); return (int)id + g_abSink; }
typedef int (CIdList::*PFN_IndexOf)(CgsID);
PIN_METHOD(CIdList, IndexOf, PFN_IndexOf);
// 0x157210: out=EAX, id on the stack, ret 8 (this dropped).
void CIdList::GetVehiclePath(char *out, CgsID id) { out[0] = 0; g_abEscape = out; g_abSink = (int)id; g_abFp(); }

// 0x243215 sprintf (CRT; cdecl, outside LTCG).
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_abEscape = buf;
    g_abEscape = (void *)fmt;
    g_abFp();
    buf[0] = 0;
    return g_abSink;
}
PIN_FUNC(sprintf);

// 0x146530: seven stack arguments, ret 0x1C, its own `and esp,-16` frame.
void __stdcall AmbientSlotUpdate(void *voice, float param, const CVec4 *matCol30, const CVec4 *vel, void *pos, void *owner90, int arg)
{
    CONV_STACK(voice); CONV_STACK(param); CONV_STACK(matCol30); CONV_STACK(vel);
    CONV_STACK(pos); CONV_STACK(owner90); CONV_STACK(arg);
    ALIGN_NEED();
    g_abEscape = voice; g_abEscape = (void *)matCol30; g_abEscape = (void *)vel; g_abEscape = pos; g_abEscape = owner90;
    g_abSink = (int)param + arg;
    g_abFp();
}
