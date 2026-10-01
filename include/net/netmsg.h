// Network message slots: small fixed-layout records embedded in game objects (player cars at
// +0x1640, the race object at +0xC58, ...). Byte 0 holds the slot flags; bit 0 means "a message
// is pending" (set by the poster, cleared once the message is consumed).
#ifndef NET_NETMSG_H
#define NET_NETMSG_H

enum
{
    NETMSG_PENDING = 0x01,
    NETMSG_STALE   = 0x02,
};

// Common 16-byte header. The payload starts at +0x10.
struct CNetMsgHeader
{
    unsigned char  flags;       // +0x00 NETMSG_*
    unsigned char  dest;        // +0x01 0xFF = none
    unsigned char  reliable;    // +0x02
    char           type;        // +0x03 message id, -1 = none
    int            seq;         // +0x04 -1 = none
    int            ack;         // +0x08 -1 = none
    unsigned short stamp;       // +0x0C network clock when posted (16-bit, wraps; see SeqDiff)
    short          padE;        // +0x0E

    // Inlined everywhere (0xFBEF4, 0xFBF89...): the store order is the source order.
    void Reset()
    {
        flags = 0;
        seq = -1;
        ack = -1;
        dest = 0xFF;
        stamp = 0xFFFF;
        type = -1;
        reliable = 0;
    }
};

// 16-bit network clock (low word; 0xFFFF = not running). Compared with SeqDiff (net_009) and
// the 0x5555/0xAAAA window tests of the receive handlers (0xFE230).
extern int g_netClock;          // 0x004A1D84

#endif
