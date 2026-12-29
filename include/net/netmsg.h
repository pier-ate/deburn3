// Network message slots: small fixed-layout records, most of them in the player's record (CNetPlayer, from
// +0x5C0 on: +0x1640 the game mode's, +0xC58 the voice state's ...). Byte 0 holds the slot flags; bit 0 means "a message
// is pending" (set by the poster, cleared once the message is consumed).
#ifndef NET_NETMSG_H
#define NET_NETMSG_H

enum
{
    NETMSG_PENDING = 0x01,              // waits to be sent, or arrived and not read yet
    NETMSG_STALE   = 0x02,              // handed to the transport already: not sent again until the poster clears it
};

// CNetMsgHeader::reliable.
enum
{
    NETMSGREL_RELIABLE = 0x01,          // sent again until a receipt comes back
    NETMSGREL_ACK      = 0x02,          // a receipt: the header of the message comes back with this in place of its own bits
    NETMSGREL_NACK     = 0x04           // the same, but the message was refused (another game, or an unknown sender)
};

// CNetMsgHeader::type: what a message is. The number is given with RegisterMessageType, and each has its place in the player's
// record (CNetPlayer::RegisterMessages 0x100CD0). 7 is not used.
enum ENetMsgType
{
    NETMSGTYPE_CLOCK       = 0x01,      // asks for the other console's clock, and its answer (cg1/online/netclock.cpp, netpeers.cpp)
    NETMSGTYPE_VOICE       = 0x02,      // speech
    NETMSGTYPE_HEADSET     = 0x03,      // whose turn it is to talk: one asks, the others accept or refuse (HEADSETSTATUS_)
    NETMSGTYPE_NAT_TEST    = 0x04,      // is there a way to the other console?
    NETMSGTYPE_NAT_5       = 0x05,      // registered beside 4, without a reader
    NETMSGTYPE_CONNECT     = 0x06,      // the first message; only its arrival counts
    NETMSGTYPE_CAR         = 0x08,      // where the player's car is
    NETMSGTYPE_PEERS       = 0x09,      // which consoles this one can reach
    NETMSGTYPE_HELLO       = 0x0A,
    NETMSGTYPE_START       = 0x0B,      // when the countdown starts
    NETMSGTYPE_RESULT      = 0x0C,      // the player's result
    NETMSGTYPE_PING        = 0x0D,
    NETMSGTYPE_PONG        = 0x0E,
    NETMSGTYPE_KEEP_ALIVE  = 0x0F,
    NETMSGTYPE_NEW_HOST    = 0x10,
    NETMSGTYPE_VOICE_STATE = 0x11,
    NETMSGTYPE_SNAP_HEADER = 0x12,      // the replay of the winner: its header, then its blocks (vehicle/snapshotbuffer.h)
    NETMSGTYPE_SNAP_BLOCK  = 0x13,
    NETMSGTYPE_MODE_STATUS = 0x14       // the state of the game mode (CNetMsgGameModeStatus)
};

// Common 16-byte header. The payload starts at +0x10.
struct CNetMsgHeader
{
    unsigned char  flags;       // +0x00 NETMSG_*
    unsigned char  dest;        // +0x01 the id of the game it belongs to (CNetSession::m_gameId), 0xFF = none
    unsigned char  reliable;    // +0x02 NETMSGREL_*
    char           type;        // +0x03 NETMSGTYPE_, -1 = none
    int            senderId;         // +0x04 the sender's player id (CNetPlayer::SendMessages), -1 = none
    int            receiverId;         // +0x08 the receiver's player id, -1 = none. Both stay as they are in a receipt
    unsigned short stamp;       // +0x0C network clock when posted (16-bit, wraps; see SeqDiff)
    short          padE;        // +0x0E

    // Must keep the order of the assignments (0xFBEF4, 0xFBF89).
    void Reset()
    {
        flags = 0;
        senderId = -1;
        receiverId = -1;
        dest = 0xFF;
        stamp = 0xFFFF;
        type = -1;
        reliable = 0;
    }
};

// 16-bit network clock (low word; 0xFFFF = not running). Compared with SeqDiff and
// the 0x5555/0xAAAA window tests of the receive handlers (0xFE230).
extern int g_netClock;          // 0x004A1D84

#endif
