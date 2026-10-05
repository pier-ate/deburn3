// Stand-ins for 0x9C910's callees: FindTrackIndex (0x158640, a search loop that clobbers EAX/ECX/EDX) and
// LobbyApiGetInfo (0x216460, EA lobby library, cdecl, outside LTCG).
#include "frontend/online/screens_C_vt_003ABE7C.h"
#include "cg1/lobbyclient.h"
#include "camera/tracktables.h"
#include "common/pin.h"

static void (*volatile g_lsClob)();
static void *volatile g_lsEsc[4];
static volatile int g_lsSink[4];
CgsID g_lsIds[8];
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < 8; i++)
        if (g_lsIds[i] == id)
            return i;
    return -1;
}
extern "C" LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *lobby, int tag)
{
    g_lsEsc[0] = lobby;
    g_lsSink[0] = tag;
    g_lsClob();
    return (LobbyInfoT *)g_lsEsc[1];
}
PIN_FUNC(LobbyApiGetInfo);
