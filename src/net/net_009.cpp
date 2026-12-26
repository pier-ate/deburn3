// Dotted-quad IP address helpers and 16-bit sequence arithmetic for the online session.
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
#include "core/consts/oldnames.h"
#include <stdio.h>
#include "net/ipoctets.h"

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
