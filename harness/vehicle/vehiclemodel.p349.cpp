// p349_vehi stand-ins: callees and globals of 0x18D0E0.
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "assets/idlist.h"
#include "vehicle/vehiclemodelset.h"
#include "core/loadqueue.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "camera/cameratuning.h"

static void (*volatile g_fp349)();
static int g_s349;
static volatile int g_s349b;
CVehicleModelSet g_vehicleModelSet;     // 0x00734FC0
CIdList g_vehicleList;                  // 0x004D2000
bool g_raceOver;                        // 0x00752D32
#include "vehicle/netsnapshot.h"
void *volatile harness_escape_p349[] = { &g_vehicleModelSet, &g_vehicleList, &g_raceOver, &g_session };

// 0x18C260 GetAltValue is the header inline (kept out of line by #pragma inline_depth(0) in the caller).
// 0x1572C0 CIdList::IndexOf: this=ECX, id on the stack, ret 8.
int CIdList::IndexOf(CgsID id)
{
    g_s349 = (int)id;
    g_s349 <<= (int)this;       // esc77: shift count keeps this in ECX (it went to the stack, ret 0xC)
    int c = count;
    g_fp349();
    return g_s349 + c;
}
// 0x157210 CIdList::GetVehiclePath: out=EAX, id on the stack, ret 8.
void CIdList::GetVehiclePath(char *out, CgsID id)
{
    g_s349 = (int)out;          // esc77: a first non-byte use keeps out in EAX (the byte store took ECX)
    out[0] = (char)id;
    g_fp349();
    g_s349 = (int)(id >> 32);
}
// 0x11240 CLoadQueue::Load: all on the stack, ret 0x14.
int CLoadQueue::Load(const char *name, bool *done, void *buffer, int size)
{
    CONV_STACK(name); CONV_STACK(done); CONV_STACK(buffer); CONV_STACK(size); CONV_STACK_THIS();   // esc77: + name
    g_s349 = (int)name + (int)done + (int)buffer + size;
    g_fp349();
    return g_s349;
}
// 0x310F0 FixupLoadedModel: buffer=ESI.
bool FixupLoadedModel(void *buffer)
{
    g_fp349();
    g_s349 = *(int *)buffer;
    g_fp349();
    g_s349 += ((int *)buffer)[1];
    return true;
}
// 0x1318F0 (fx=EAX, two stack arguments, ret 8, aligned frame).
#include "physics/cardamage.h"
bool SCarPartFx::Func_1318F0(SCarDefinition *def, SCarDamage *damage)
{
    CONV_STACK(def); CONV_STACK(damage);
    ALIGN_NEED();
    g_s349 = (int)this;
    g_fp349();
    return true;
}
// 0x192EA0 CB3Score::Prepare (slot=EAX, this=EDI) and 0x192D70 CB3FinishedScore::Prepare (this=EAX, id on the stack, ret 4).
struct CB3Score { bool Prepare(int slot); };
struct CB3FinishedScore { bool Prepare(short id); };
bool CB3Score::Prepare(int slot)
{
    ALIGN_NEED();
    g_s349 = slot;
    int v = g_s349b;            // esc77: the later local takes ESI, `this` keeps EDI
    g_fp349();
    g_s349 += *(int *)this;
    g_s349b = v;
    g_fp349();
    g_s349 += ((int *)this)[1];
    g_s349b = v;
    return true;
}
bool CB3FinishedScore::Prepare(short id)
{
    CONV_STACK(id);
    g_s349b = (int)this;        // esc77: this stored first (it took EDX: movsx of id claimed EAX)
    g_s349 = id;
    g_fp349();
    return g_s349 != 0;
}
