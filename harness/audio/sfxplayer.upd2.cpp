// p278: stand-ins for CB3SoundListener::Update (0x13FB30): the listener ref and the globals it reads.
#include "common/conv.h"
#include "audio/listener.h"
#include "audio/sound3d.h"
#include "audio/soundmgr.h"
#include "cg1/audioengine.h"
#include "gamemodes/onlinemodeglobals.h"
#include "core/valuedb.h"

static void (*volatile g_u2Fp)();
volatile int g_u2Sink;
void *volatile harness_escape_u2[] = {&g_crashSceneActive, &g_audioTime, g_slotCars};

static __forceinline void U2Right(float *f)
{
    f[24] = f[23] * f[19] - f[22] * f[20];
    f[25] = f[21] * f[20] - f[23] * f[18];
    f[26] = f[22] * f[18] - f[21] * f[19];
}
// 0x1CA080: this=ECX, at=EAX.
void CListenerRef::SetAt(const CVec3f *at)
{
    float *f = (float *)m_data;
    CVec3f v = {at->x, at->y, at->z};
    *(CVec3f *)(f + 21) = v;
    U2Right((float *)m_data);
    ((unsigned *)m_data)[27] |= 4;
}
// 0x1CA130: this=ECX, up=EAX.
void CListenerRef::SetUpVector(const CVec3f *up)
{
    float *f = (float *)m_data;
    CVec3f v = {up->x, up->y, up->z};
    *(CVec3f *)(f + 18) = v;
    U2Right((float *)m_data);
    ((unsigned *)m_data)[27] |= 8;
}
// 0x1C9F10: this=ESI (used twice after a call), pos=EAX, time on the stack, ret 4.
void CListenerRef::Update(const CVec3f *pos, float time)
{
    CONV_STACK(time);
    g_u2Sink = (int)pos->x;
    g_u2Fp();
    g_u2Sink = (int)m_data + (int)time;
    g_u2Fp();
    g_u2Sink = (int)m_data;
}

// The ValueDB registry is the real one (sfxplayer.registry.cpp), g_valueDB a native definition (.vdbptr.nogl.cpp).
