// Shared stand-ins for the group C mode TUs (gamemodes/onlinecompcrash/011/013): globals owned by other TUs.
// g_netSession and g_playerFlows hold polymorphic members, so a real definition would need their
// vtables: they are raw storage under the right symbol (same trick as frontend/online).
#include "core/conv.h"
#include "gamemodes/onlinemodeglobals.h"

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCB3PlayerCameraManager@@A=_g_playerFlowsStorage")

static int  g_modecSink;
static void (*volatile g_fp)();
