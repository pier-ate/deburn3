// net_r348: the game's source file of row 348 of config/xcu/header_profiles.csv. Part of net_009.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/oldnames.h"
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
