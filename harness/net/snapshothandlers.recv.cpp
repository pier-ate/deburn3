// The real CNetMsgNATData::Receive (0xFBCE0), the tail-call target of NATDataMessageArrivedCallback.
#include "../../src/net/netmsgpeers.cpp"

// Stand-in for CNetMsgData::Receive (0x104410, src/net/netmsgsnapshot.cpp; this=EAX, out=EDX).
#include <string.h>
struct CNetMsgData : CNetMsgHeader { int size; int offset; char data[1]; bool Receive(void *out); };
bool CNetMsgData::Receive(void *out)
{
    if (flags & NETMSG_PENDING) {
        memcpy(out, data, size);
        flags &= ~NETMSG_PENDING;
        return true;
    }
    return false;
}
