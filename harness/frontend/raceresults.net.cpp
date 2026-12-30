// Externals of 0x61F20 (p124_fe): the net session, the snapshot session and the racer counter.
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "gamemodes/onlinemodeglobals.h"

// g_netSession (0x572980) as raw storage: CLobbyClient is polymorphic.
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
void *volatile g_lsNetEscape[] = { g_netSessionStorage, &g_session, &g_localCrashScore };

// 0xFE590: this=ESI, id=EDI (the real body).
SNetPlayerResult *CNetSession::FindResult(int id)
{
    for (int i = 0; i < m_numResults; i++) {
        if (id == m_results[i].id)
            return &m_results[i];
    }
    return 0;
}

// 0x3A01D8 (.rdata; 0x62A60 indexes it).
#include "camera/cartables.h"
const int g_carUnlockKind[NUM_CARS] = { 1, 2, 3 };
