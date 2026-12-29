// The message NETMSGTYPE_PEERS: which players the sending console can reach (+0x10, eight ids) and how (+0x30, eight
// states). The handler 0xFE2C0 finds the sender and lets Receive copy both lists into his record (player+0x580, +0x5A0).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "net/netmsg.h"

// Type 9: which of the other players the sender's console can reach, as player ids (-1 = none) and a state for each.
struct CNetMsgNATData : CNetMsgHeader
{
    int ids[8];                   // +0x10
    int states[8];                   // +0x30

    bool Receive(int *outIds, int *outStates);
};

// FUNCTION: 0x000FBCE0
bool CNetMsgNATData::Receive(int *outIds, int *outStates)
{
    if (flags & NETMSG_PENDING) {
        for (int i = 0; i < 8; i++) {
            outIds[i] = ids[i];
            outStates[i] = states[i];
        }
        flags &= ~NETMSG_PENDING;
        return true;
    }
    return false;
}
