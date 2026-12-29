// The real CNetMsgPeers::Receive (0xFBCE0), the tail-call target of NATDataMessageArrivedCallback.
#include "../../src/net/netmsgpeers.cpp"

// Stand-in for CNetMsgData::Receive (0x104410, src/net/netmsgsnapshot.cpp; this=EAX, out=EDX).
#include <string.h>
bool CNetMsgData::Receive(void *out)
{
    if (flags & NETMSG_PENDING) {
        memcpy(out, data, size);
        flags &= ~NETMSG_PENDING;
        return true;
    }
    return false;
}
