// p338_audi: stand-ins for the callees of CAmbientSlot::UpdateSlot (0x146FA0).
#include "common/conv.h"
#include "common/pin.h"
#include "audio/audio014.h"
#include "core/random.h"
#include "game/gameobj.h"

static void (*volatile g_p338Fp)();
static volatile int g_p338Sink;

extern const unsigned char g_ambHornTable[0x40] = {1, 2, 3};
void *volatile harness_escape_p338[] = {(void *)g_ambHornTable};

// 0x1486D0: this=ECX, sound=ESI (used twice after a call), the rest on the stack, ret 0xC.
void CAmbientSlot::Func_1486D0(CSound *sound, float volume, float rate, CVoice *voice)
{
    CONV_STACK(volume);
    CONV_STACK(rate);
    CONV_STACK(voice);
    g_p338Sink = (int)this;
    g_p338Fp();
    g_p338Sink = (int)sound + (int)volume;
    g_p338Fp();
    g_p338Sink = (int)sound + (int)rate + (int)voice;
}

// 0x15510 (matched in src/game/gameobj.cpp): this=EAX.
int CRandomGen::Next()
{
    m_a = (m_a << 16) + (m_a >> 16);
    m_a += m_b;
    m_b += m_a;
    return m_a;
}

// 0x48760 (matched in src/render/C_vt_003AB368.cpp): this=EAX, result on x87.
float CRandom::Float()
{
    return (float)Int() * kRandScale;
}
