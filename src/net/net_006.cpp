// Net message carrying two 8-word blocks (+0x10 and +0x30). The receive handler 0xFE2C0 finds
// the sending player and tail-calls Receive with the destinations player+0x580 / player+0x5A0.
#include "net/netmsg.h"

struct CNetMsgBlocks : CNetMsgHeader
{
    int a[8];                   // +0x10
    int b[8];                   // +0x30

    bool Receive(int *outA, int *outB);
};

// FUNCTION: 0x000FBCE0
bool CNetMsgBlocks::Receive(int *outA, int *outB)
{
    if (flags & NETMSG_PENDING) {
        for (int i = 0; i < 8; i++) {
            outA[i] = a[i];
            outB[i] = b[i];
        }
        flags &= ~NETMSG_PENDING;
        return true;
    }
    return false;
}
