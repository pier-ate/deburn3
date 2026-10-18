// Stand-ins for the callees of CB3TrafficSystem::UpdateModelLoad (0x1A4260, p185_world).
#include "common/pin.h"
#include "core/conv.h"
#include "assets/idlist.h"
#include "frontend/screenload.h"

static void (*volatile g_fpBtv)();
static volatile int g_btvSink;
static void *volatile g_btvEscape;

CIdList g_vehicleList;                  // 0x004D2000
CLoadQueue g_loadQueue;                 // 0x004AEDDC
int g_localOwnerId;                     // 0x003FA644
// Written by the session code through pointers in the game: UpdateLoad 0x1A13F0 reloads it after every
// CLock::TryAcquire (whose `busy = -1` store may alias it); unescaped, LTCG keeps it in EDX across the call (esc45).
void *volatile g_btvOwnerEscape = &g_localOwnerId;
int g_btvLoadMark = -1;                 // 0x003F7644
int g_btvSizeA, g_btvSizeB;             // 0x003FA4EC / 0x003FA02C

// 0x1572C0: this=ECX, id on the stack, ret 8.
int CIdList::IndexOf(CgsID id) { g_btvSink = count; g_fpBtv(); return (int)id + g_btvSink; }
typedef int (CIdList::*PFN_IndexOf)(CgsID);
PIN_METHOD(CIdList, IndexOf, PFN_IndexOf);
// 0x157210: out=EAX, id on the stack, ret 8 (this dropped).
void CIdList::GetVehiclePath(char *out, CgsID id) { out[0] = 0; g_btvEscape = out; g_btvSink = (int)id; g_fpBtv(); }

// 0x11240 CLoadQueue::Load: everything on the stack, ret 0x14.
int CLoadQueue::Load(const char *name, bool *done, void *buffer, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(done);
    CONV_STACK(buffer);
    CONV_STACK(size);
    g_btvEscape = (void *)name;
    g_btvEscape = done;
    g_fpBtv();
    return (int)buffer + size + (int)this;
}

// 0x310F0: buffer=ESI (used twice after the call).
bool FixupLoadedModel(void *buffer)
{
    g_btvSink = *(int *)buffer;
    g_fpBtv();
    g_btvSink = ((int *)buffer)[1];
    g_btvSink = ((int *)buffer)[2];
    return true;
}
