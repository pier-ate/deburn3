// Stand-ins for physics_002's callees outside the batch.
#include "common/conv.h"
#include "common/pin.h"
#include "physics/partfx.h"
#include "audio/trackaudio.h"
#include "../audio/audio_015.callees.cpp"      // Func_14D5F0, Func_14EB00 (matching conventions)

volatile int g_p2a, g_p2b;
volatile float g_p2f;

// 0x14ECB0: ta=EAX, pos=EBX, t=XMM0, caller-pop. KNOWN GAP: pos stays on the stack here (see report).
void TrackAudioPlayAt(CTrackAudio *ta, const CVec4 *pos, float t)
{
    g_csf = t * 5.0f;
    g_p2a = ta->m_randA;
    for (int i = 0; i < g_cs1; i++) for (int j = 0; j < g_cs2; j++) { g_fp(); g_p2a += i + j; }
    g_csf = pos->x + pos->y;
}

// 0x12A8B0: this=ESI, five stack dwords, ret 0x14.
void CPartFx::Func_12A8B0(int a, int b, int c, int d, float e)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d); CONV_STACK(e);
    g_p2b = a + b;
    g_fp();
    g_p2f = e + (float)c + d;
    m_matrix = 0;
    g_fp();
    m_pose = 0;
}
