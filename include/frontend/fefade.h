// The front-end fade/colour block at 0x557880 (g_feFade), split out of frontend/screenmgr.h (esc54)
// so gamemodes/modec.h's CFeObject view (the same object) can forward Reset to it without the
// whole screen manager. MERGE ITEM: one CFrontEnd class for 0x557880..0x559080.
#ifndef FRONTEND_FEFADE_H
#define FRONTEND_FEFADE_H

#include "core/vec4.h"

struct CFeFade { CVec4 colour; void Reset(); void Func_63050(); /* 0x63050 this=ESI, p245 */ };       // 0x557880, Reset = 0x63670 (this EAX)

#endif
