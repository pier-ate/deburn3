// deburn3 web build: port/xbeleaves/leafcheck.cpp runs the XBE's own x86 bytes (B3_LEAFCHECK diagnostics); there is
// no x86 to run them on here.
#include <stdio.h>

int PortLeafCheck()
{
    fprintf(stderr, "deburn3: B3_LEAFCHECK needs the x86 build\n");
    return 1;
}
