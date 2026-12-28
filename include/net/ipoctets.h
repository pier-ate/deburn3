// The four octets of a host-order IPv4 address, for "%d.%d.%d.%d" (IpToString 0xFBE20,
// CNetPlayerAddr::SetAddress 0xFBE80, CNetPlayer::SendMessages 0x1B6E10).
#ifndef NET_IPOCTETS_H
#define NET_IPOCTETS_H

// Must stay `int` members set by a constructor, with the 16-bit cast of the top octet.
struct SIpOctets
{
    int a, b, c, d;             // a.b.c.d

    SIpOctets(unsigned int ip)
    {
        a = (unsigned short)(ip >> 24) & 0xFF;
        b = (ip >> 16) & 0xFF;
        c = (ip >> 8) & 0xFF;
        d = ip & 0xFF;
    }
};

#endif
