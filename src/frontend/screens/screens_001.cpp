// Front-end screen C_vt_003AC064 (g_screenMgr+0xD88): its activation (config/tu_split.csv tu 175,
// 0x70B40-0x70BEF, .CRT$XCU segment 155..182: headers H1 H2 H3 H5 H4 H6 H7).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 187 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants187(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x00070b40
// Matches with the SetCurrentScreen globals escaped in the driver (the game takes their addresses).
bool C_vt_003AC064::Show(int index)
{
    SetCurrentScreen(this);
    ((C_vt_003AC064 *)g_feFade.m_screen)->m_flag = false;
    g_widgetMgr.m_w5B58.Setup(4, 0, 0, index, 1, 1);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
    g_widgetMgr.m_w0A98.SetText(9, g_textBank->strings[g_feStepTextIds[index]]);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const int g_feStepTextIds[4] = { 3250, 3251, 3252, 3253 }; // 0x0038E9BC
// ==== end of data ====
