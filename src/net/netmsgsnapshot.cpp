// 0x104410: receiving a block of a snapshot, a message of variable length (payload size at +0x10, data at +0x18).
// The start-up of the voice chat, 0x104440, stands behind it in memory (voiceinit.cpp).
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
#include "core/inobject.h"
#include <string.h>
#include "net/netmsg.h"
#include "net/netvoice.h"

// FUNCTION: 0x00104410
bool CNetMsgData::Receive(void *out)
{
    if (flags & NETMSG_PENDING) {
        memcpy(out, data, size);
        flags &= ~NETMSG_PENDING;
        return true;
    }
    return false;
}
