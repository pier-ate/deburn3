// Engine-sound config relocation and engine-sound parameters (provisional; config/tu_split.csv tu 439,
// 0x159470-0x1595A0). The CSV calls this camera; 0x1594E0 is really vehicle-audio support.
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
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "audio/engineaudio.h"
#include "core/rdataconst.h"            // g_k38994C
#include "vehicle/carentity.h"

// The file's own constants, in the game's order (row 430 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krThrottleHigh   = 0.8f;
const float krThrottleFull   = 1.0f;
extern const char kStageDataFile[] = "Stagedat.bgd"; // 0x003A0CB8: no reader found
extern const float g_k3A1248 = 0.017453292f;            // 0x003A1248 pi/180 (q35x: from core/gamedata.cpp; the constant's one copy lies between this file's data and cameratuning.cpp's)
const float krThrottleClosed = 0.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants430(float r) { return r * krThrottleHigh + r * krThrottleClosed; }

// FUNCTION: 0x00159470
// this in EDI. Turns the self-relative offsets of the loaded block into pointers.
void CEngineSoundCfg::Relocate()
{
    if (groups) {
        groups = (CCurveGroup *)((char *)this + (int)groups);
        for (int i = 0; i < numGroups; i++) {
            CCurveGroup *g = &groups[i];
            if (g->curves) {
                g->curves = (CSoundCurve *)((char *)g + (int)g->curves);
                for (int j = 0; j < g->numCurves; j++) {
                    CSoundCurve *c = &g->curves[j];
                    if (c->points)
                        c->points = (CCurvePoint *)((char *)c + (int)c->points);
                }
            }
        }
    }
}

// FUNCTION: 0x001594e0
// this in EAX, out in EDX, f18 on the stack (ret 4).
void __stdcall GetEngineParamsOf(CEngineAudioParams *out, const CEngineAudioSource &src, float f18)
{
    CCarEntity *car = g_playerSlots[src.m_player].car;
    out->rpm = ((float)src.m_player * 0.02f + 1.0f) * (car->m_engineSpeed * 9.549296f);
    out->gear = (float)car->m_gear;

    float throttle;
    if (car->m_engineOff == 0) {
        throttle = car->m_throttle;
        if (car->m_boosting) {
            if (throttle < g_k3A5600)
                throttle = g_k3A5600;
            else if (throttle > krThrottleFull)
                throttle = krThrottleFull;
        }
    } else {
        throttle = 0.0f;
    }
    out->throttle[0] = throttle;
    out->throttle[1] = throttle;
    out->throttle[2] = throttle;
    out->speedMph = car->m_speed * g_k38994C;
    out->f18 = f18;
}
