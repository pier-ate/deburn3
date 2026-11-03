// p314_audi: stand-ins for the callees of CTrackAudio::Func_150E80 (0x150E80) that live in the audio engine core.
#include "common/conv.h"
#include "common/pin.h"
#include "audio/trackaudio.h"
#include "cg1/audioengine.h"
#include "app/feloadtask.h"

static void (*volatile g_p314Fp)();
static volatile int g_p314Sink;
static volatile int g_p314Path;

// 0x1CB9E0: this=ECX, channel=EAX, level on the stack, ret 4 (the real leaf body). Not pinned (R6f: a
// pinned method keeps the all-stack thiscall form, ret 8); noinline keeps it out of line as in the game.
__declspec(noinline) void CChannelLevels::SetLevel(int channel, float level)
{
    if (channel == -1) {
        m_level[0] = level;
        m_level[1] = level;
        return;
    }
    m_level[channel] = level;
}

// 0x1CC110: this=ECX. The real body (cg1/audio/audioengine): Func_14B600 expands it inline in the game.
int CVoiceList::CountKind1()
{
    int n = 0;
    for (CVoiceNode *v = m_head; v; v = v->m_next) {
        if (v->m_kind == 1)
            n++;
    }
    return n;
}

// 0x1CB6C0: this=EAX, path=ECX, c=EDI, a and b on the stack, ret 8. This stand-in gives path=EDX, c=ESI.
// Tried (both pushed c on the stack instead): path as a shift count with this used after the calls; path
// as a shift count with a this-derived pointer held across the calls (the real body's mov esi,eax shape).
bool CFeStreamVoice::Open(const char *path, int a, int b, int c)
{
    // esc362: plain stores to distinct sinks (esc358): the volatile `+=` took EAX and moved path to EDX.
    // esc381 tried the real body's shape (this used before and after the calls, path only in the
    // not-ready arm, c only after the calls): c went to the stack, 0x14B600 1 -> 30; path also stored after the last call: 1 -> 2. Kept this one.
    CONV_STACK(a); CONV_STACK(b);
    g_p314Sink = (int)this;
    g_p314Path = (int)path;
    int t = a + b;
    g_p314Fp();
    g_p314Sink = c;
    g_p314Fp();
    g_p314Sink = c;
    g_p314Sink = t;
    g_p314Fp();
    return g_p314Sink != 0;
}
