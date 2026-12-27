// p338_audi: stand-ins for the callees of CAmbientSlot::UpdateSlot (0x146FA0).
#include "core/consts/randomconsts.h"
#include "common/conv.h"
#include "common/pin.h"
#include "audio/trafficaudio.h"
#include "core/random.h"
#include "game/gameobj.h"

static void (*volatile g_p338Fp)();
static volatile int g_p338Sink;

extern const unsigned char g_ambHornTable[];
void *volatile harness_escape_p338[] = {(void *)g_ambHornTable};

// 0x15510 (matched in src/game/gameobj.cpp): this=EAX. h1h: a COMDAT here (extern inline), so its callers treat it as
// clobbering every XMM register, as in the game: UpdateSlot 0x146FA0 reloads its zero (xorps xmm2) after the call.
extern inline __declspec(noinline) int CRandomGen::Next()
{
    m_a = (m_a << 16) + (m_a >> 16);
    m_a += m_b;
    m_b += m_a;
    return m_a;
}

// 0x48760 (matched in src/render/hudboostbar.cpp): this=EAX, result on x87.
float CRandom::Float()
{
    return (float)Int() * krRandomIntToUnit;
}
