// The four octets of a host-order IPv4 address, for "%d.%d.%d.%d" (IpToString 0xFBE20,
// CNetPlayerAddr::SetAddress 0xFBE80, the lobby's found-game list 0x1B6E10).
#ifndef NET_IPOCTETS_H
#define NET_IPOCTETS_H

// i3n: `int` members set by a constructor make VC compute all four octets before the first push; the 16-bit cast of
// the top octet keeps the game's redundant `and ecx, 0xff` behind `shr ecx, 24`.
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
