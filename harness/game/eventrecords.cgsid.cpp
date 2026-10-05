// CgsIDToString (0x1AECC0, buf=EDI): a copy of the cg1 valuedb_001 body, and the 64-bit helpers it
// needs (crtstr.h). (CgsIDFromString stays a stand-in in the driver.)
#include "assets/crtstr.h"
#include "cg1/cgsid.h"

void CgsIDToString(CgsID id, char *buf)
{
    for (int i = CGSID_MAX_CHARS - 1; i >= 0; i--) {
        char c;
        char digit = id % 40;
        if (digit == 39)
            c = '_';
        else if (digit >= 13)
            c = digit + 'A' - 13;
        else if (digit >= 3)
            c = digit + '0' - 3;
        else if (digit == 2)
            c = '/';
        else if (digit == 1)
            c = '-';
        else if (digit == 0)
            c = ' ';
        else
            c = 0;
        buf[i] = c;
        id /= 40;
    }
    buf[CGSID_MAX_CHARS] = 0;
}
