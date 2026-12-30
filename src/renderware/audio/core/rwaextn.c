/*
 * RenderWare Audio, core: file name extensions.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwabase.h"

/* what follows the last '.' of a name, or the name itself. An empty name has it search the memory in front of it */
// FUNCTION: 0x001F5670
const RwChar *_rwaFindExtension(const RwChar *name)
{
    const RwChar *start = name;

    while (*name) {
        name++;
    }
    while (*name != '.') {
        name--;
        if (name == start) {
            return start;
        }
    }
    return name + 1;
}
