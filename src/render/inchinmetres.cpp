// Constants only, with the start-up functions of those from the headers (0x263A20 on). In the game this is probably one file
// with 0x458C0, which stands in blursetup.cpp.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

// An inch in metres. So far above the road lie the scrapes (scrapes.cpp) and the collision triangles that the debug display draws
// (vehicle/debugdisplay.cpp); both have it as a number, which reads this one in the game.
extern const float g_k387EF8 = 0.0254f;                  // 0x00387EF8

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
