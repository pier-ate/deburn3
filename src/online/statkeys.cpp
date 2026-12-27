// Online stat/ranking screen helpers (config/tu_split.csv: 0xB4A20-0xB50C0).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 277 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants277(float r) { return r * krPopupTop + r * krPopupWidth; }
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "net/netsession_min.h"
#include "online/statkeys.h"
#include <string.h>
#include "cg1/lobbyclient.h"
#include "cg1/unicode.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "assets/vehicledb.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "game/savegame.h"

// FUNCTION: 0x000b4a90
void __stdcall ShowLobbyError(int code)
{
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    const unsigned short *text = g_textBank->strings[g_netSession.ErrorTextId(code)];
    FeSetPrompt(2, text, 0, false);
}
extern void (*g_onlineFree)(void *mem);     // 0x007593D8

// (q38x) Two places on the screen; nothing reads them.
#include "core/vec2.h"
CVec2 g_unread406250(200.0f, 120.0f);                    // 0x00406250
CVec2 g_unread406258(220.0f, 120.0f);                    // 0x00406258
