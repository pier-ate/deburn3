// camera_r439. Part of cameratuning.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// (q37x) All code reads this file's copy of the header's pi/180 (0x003A1248): its name for the other files.
#define krDegToRad g_k3A1248
extern const float g_k3A1248;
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include <xmmintrin.h>
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"
#include "camera/C_vt_003A94FC.h"
#include "camera/C_vt_003A9C28.h"
#include "camera/C_vt_003A9AB8.h"
#include "race/flowrecord.h"
#include "world/trafficnet.h"
#include "traffic/trafficcar.h"
#include "render/water.h"
#include "core/maths.h"
#include "core/byval.h"                 // Get
#include "core/conv.h"
#include "score/scoregate.h"           // CMoveSegment::RecipExtent
#include <string.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "vehicle/vehiclesim.h"
#include "game/raceobj.h"
#include "ai/aiavoidance.h"
#include "ai/airoad.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "game/racers.h"
#include "input/options.h"
#include <stdio.h>

// The file's own constants, in the game's order (row 439 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krShotStep = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants439(float r) { return r * krShotStep; }
void ReleaseSlot(unsigned __int64 id);

// ---- the shots' slot-1 'stop' bodies (CPlayerFlow_Stop+0xA7 at the race -> front-end exit) ----
// FUNCTION: 0x0015e040
// Releases the shot's replay camera slot (the 64-bit id at +0x20).
void C_vt_003A975C::V01()
{
    ReleaseSlot(*(const unsigned __int64 *)((const char *)this + 0x20));
}
