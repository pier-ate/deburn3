// Externals of 0x61F20 (p124_fe): the net session, the snapshot session and the racer counter.
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "gamemodes/modec.h"

// g_netSession (0x572980) as raw storage: CLobbyClient is polymorphic.
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CSnapSession *g_session;                // 0x004D5370
int g_73B938;                           // 0x0073B938
void *volatile g_lsNetEscape[] = { g_netSessionStorage, &g_session, &g_73B938 };

// 0xFE590: this=ESI, id=EDI (the real body).
SNetSlot *CNetSession::FindSlot(int id)
{
    for (int i = 0; i < m_numSlots; i++) {
        if (id == m_slots[i].id)
            return &m_slots[i];
    }
    return 0;
}

// 0x3A01D8 (.rdata; 0x62A60 indexes it).
#include "camera/cartables.h"
const int g_carClass[NUM_CARS] = { 1, 2, 3 };
