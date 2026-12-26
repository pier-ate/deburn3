// CgsID <-> text, config/tu_split.csv tu 518.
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "cg1/cgsid.h"

// FUNCTION: 0x001aeaa0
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

// FUNCTION: 0x001aecc0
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

// FUNCTION: 0x001aed30
void CgsIDToTrimmedString(CgsID id, char *buf)
{
    CgsIDToString(id, buf);
    for (char *p = &buf[CGSID_MAX_CHARS - 1]; *p == ' ' && p >= buf; p--)
        *p = 0;
}
