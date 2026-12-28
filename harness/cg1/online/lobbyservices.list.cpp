// Stand-ins for CLobbyClient::GetMachineAddress's library callees (non-LTCG cdecl, pinned).
#include "cg1/lobbyclient.h"
#include "common/pin.h"

static void (*volatile g_listLib)(int);
extern "C" {
int  LobbyListUpdate(void *list) { g_listLib((int)list + 1); return (int)list; }
int  LobbyListCount(void *list) { g_listLib(2); return ((int *)list)[5]; }
void *LobbyListGet(void *list, int index) { g_listLib(index); return ((void **)list)[index]; }
}
PIN_FUNC(LobbyListUpdate);
PIN_FUNC(LobbyListCount);
PIN_FUNC(LobbyListGet);
