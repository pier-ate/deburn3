// The message NETMSGTYPE_PEERS: how far the sending console has come with reaching each of the other players' consoles: eight player ids
// (+0x10) and a state for each (+0x30, ENatState in net/netsession.h; it can also say that the attempt has failed). The handler 0xFE2C0
// finds the sender and lets Receive copy both lists into his record (player+0x580, +0x5A0).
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

// FUNCTION: 0x000FBCE0
bool CNetMsgPeers::Receive(int *outIds, int *outStates)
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
