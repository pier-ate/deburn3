// Dotted-quad IP address helpers and 16-bit sequence arithmetic for the online session.
#include <stdio.h>
#include "net/ipoctets.h"

// Network player record (0x4DB0 bytes, eight of them inside the session at +0x9A60). Only the
// address fields are used here.
struct CNetPlayerAddr
{
    char     pad[0x14];
    char     addrText[16];      // +0x14 "a.b.c.d"
    unsigned addr;              // +0x24 host order

    void SetAddress(unsigned int ip);
};

// FUNCTION: 0x000FBDD0
unsigned int IpFromString(const char *text)
{
    int a, b, c, d;
    sscanf(text, "%d.%d.%d.%d", &a, &b, &c, &d);
    return ((a * 256 + b) * 256 + c) * 256 + d;
}

// FUNCTION: 0x000FBE20
void IpToString(char *text, unsigned int ip)
{
    SIpOctets o(ip);
    _snprintf(text, 16, "%d.%d.%d.%d", o.a, o.b, o.c, o.d);
}

// Distance from b forward to a on a 16-bit clock that wraps. Values inside `window` of the wrap
// point are treated as having wrapped.
// FUNCTION: 0x000FBE60
unsigned short SeqDiff(unsigned short a, unsigned short b, unsigned short window)
{
    if (a < window && b > (unsigned short)(0xFFFF - window))
        return a - b + 0xFFFF;
    return a - b;
}

// FUNCTION: 0x000FBE80
void CNetPlayerAddr::SetAddress(unsigned int ip)
{
    if (addr != ip) {
        addr = ip;
        SIpOctets o(ip);
        _snprintf(addrText, 16, "%d.%d.%d.%d", o.a, o.b, o.c, o.d);
    }
}
