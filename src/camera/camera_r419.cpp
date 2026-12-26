// camera_r419. Part of camera_001.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/oldnames.h"
#include "cg1/cgsid.h"
#include "camera/tracktables.h"

// The file's own constants, in the game's order (row 419 of config/xcu/header_profiles.csv; q7x): the ten special events, their two texts
extern const CgsID g_specialEvents[NUM_SPECIAL_EVENTS] = {      // 0x0039E880
    0x13F2A13A4AB65454ui64, 0x13F2A138626E5A94ui64, 0x13F2A1376E4A6714ui64, 0x13F2A13FEAD63A94ui64,
    0x13F2A136616E40D4ui64, 0x13F2A1393DDA3454ui64, 0x13F2A13BA040EC95ui64, 0x13F2A13C330B0C95ui64,
    0x13F2A143415440D4ui64, 0x11E916D6FCA9F855ui64,
};
extern const int g_modeTextIdsOff1[10] = { 1818, 1820, 1821, 1822, 2460, 2461, 1824, 1825, 1819, 1827 }; // 0x0039E8D0
extern const int g_modeTextIdsOn1[10] = { 1773, 1764, 1771, 1765, 1768, 1767, 2464, 2465, 1770, 2467 }; // 0x0039E8F8

// FUNCTION: 0x00158610
// The index is stepped through a reference: LTCG then does not treat the call as pure, and the caller 0xDF960 keeps no
// register over it, as in the game (i2w: 0xDF960 99 -> 8 with this body).
bool IsSpecialEvent(CgsID id)
{
    int i;
    int &n = i;
    n = 0;
    for (; i < NUM_SPECIAL_EVENTS; i++) {
        if (id == g_specialEvents[i])
            return true;
    }
    return false;
}
