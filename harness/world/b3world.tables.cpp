// (q30x) Stand-ins for the three car tables that vehicle/aicarphysics.cpp, networkcarphysics.cpp and localplayercar.cpp own: only their addresses matter here
// (0x1A99F0 stores them), so each has another value.
#include "vehicle/cartables.h"

extern const SRaceCarTable g_vtNetworkCar = { { 0, 0, 0, 0, (const void *)1, 0 }, 0, 0, 0, 0 };
extern const SLocalCarTable g_vtLocalCar = { { (const void *)2, 0, 0, 0, (const void *)2, 0 }, 0, 0, 0, 0 };
extern const SRaceCarTable g_vtAICar = { { 0, 0, 0, 0, (const void *)3, 0 }, 0, 0, 0, 0 };
