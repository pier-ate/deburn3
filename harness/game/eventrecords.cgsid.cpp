// CgsIDToString (0x1AECC0, buf=EDI): a copy of the cg1 valuedb_001 body, and the 64-bit helpers it
// needs (crtstr.h), and CgsIDFromString (0x1AEAA0, name=EAX): the real body too since h14c, because the
// whole-program link sees through it (it writes no memory).
#define CRTSTR_NO_STRNICMP              // eventrecords.drv.cpp has its own
#define OWN_g_crashSetup1P            // (b6x) config/inobject_keep.txt
#define OWN_g_eventList
#define OWN_g_onlineSetup
#define OWN_g_raceOver
#include "assets/crtstr.h"
#include "cg1/cgsid.h"

CgsID CgsIDFromString(const char *name)
{
    CgsID id = 0;
    int i;
    for (i = 0; i < CGSID_MAX_CHARS; i++) {
        char c = name[i];
        if (c == 0)
            break;
        id *= 40;
        if (c == '_')
            id += 39;
        else if (c >= 'a')
            id += c - 'a' + 13;
        else if (c >= 'A')
            id += c - 'A' + 13;
        else if (c >= '0')
            id += c - '0' + 3;
        else if (c == '/')
            id += 2;
        else if (c == '-')
            id += 1;
    }
    for (; i < CGSID_MAX_CHARS; i++)
        id *= 40;
    return id;
}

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
