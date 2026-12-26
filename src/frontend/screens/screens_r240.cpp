// screens_r240. Part of C_vt_003ABF04.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include "frontend/online/screens_C_vt_003ABF04.h"
#include <stdlib.h>
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "gamemodes/modec.h"
#include "audio/soundmgr.h"
#include "frontend/feheap.h"
#include "frontend/C_vt_003AC150.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "hud/hudwidget.h"
#include "cg1/wstring.h"
#include "cg1/fenode.h"
#include "frontend/fetextrecord.h"
#include "game/racers.h"
#include "core/rdataconst.h"
#include "vehicle/collisionhull.h"      // Vec4Min
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 240 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBoardColumnWidth = 140.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants240(float r) { return r * krBoardColumnWidth + r * krPopupWidth; }

static inline int RowKey(const SOnlineBoardRow &row) { return *(const int *)&row.m_pad30[4]; }

// FUNCTION: 0x0008a2f0
// Slot 3 (this unused): replaces the board row that has the same key as `arg`.
void C_vt_003ABF04::Slot3(int arg)
{
    const SOnlineBoardRow *row = (const SOnlineBoardRow *)arg;
    for (int i = 0; i < 8; i++) {
        if (g_onlineBoard[i].m_used && RowKey(g_onlineBoard[i]) == RowKey(*row)) {
            g_onlineBoard[i] = *row;
            g_onlineBoard[i].m_used = 1;
            return;
        }
    }
}
