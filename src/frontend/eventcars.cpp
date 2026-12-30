// Choosing the opponents' cars and colours at random for an event.
#include "game/eventrequest.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "core/random.h"
#include "frontend/randomunlock.h"      // g_feRandom

enum { kNumCarShades = 3 };

// The only two of the special cars (VCLASS_HSPC) that opponents can get here.
static const CgsID kHspcCarA = 0x790798FBA1192600ui64;      // HSPCCAR24
static const CgsID kHspcCarB = 0x790798FBA11A2000ui64;      // HSPCCAR25

// g_carIds[0]. Must be written as a number, not read from the table.
static const CgsID kFirstCarId = 0x5B55839B95EB4000ui64;

// The same as CIdList::Contains; must stay a function of its own (the real one is called once, below).
static __forceinline bool InVehicleList(CgsID id)
{
    for (int i = 0; i < g_vehicleList.count; i++) {
        if (g_vehicleList.ids[i] == id)
            return true;
    }
    return false;
}

// FUNCTION: 0x0005ffd0
// Fills the places behind the players' cars (from m_slot on) with cars of class `cls`; two of the same car get different
// colours, as far as there are enough. `again` must be set by an `if`, not by an assignment of the comparison.
void CEventRequest::PickRandomCars(int cls)
{
    int i;
    for (i = m_slot; i < m_numOpponents + m_slot; i++) {
        CarId(i) = 0;
        m_colours[i] = 0;
    }

    for (i = m_slot; i < m_numOpponents + m_slot; i++) {
        CgsID car = PickCar(cls);
        CarId(i) = car;

        int start = g_feRandom.Int() % kNumCarShades;
        int shade = start;
        bool again;
        do {
            again = false;
            for (int k = 0; k < i; k++) {
                if (CarId(k) == CarId(i) && m_colours[k] == shade) {
                    shade++;
                    if (shade >= kNumCarShades)
                        shade = 0;
                    if (shade != start)
                        again = true;
                    break;
                }
            }
        } while (again);
        m_colours[i] = shade;
    }
}

// FUNCTION: 0x00060120
// A random car of class `cls` that is unlocked and not used three times yet; when there is none, the second pass takes
// locked ones too.
CgsID CEventRequest::PickCar(int cls)
{
    CgsID picks[20];
    int   n = 0;
    int   i;

    for (i = 0; i < NUM_CARS; i++) {
        CgsID id = (i == -1 || i >= NUM_CARS) ? kFirstCarId : g_carIds[i];
        int uses = 3;
        if (!InVehicleList(id))
            continue;
        if (cls == VCLASS_HSPC) {
            if (id != kHspcCarA && id != kHspcCarB)
                continue;
        } else if (cls != GetVehicleClass(id)) {
            continue;
        }
        if (!g_vehicleList.Contains(id))
            continue;
        int idx = FindCarIndex(id);
        if (idx != -1 && !g_calculatedData.m_carUnlocked[idx])
            continue;
        int total = m_slot + m_numOpponents;
        if (total > 0) {
            for (int k = 0; k < total; k++) {
                if (CarId(k) == id)
                    uses--;
            }
            if (uses <= 0)
                continue;
        }
        picks[n++] = id;
        if (n >= 20)
            break;
    }

    if (n == 0) {
        for (i = 0; i < NUM_CARS; i++) {
            CgsID id = (i == -1 || i >= NUM_CARS) ? kFirstCarId : g_carIds[i];
            int uses = 3;
            if (!InVehicleList(id))
                continue;
            if (cls == VCLASS_HSPC) {
                if (id != kHspcCarA && id != kHspcCarB)
                    continue;
            } else if (cls != GetVehicleClass(id)) {
                continue;
            }
            int total = m_slot + m_numOpponents;
            if (total > 0) {
                for (int k = 0; k < total; k++) {
                    if (CarId(k) == id)
                        uses--;
                }
                if (uses <= 0)
                    continue;
            }
            picks[n++] = id;
            if (n >= 20)
                break;
        }
    }

    return picks[g_feRandom.Int() % n];
}
