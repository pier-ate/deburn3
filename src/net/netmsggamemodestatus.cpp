// Net message: one-byte event (type 0x14, sent reliably). Embedded in every player car at +0x1640;
// posted from the race-state code (0x27FF2, 0x280B2, 0x286D2, 0x2B7A2).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "net/netmsg.h"

// Despite its name it says nothing about a car: it carries a step of the online game mode, which the receiver hands to
// CB3StageLogic::SetGameModeStatusMessageArrived.
struct CNetMsgGameModeStatus : CNetMsgHeader
{
    unsigned char status;        // +0x10

    void Post(unsigned char ev);
};

// FUNCTION: 0x000FBD50
void CNetMsgGameModeStatus::Post(unsigned char ev)
{
    unsigned char f = flags;
    if (f & NETMSG_PENDING)
        return;

    status = ev;
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xFFFF)
        clock = 0;
    if (f & NETMSG_STALE)
        flags = f & ~NETMSG_STALE;
    type = 0x14;
    stamp = clock;
    reliable = 1;
    flags |= NETMSG_PENDING;
}
