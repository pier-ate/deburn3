// p314_audi: stand-ins for the callees of CTrackAudio::UpdateCrashStreams (0x150E80) that live in the audio engine core.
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

// 0x1CC110: this=ECX. The real body (cg1/audio/audioengine): Prepare expands it inline in the game.
int CVoiceList::CountOpening()
{
    int n = 0;
    for (CVoiceNode *v = m_head; v; v = v->m_next) {
        if (v->m_state == 1)
            n++;
    }
    return n;
}

// 0x1CB6C0: this=EAX, path=ECX, c=EDI, a and b on the stack, ret 8. This stand-in gives path=EDX, c=ESI.
// Tried (both pushed c on the stack instead): path as a shift count with this used after the calls; path
// as a shift count with a this-derived pointer held across the calls (the real body's mov esi,eax shape).
// esc382: stand-ins for Open's callees, shaped to the game's conventions.
// 0x1CB5B0: this=ESI, path and b on the stack, ret 8.
bool CStreamVoice::OpenFile(const char *path, int b)
{
    CONV_STACK(path); CONV_STACK(b);
    g_p314Sink = handle;
    g_p314Path = (int)path + b;
    g_p314Fp();
    return state != 0;
}
// 0x1CBB50: this=ESI, level and value on the stack, ret 8.
bool CStreamVoice::GetPlayingInfo(float *level, int *value)
{
    CONV_STACK(level); CONV_STACK(value);
    g_p314Sink = handle;
    g_p314Fp();
    *level = 0.0f;
    *value = state;
    return true;
}
// 0x1CBBC0: this=ESI, remaining=EAX, value on the stack, ret 4.
void CStreamVoice::RequestData(unsigned remaining, int value)
{
    CONV_STACK(value);
    g_p314Sink = handle + value;
    g_p314Fp();
    g_p314Sink = remaining + state;
}
// 0x1CBD50: this=ECX, a=EAX.
void CStreamVoice::AttachVoices(int a)
{
    g_p314Sink = a;
    g_p314Path = handle;
    g_p314Fp();
}
// esc382: the real body (0x1CB6C0, reconstructed from the game's code).
struct SFeVoiceFlags { char pad[0x168]; float fade; char pad16c[0x190 - 0x16C]; int m190; char m194, m195, m196; };
bool CFeStreamVoice::Open(const char *path, int a, int b, int c)
{
    SFeVoiceFlags *v = (SFeVoiceFlags *)this;
    v->m195 = 0;
    v->m196 = 0;
    v->fade = -1.0f;
    if (!v->m194) {
        OpenFile(path, b);
        return false;
    }
    switch (RwStreamGetState(handle)) {
    case 6:
        RwStreamSetState(handle, 1);
        state = 1;
        return false;
    case 5: {
        state = 2;
        float level;
        int value;
        GetPlayingInfo(&level, &value);
        SRwStreamQuery q;
        q.value = 0;
        q.mode = 3;
        q.flag = 1;
        RwStreamQuery(handle, &q);
        v->m190 = q.count;
        AttachVoices(c);
        return true;
    }
    case 3:
        state = 1;
        RequestData(a, c);
        RwStreamSetState(handle, 3);
        break;
    }
    return false;
}
