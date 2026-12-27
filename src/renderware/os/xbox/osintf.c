/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/os/xbox/osintf.c: what is left of the operating system interface.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x0036D0DC
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/os/xbox/osintf.c#1 $";

// FUNCTION: 0x001E8260
RwBool _rwpathisabsolute(const RwChar *path)
{
    if (path[0] == '\\' ||
        (((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')) && path[1] == ':')) {
        return TRUE;
    }
    return FALSE;
}
