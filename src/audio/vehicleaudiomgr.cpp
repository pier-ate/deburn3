// Vehicle audio manager TU (config/tu_split.csv tu 389, 0x134ED0-0x135040, .CRT$XCU segment 370).
// Owns g_vehicleAudioMgr and constructs every vehicle sound object (vtables 0x3AD130-0x3AD190).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "audio/vehicleaudiomgr.h"

#ifndef B3_MVP
CVehicleAudioMgr g_vehicleAudioMgr;     // 0x0040E120, constructed by this TU's .CRT$XCU segment 370
#else
// MVP boot build (tools/mvplink.py): the object stays in the original .data blob. It is a hull: the music
// player g_musicPlayer (0x4115E8 = +0x34C8, which Func_13EF40 reaches as this+0x34C8), g_audioGame40E120 and
// the 0x40FAA4.. globals live inside it, so they must be the same storage. The XCU entry 0x2BB180 runs the
// constructor 0x134F80 / 0x134FE0, which only store the original vtables; this initialiser stores the same ones.
extern CVehicleAudioMgr g_vehicleAudioMgr;          // 0x0040E120
extern "C" const void *const vtbl_3AD130[];
extern "C" const void *const vtbl_3AD148[];
extern "C" const void *const vtbl_3AD15C[];
extern "C" const void *const vtbl_3AD190[];
static struct SVehicleAudioMgrInit
{
    static void Set(char *p, int n, int stride, const void *const *vt)
    {
        for (int i = 0; i < n; i++)
            *(const void *const **)(p + i * stride) = vt;
    }
    SVehicleAudioMgrInit()
    {
        char *m = (char *)&g_vehicleAudioMgr;
        Set(m + 0x10 + 0x210, 2, 0x1A0, vtbl_3AD130);
        Set(m + 0x10 + 0x550, 5, 0x168, vtbl_3AD15C);
        Set(m + 0xC70, 1, 0, vtbl_3AD148);
        Set(m + 0xD38, 5, 0xD0, vtbl_3AD190);
    }
} s_vehicleAudioMgrInit;
#endif

// FUNCTION: 0x00134ed0
// Car in EAX, record in ECX. The first two wheels take the front value, the rest the rear one.
void SetTrafficAudioParams(CTrafficAudioCar *car, const CTrafficAudioParams *params)
{
    car->m_model = params->m_model;
    car->m_front[3] = params->m_front[3];
    car->m_front[2] = params->m_front[1];
    car->m_front[1] = params->m_front[2];
    car->m_front[0] = params->m_front[0];
    car->m_rear[3] = params->m_rear[2];
    car->m_rear[2] = params->m_rear[0];
    car->m_rear[1] = params->m_rear[1];
    car->m_rear[0] = params->m_rear[3];

    for (int i = 0; i < car->m_numWheels; i++) {
        if (i < 2)
            car->m_wheels[i].m_param = car->m_front[0];
        else
            car->m_wheels[i].m_param = car->m_rear[0];
    }
}

// FUNCTION: 0x00134f80 ??0CVehicleAudioMgr@@ (NONMATCHING: never matched; the known container-constructor convention gap, ltcg-conventions.md "Open questions": this in EDX here vs ESI in the game, m29 confirmed nothing else differs)
// NONMATCHING: LTCG passes this in EDX and the dynamic initialiser tail-jumps; the original uses
// ESI, saved by the initialiser 0x2BB180. The body is otherwise identical. (The annotation can't
// carry "(NONMATCHING ...)" after an explicit symbol: harness.py's FUNC_RE then skips the function.)
// The base-class vtable stores (CVehicleSound/CVehicleSoundSet) are dead and vanish, as in the game.
CVehicleAudioMgr::CVehicleAudioMgr()
{
}

// FUNCTION: 0x00134fe0 ??0CVehicleAudioSet@@
CVehicleAudioSet::CVehicleAudioSet()
{
}
