// Harness driver for src/score/score_003.cpp.
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "camera/cartables.h"

extern const int g_trafficNameText[];
static void (*volatile g_lib)();
volatile int g_sink;
#include "score/scoremessage.h"

// 0x158AD0 (camera_005): cdecl.
// The real body: a pure search of the 40 traffic ids at 0x3A06F0 (LTCG sees it writes nothing).
extern const CgsID g_trafficModelIds[40] = { 1 };
int FindTrafficIndex(CgsID id)
{
    for (int i = 0; i < 40; i++)
        if (g_trafficModelIds[i] == id)
            return i;
    return -1;
}
// Not pinned: the CgsID (__int64) argument is on the stack anyway, and LTCG must see the body is pure.

// 0x17a738: mov ecx,[esi]; call
extern "C" __declspec(dllexport) void HarnessEntry(CCarEntity **car)
{
    g_sink = CarNameText(*car);
}

// 0x4ED79: `mov esi, [esp+0x10]; push edi; call` (dst = the end of a prefix).
extern "C" __declspec(dllexport) void HarnessText(const CScoreMessage *msg, UTF16 *dst)
{
    GetScoreMessageText(msg, dst);
    g_sink = *dst;
}
