// C_vt_003B11A0. Part of vehiclemodel.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/consts/movetime.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include <new>
#include "core/defs.h"
#include "core/conv.h"
#include "core/basis.h"                 // LookBasisCall (0xBFB50)
#include "ai/aidriver.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "cg1/statemachine.h"
#include "ai/airoad.h"
#include "game/input.h"
#include "vehicle/vehiclemodel.h"
#include "audio/sound3d.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "camera/cameratuning.h"
#include "vehicle/crashprops.h"
#include "vehicle/vtcar.h"
#include "render/water.h"
#include "core/matrix.h"
#include "gamemodes/modes007.h"
#include "game/raceobj.h"
#include "world/worldenv.h"
#include <stddef.h>
#include <string.h>
#include "game/locks.h"
#include "app/feloadtask.h"
#include "app/racetask.h"
#include "cg1/audioengine.h"
#include "gamemodes/statustable_aae48.h"

// The file's own constants, in the game's order (row 489 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krHalfCategory    = 0.5f;
const float krQuarterCategory = 0.25f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants489(float r) { return r * krHalfCategory + r * krQuarterCategory; }

extern const int g_vehicleCategory[0x43];                   // 0x0039FEA8 (frontend/online/screens_C_vt_003ABECC.h)

// FUNCTION: 0x0018e670
void CB3PlayerCar::SetCar(CgsID id)
{
    m_1970 = (int)id;
    m_1974 = (int)(id >> 32);
    int index = FindCarIndex(id);
    if (index == -1)
        m_1980 = 0;
    else
        m_1980 = g_vehicleCategory[index];
}
#include "debug/entitymgr.h"
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "gamemodes/carparts.h"
#include "ai/airoad.h"
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "render/graphicsmgr.h"
#include "core/matrix.h"
#include "assets/idlist.h"
#include "vehicle/vehiclemodelset.h"
#include "game/locks.h"
