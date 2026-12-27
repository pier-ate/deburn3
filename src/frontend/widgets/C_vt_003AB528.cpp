// A list of up to nine entries (g_widgetMgr+0xE38). Only the function that frees it is left in the game; no code is known that
// fills it.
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
#include "frontend/C_vt_003AB528.h"
#include "frontend/C_vt_003AB4C8.h"
#include "frontend/feheaploop.h"        // FreeInLoop

// The file's own constants, in the game's order.
extern const float g_k398CC0 = 240.0f;                   // 0x00398CC0 the copy of this number that all code reads
#define krListCentreY g_k398CC0
const float krListTextSize = 30.0f;

const float krRowRise = krTilePixels * 2.0f;                            // 0x00571FD4 32

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants325(float r) { return r * krListCentreY + r * krListTextSize + r * krMenuIndent; }

// FUNCTION: 0x000eefd0
// Slot 1: takes the list off the screen. Must use FreeInLoop.
void C_vt_003AB528::Release()
{
    int layer = m_layer;
    m_active = false;
    for (int i = 0; i < m_count; i++) {
        FreeInLoop(layer, m_items[i]);
        m_items[i] = 0;
    }
}

