// Front-end screens C_vt_003ABE94 / C_vt_003AC064 slot 0 (config/tu_split.csv tu 243,
// 0x8D6C0-0x8D753, .CRT$XCU segment 232: headers H1 H2 H3 H5 H4 H6).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 244 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants244(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"

// FUNCTION: 0x0008d6c0
// Slot 0 of both C_vt_003ABE94 (g_screenMgr+0x37F4) and C_vt_003AC064 (+0xD88): the "press
// start" wait. Once pad 0 confirms, start the fade-out.
void C_vt_003ABE94::Slot0()
{
    if (g_feFade.m_phase == 5 && g_game.input.MenuAccept(0))
        BeginScreenExit(false);
}
