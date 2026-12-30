// CB3PlayerCar::SetCar (0x18E670): gives a player's racer a car by its id. Its only callers are the menus' two show cars
// (frontend/widgets/carview.cpp), with all bits set for "no car".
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
#include "core/inobject.h"
#include <new>
#include "core/defs.h"
#include "core/conv.h"
#include "core/basis.h"                 // LookBasisCall (0xBFB50)
#include "ai/b3aicar.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "gamemodes/onlinemodeglobals.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "cg1/statemachine.h"
#include "ai/airoad.h"
#include "game/input.h"
#include "vehicle/vehiclemodel.h"
#include "audio/sound3d.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/snapshotbuffer.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "camera/cameratuning.h"
#include "vehicle/crashdirector.h"
#include "vehicle/collidingbody.h"
#include "render/viewrender.h"
#include "core/matrix.h"
#include "gamemodes/offlinemodes.h"
#include "game/b3game.h"
#include "world/eventdata.h"
#include <stddef.h>
#include <string.h>
#include "game/memoryblock.h"
#include "app/feloadtask.h"
#include "app/racetask.h"
#include "cg1/audioengine.h"
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the original's order.
const float krHalfCategory    = 0.5f;
const float krQuarterCategory = 0.25f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants489(float r) { return r * krHalfCategory + r * krQuarterCategory; }

extern const int g_vehicleCategory[0x43];                   // 0x0039FEA8 (frontend/online/gameoptions.h)

// FUNCTION: 0x0018e670
void CB3PlayerCar::SetCar(CgsID id)
{
    m_carIdLo = (int)id;
    m_carIdHi = (int)(id >> 32);
    int index = FindCarIndex(id);
    if (index == -1)
        m_carCategory = 0;
    else
        m_carCategory = g_vehicleCategory[index];
}
#include "world/entitymgr.h"
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "gamemodes/carparts.h"
#include "ai/airoad.h"
#include "fx/effectsmanager.h"
#include "cg1/viewcamera.h"
#include "render/graphicsmgr.h"
#include "core/matrix.h"
#include "assets/idlist.h"
#include "world/eventmarkers.h"
#include "game/memoryblock.h"
