// goalslot. Part of loadscreen.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "frontend/loadscreen.h"
#include "frontend/fesprite.h"
#include "hud/hudwidget.h"
#include "game/savegame.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "game/eventrequest.h"
#include "frontend/screenmgr.h"
#include "frontend/feheap.h"
#include "frontend/fetext.h"
#include "game/racers.h"
#include "frontend/fecommon.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"           // FindTrackIndex
#include "gamemodes/gamemode.h"
#include "app/racetask.h"
#include "cg1/cgsid.h"
#include "fx/fxtypes.h"
#include "cg1/packedtexture.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"                // g_fileDevice
#include "game/locks.h"
#include "cg1/spheretree.h"               // CPackedTable
#include "app/feloadtask.h"               // FixupTextureTable
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "frontend/randomunlock.h"         // g_feRandom
#include <string.h>
#include <float.h>
#include "render/graphicsmgr.h"
#include "gamemodes/statustable_aae48.h"
#include "app/appstate.h"
#include "frontend/menuflow.h"
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"
#include "core/vec4init.h"
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x000627b0
// The goal slot after `cur` whose goal car key is `key` (or key 4 = any); -1 = none.
// `plain` set: scan the whole goal table instead of the request's slot list (+0xE4, count +0x35C).
int __stdcall FindGoalSlot(CFrontEndRequest *req, int cur, int key, bool plain)
{
    CONV_STACK(req); CONV_STACK(cur);
    if (plain) {
        for (int i = cur + 1; i < 20; i++)
            if (g_goalCarTable[i] == key || key == 4)
                return i;
    } else {
        int n = *(signed char *)((char *)req + 0x35C);
        int i = 0;
        if (i < n) {
            const int *p = (const int *)((char *)req + 0xE4);
            do {
                int v = *p;
                if (v != -1 && v > cur && (g_goalCarTable[v] == key || key == 4))
                    return ((const int *)((char *)req + 0xE4))[i];
                i++; p++;
            } while (i < n);
        }
    }
    return -1;
}
#include "core/startvalue.h"
#include "core/vec4init.h"
