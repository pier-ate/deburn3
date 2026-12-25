// The front-end screens' view of the load queue (core/loadqueue.h's CLoadQueue at 0x004AEDDC,
// g_game+0x7C3C). core/loadqueue.h includes <xtl.h> through cg1/hddfile.h, which clashes with
// cg1/twod.h's own D3DDevice_SetPalette declaration, so screens that also need the 2D library
// declare only what they call. MERGE ITEM: make cg1/twod.h and <xtl.h> compatible, then include
// core/loadqueue.h instead.
#ifndef FRONTEND_SCREENLOAD_H
#define FRONTEND_SCREENLOAD_H

#ifndef CORE_LOADQUEUE_H
class CLoadQueue
{
public:
    // 0x11240: queues a whole-file load; everything on the stack (ret 0x14).
    int Load(const char *name, bool *done, void *buffer, int size);
};
#endif

#include "core/inobject.h"
#define g_loadQueue IN_OBJECT(g_game, 0x7c3c, CLoadQueue *)  // 0x004AEDDC (g_game+0x7C3C)

#endif
