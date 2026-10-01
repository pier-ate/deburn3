// Net message: a player's voice-chat state (type 0x11). Lives at +0xC58 in the per-player object;
// 0x9FBCA posts it with a state derived from the voice status (0x001044E0).
#include "net/netmsg.h"

struct CNetMsgVoiceState : CNetMsgHeader
{
    unsigned char state;        // +0x10

    void Post(unsigned char st);
};

// FUNCTION: 0x000FBD90
void CNetMsgVoiceState::Post(unsigned char st)
{
    unsigned char f = flags;
    if (f & NETMSG_PENDING)
        return;

    state = st;
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xFFFF)
        clock = 0;
    if (f & NETMSG_STALE)
        flags = f & ~NETMSG_STALE;
    type = 0x11;
    stamp = clock;
    flags |= NETMSG_PENDING;
}
