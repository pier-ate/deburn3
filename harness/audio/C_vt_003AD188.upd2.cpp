// p278: stand-ins for C_vt_003AD188::Update (0x13FB30): the listener ref and the globals it reads.
#include "common/conv.h"
#include "audio/listener.h"
#include "audio/sound3d.h"
#include "audio/soundmgr.h"
#include "cg1/audioengine.h"
#include "gamemodes/modec.h"
#include "core/valuedb.h"

static void (*volatile g_u2Fp)();
volatile int g_u2Sink;
bool g_752D80;
float g_audioTime;
CRacerSlotRec g_slotCars[2];
void *volatile harness_escape_u2[] = {&g_752D80, &g_audioTime, g_slotCars};

// 0x1CA080: this=ECX, up=EAX.
void CListenerRef::SetUp(const CVec3f *up) { g_u2Sink = (int)up << (int)this; g_u2Sink = (int)m_data; g_u2Fp(); }
// 0x1CA130: this=ECX, front=EAX.
void CListenerRef::SetFront(const CVec3f *front) { g_u2Sink = (int)front << (int)this; g_u2Sink = (int)m_data + 1; g_u2Fp(); }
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

CValueDB *g_valueDB;
CValueDB *volatile g_u2Db;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_valueDB
void *volatile harness_escape_u2b[] = { &g_valueDB };   // esc336: escaped again
// 0x1AEE20: flags=EAX, group=ECX, name=EDX, the rest on the stack (ret 0x18).
void CValueRegistry::RegisterFloat(const char *name, const char *group, float *var, const char *cfg,
                                   float min, float max, unsigned char count, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(var);
    CONV_STACK(cfg);
    CONV_STACK(min);
    CONV_STACK(max);
    CONV_STACK(count);
    g_u2Sink = flags;
    g_u2Sink = (int)group;
    g_u2Sink = (int)name;
    g_u2Fp();
    g_valueDB = g_u2Db;
}
