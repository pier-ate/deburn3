/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/plcore/rwstring.c: the string functions the library calls through the engine.
 */
#include "renderware/rwcore.h"
#include <stdio.h>
#include <string.h>

// GLOBAL: 0x0036CCD0
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/plcore/rwstring.c#1 $";

/* without regard to upper and lower case, for the letters A to Z only; 0, "equal", also when one of the strings is NULL */
// FUNCTION: 0x001E39A0
static int StrICmp(const RwChar *string1, const RwChar *string2)
{
    RwChar c1, c2;

    if (string1 && string2) {
        do {
            c1 = *string1;
            c2 = *string2;
            if (c1 >= 'A' && c1 <= 'Z') {
                c1 += 'a' - 'A';
            }
            if (c2 >= 'A' && c2 <= 'Z') {
                c2 += 'a' - 'A';
            }
            if (c1 != c2) {
                return c1 - c2;
            }
            string1++;
            string2++;
        } while (c1 != '\0' && c2 != '\0');
        if (c1 != c2) {
            return c1 - c2;
        }
    }
    return 0;
}

// FUNCTION: 0x001E39F0
static RwChar *StrUpr(RwChar *string)
{
    if (string) {
        RwChar *p = string;

        while (*p != '\0') {
            RwChar c = *p;

            if (c >= 'a' && c <= 'z') {
                c -= 'a' - 'A';
                *p = c;
            }
            p++;
        }
    }
    return string;
}

// FUNCTION: 0x001E3A20
static RwChar *StrLwr(RwChar *string)
{
    if (string) {
        RwChar *p = string;

        while (*p != '\0') {
            RwChar c = *p;

            if (c >= 'A' && c <= 'Z') {
                c += 'a' - 'A';
                *p = c;
            }
            p++;
        }
    }
    return string;
}

// FUNCTION: 0x001E3A50
static RwChar *StrChr(const RwChar *string, int findThis)
{
    RwChar *result = NULL;
    RwChar  find = (RwChar)findThis;
    RwChar  c;

    do {
        c = *string;
        if (c == find) {
            result = (RwChar *)string;
            break;
        }
        string++;
    } while (c != '\0');
    return result;
}

// FUNCTION: 0x001E3A70
static RwChar *StrRChr(const RwChar *string, int findThis)
{
    RwChar *result = NULL;
    RwChar  find = (RwChar)findThis;
    RwChar  c;

    do {
        c = *string;
        if (c == find) {
            result = (RwChar *)string;
        }
        string++;
    } while (c != '\0');
    return result;
}

// FUNCTION: 0x001E3A90
RwBool _rwStringOpen(void)
{
    RWSRCGLOBAL(stringFuncs).vecSprintf = sprintf;
    RWSRCGLOBAL(stringFuncs).vecVsprintf = vsprintf;
    RWSRCGLOBAL(stringFuncs).vecStrcpy = strcpy;
    RWSRCGLOBAL(stringFuncs).vecStrncpy = strncpy;
    RWSRCGLOBAL(stringFuncs).vecStrcat = strcat;
    RWSRCGLOBAL(stringFuncs).vecStrncat = strncat;
    RWSRCGLOBAL(stringFuncs).vecStrrchr = StrRChr;
    RWSRCGLOBAL(stringFuncs).vecStrchr = StrChr;
    RWSRCGLOBAL(stringFuncs).vecStrstr = strstr;
    RWSRCGLOBAL(stringFuncs).vecStrcmp = strcmp;
    RWSRCGLOBAL(stringFuncs).vecStrncmp = strncmp;
    RWSRCGLOBAL(stringFuncs).vecStricmp = StrICmp;
    RWSRCGLOBAL(stringFuncs).vecStrlen = strlen;
    RWSRCGLOBAL(stringFuncs).vecStrUpr = StrUpr;
    RWSRCGLOBAL(stringFuncs).vecStrLwr = StrLwr;
    RWSRCGLOBAL(stringFuncs).vecStrtok = strtok;
    RWSRCGLOBAL(stringFuncs).vecSscanf = sscanf;
    return TRUE;
}
