// p314_audi: stand-ins for the callees of CAudioGame::Func_13EA20 (0x13EA20).
#include "common/conv.h"
#include "common/pin.h"
#include "audio/audiogame.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"
#include "audio/trackaudio.h"
#include "cg1/audioengine.h"
#include "cg1/cgsid.h"

static void (*volatile g_p3Fp)();
static volatile int g_p3Sink;
float g_sfxScaleD = 0.6f;
float g_sfxScaleC = 0.455f;     // 0x3EC930 (esc549: CMusicPlayer::SetMode's other fade; folded away for mode 5)
bool g_musicFlag_40FBAE;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_sfxScaleD
// esc329: re-escaped g_musicFlag_40FBAE (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_p314[] = { &g_sfxScaleD, &g_musicFlag_40FBAE };   // esc336: g_sfxScaleD escaped again

// CMusicPlayer: this=EAX unless noted.
// esc357: 0x155330 this=EAX, ends in a tail jump: no use of this after the call (was ESI).
void CMusicPlayer::Func_155330() { g_p3Sink = m_mode; m_state = 13; g_p3Fp(); }
bool CMusicPlayer::IsIdle() { g_p3Sink = m_state; return g_p3Sink != 0; }
bool CMusicPlayer::IsReady() { g_p3Sink = m_mode; g_p3Fp(); g_p3Sink = m_state; return g_p3Sink != 0; }
void CMusicPlayer::Restart() { CONV_STACK_THIS(); g_p3Sink = m_state; g_p3Fp(); g_p3Sink = m_538; }
void CMusicPlayer::Func_153230() { g_p3Sink = m_state + 1; g_p3Fp(); }
void CMusicPlayer::Func_1552E0() { CONV_STACK_THIS(); g_p3Sink = m_mode; g_p3Fp(); g_p3Sink = m_566; }
bool CMusicPlayer::Func_153BE0(int a) { CONV_STACK(a); g_p3Sink = (int)this + a; g_p3Fp(); return g_p3Sink != 0; }
// 0x154460 / 0x1543B0: this=ESI (used twice after a call).
bool CMusicPlayerImpl::Func_154460() { g_p3Sink = ((int *)this)[0]; g_p3Fp(); g_p3Sink = ((int *)this)[1]; return g_p3Sink != 0; }
bool CMusicPlayerImpl::Func_1543B0() { g_p3Sink = ((int *)this)[2]; g_p3Fp(); g_p3Sink = ((int *)this)[3]; return g_p3Sink != 0; }
// 0x14CDF0: this=EDI.
// esc357: the game body's shape (audio_015, two guarded stream pointers in ESI, released through calls) for EDI
// (was ESI).
void CTrackAudio::Func_14CDF0()
{
    int *v = *(int **)((char *)this + 0x884);
    if (v) { g_p3Sink = v[0x5C]; g_p3Fp(); g_p3Sink = v[0x5B]; }
    v = *(int **)((char *)this + 0x888);
    if (v) { g_p3Sink = v[0x5C]; g_p3Fp(); g_p3Sink = v[0x5B]; }
}
// 0x1CA1E0: this=EBX, count=EDI. esc357: the real body (cg1/audio/audioengine.cpp, MATCH; was this=EAX + count
// on the stack, ret 4).
extern "C" void AudioSetListenerMode(int mode) { g_p3Sink = mode; g_p3Fp(); }   // 0x1F7800, outside LTCG (cdecl)
PIN_FUNC(AudioSetListenerMode);
bool CListenerSet::SetCount(unsigned count)
{
    m_count = count;
    for (unsigned i = 0; i < count; i++)
        m_listeners[i]->Init(i);
    if (m_count == 1)
        AudioSetListenerMode(2);
    else
        AudioSetListenerMode(3);
    return true;
}
// 0x14B600: this on the stack, ret 4.
bool CAudioGame1150::Func_14B600() { CONV_STACK_THIS(); g_p3Sink = m_pad[0]; g_p3Fp(); return g_p3Sink != 0; }
// 0x1AECC0: id on the stack, buf=EDI.
// esc357 tried, neutral for 0x13EA20 (211 each): buf after the call (ESI), a counted-loop local (buf to the
// stack), the real valuedb_001 body (buf=EDI). Kept the old form.
void CgsIDToString(CgsID id, char *buf) { g_p3Sink = (int)id; buf[0] = 0; g_p3Fp(); g_p3Sink = (int)(id >> 32); }
// CRT (cdecl, outside LTCG).
static const void *volatile g_p3Esc;
extern "C" char *__cdecl strncat(char *d, const char *s, size_t n) { g_p3Esc = d; g_p3Esc = s; g_p3Fp(); d[0] = (char)n; return d; }
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...) { g_p3Esc = buf; g_p3Esc = fmt; g_p3Fp(); buf[0] = 0; return 0; }
PIN_FUNC(strncat);
PIN_FUNC(sprintf);
