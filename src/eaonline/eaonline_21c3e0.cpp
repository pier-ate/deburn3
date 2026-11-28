// EA online SDK: small helpers at 0x21C3E0-0x21C5C0 (config/tu_split_eaonline.csv ea12; two of them are LobbyList's).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include "eaonline/eaonline_21c3e0.h"
#include "eaonline/lobbylist.h"

extern "C" {

long CrtTime(long *pTime); // 0x245D18

// FUNCTION: 0x0021C3E0 _LobbyListSetUser
void LobbyListSetUser(LobbyListT *pList, void *pUser)
{
    pList->pUser = pUser;
}

// FUNCTION: 0x0021C3F0 _LobbyListGetUser
void *LobbyListGetUser(LobbyListT *pList)
{
    return pList->pUser;
}

// FUNCTION: 0x0021C540 _NetTimeGetSeconds
long NetTimeGetSeconds(void)
{
    return CrtTime(0);
}

}
