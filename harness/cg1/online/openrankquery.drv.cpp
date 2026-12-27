// Harness driver for src/cg1/online/openrankquery.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include <string.h>
#include "cg1/online/lobbystubs.h"

int g_sink;

// 0x6F949: `push 0x3AC234; mov esi, 0x57BCFC; call; test al, al`.
extern "C" __declspec(dllexport) int HarnessEntry()
{
    if (!g_lobbyClient.OpenRankQuery("PS2.en"))
        return 0;
    g_sink++;
    return 1;
}
