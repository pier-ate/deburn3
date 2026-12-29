// Harness driver for src/cg1/online/networkheadset.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "cg1/networkheadset.h"
#include "cg1/buddyclient.h"
#include "common/pin.h"

// EA BuddyApi: non-LTCG cdecl code, pinned, clobbering the scratch registers.
static void (*volatile g_lib)(int);
extern "C" {
BuddyRosterT *BuddyApiFind(BuddyApiRefT *ref, const char *name) { g_lib(1); return (BuddyRosterT *)(name + (int)ref); }
const char *BuddyGetPresence(BuddyRosterT *buddy) { g_lib(2); return (const char *)buddy + 0x85; }
int         BuddyRosterIsSameProduct(BuddyRosterT *buddy) { g_lib(3); return (int)buddy & 0x2000; }
}
PIN_FUNC(BuddyApiFind);
PIN_FUNC(BuddyGetPresence);
PIN_FUNC(BuddyRosterIsSameProduct);

CBuddyClient g_buddyList;                // 0x57C1CC
int g_sink;

// 0x932B0: `lea edx, [esp + N]; push edx; mov eax, ebx; mov ecx, 0x57C1CC; call`.
extern "C" __declspec(dllexport) int HarnessBuddy(const char *name)
{
    const char *presence;
    bool joinable;
    if (g_buddyList.PlaysSameGame(name + 0x13c, &joinable) != 0)
        return -1;
    g_sink += joinable;
    if (g_buddyList.GetPresence(name, &presence) != 0)
        return -2;
    return *presence;
}

// The net session registers the packet callback by address (0x100CD0).
void (*volatile g_joinCallback)(SHeadsetControlMessage *, int, CNetworkHeadset *) = HeadsetControlMessageArrivedCallback;
extern "C" __declspec(dllexport) void HarnessEntry(CNetworkHeadset *join, SHeadsetControlMessage *packet)
{
    // OnPacket's only caller in the game is HeadsetControlMessageArrivedCallback; reach it through the callback pointer
    // so the linker picks OnPacket's registers from that call site alone.
    g_joinCallback(packet, 0, join);
}
