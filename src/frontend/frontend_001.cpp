// Front-end car picker (config/tu_split.csv tu 115, 0x5FFD0-0x603A0; no .CRT$XCU segment).
#include "frontend/eventcars.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "core/random.h"
#include "frontend/randomunlock.h"      // g_feRandom

// The two cars class 5 (HSPC) accepts.
static const CgsID kHspcCarA = 0x790798FBA1192600ui64;
static const CgsID kHspcCarB = 0x790798FBA11A2000ui64;

// g_carIds[0]: the game folds the out-of-range fallback to this immediate (its table is a visible const);
// in the final link the table is opaque data, so the literal is spelled out (p587).
static const CgsID kFirstCarId = 0x5B55839B95EB4000ui64;

// The same scan as CIdList::Contains, written out by the game (the real one is called once, below).
static __forceinline bool InVehicleList(CgsID id)
{
    for (int i = 0; i < g_vehicleList.count; i++) {
        if (g_vehicleList.ids[i] == id)
            return true;
    }
    return false;
}

// FUNCTION: 0x0005ffd0
// `again` is only ever set by branches (`if (shade != start) again = true;`), so the loop test is threaded into
// plain jumps; `again = shade != start` materialises setne/test and also moved i to EBP (esc49_setcc).
void CEventCars::PickRandomCars(int cls)
{
    int i;
    for (i = m_first; i < m_count + m_first; i++) {
        m_cars[i] = 0;
        m_shades[i] = 0;
    }

    for (i = m_first; i < m_count + m_first; i++) {
        CgsID car = PickCar(cls);
        m_cars[i] = car;

        int start = g_feRandom.Int() % kNumCarShades;
        int shade = start;
        bool again;
        do {
            again = false;
            for (int k = 0; k < i; k++) {
                if (m_cars[k] == m_cars[i] && m_shades[k] == shade) {
                    shade++;
                    if (shade >= kNumCarShades)
                        shade = 0;
                    if (shade != start)
                        again = true;
                    break;
                }
            }
        } while (again);
        m_shades[i] = shade;
    }
}

// FUNCTION: 0x00060120
// The RNG step is written out (FeRandInt) as separate statements: that gives the game's load order.
CgsID CEventCars::PickCar(int cls)
{
    CgsID picks[20];
    int   n = 0;
    int   i;

    for (i = 0; i < NUM_CARS; i++) {
        CgsID id = (i == -1 || i >= NUM_CARS) ? kFirstCarId : g_carIds[i];
        int uses = 3;
        if (!InVehicleList(id))
            continue;
        if (cls == 5) {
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
        int total = m_first + m_count;
        if (total > 0) {
            for (int k = 0; k < total; k++) {
                if (m_cars[k] == id)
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
            if (cls == 5) {
                if (id != kHspcCarA && id != kHspcCarB)
                    continue;
            } else if (cls != GetVehicleClass(id)) {
                continue;
            }
            int total = m_first + m_count;
            if (total > 0) {
                for (int k = 0; k < total; k++) {
                    if (m_cars[k] == id)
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
