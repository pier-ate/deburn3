// Engine sound (nothing to do with cameras): makes a loaded set of curves ready for use, and reads the car's values that
// drive them.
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
#include "core/rdataconst.h"
#include "vehicle/carentity.h"

// The file's own constants, in the game's order.
const float krThrottleHigh   = 0.8f;
const float krThrottleFull   = 1.0f;
extern const char kStageDataFile[] = "Stagedat.bgd"; // 0x003A0CB8: no reader found
const float krThrottleClosed = 0.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants430(float r) { return r * krThrottleHigh + r * krThrottleClosed; }

// FUNCTION: 0x00159470
// Turns the self-relative offsets of the loaded block into pointers.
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
// The engine speed goes from radians a second to turns a minute, and is raised by 2% times the racer's slot (0 for the first player,
// 10% for the last of six). While boosting the throttle counts as pressed at least as far as 0.8, in a gear change as let go.
void __stdcall GetEngineParamsOf(CEngineAudioParams *out, const CEngineAudioSource &src, float turboLevel)
{
    CCarEntity *car = g_playerSlots[src.m_player].car;
    out->rpm = ((float)src.m_player * 0.02f + 1.0f) * (car->m_gearbox.m_engineSpeed * 9.549296f);
    out->gear = (float)car->m_gearbox.m_gear;

    float throttle;
    if (car->m_gearbox.m_shifting == 0) {
        throttle = car->m_throttle;
        if (car->m_boosting) {
            if (throttle < kPoint8)
                throttle = kPoint8;
            else if (throttle > krThrottleFull)
                throttle = krThrottleFull;
        }
    } else {
        throttle = 0.0f;
    }
    out->throttle[0] = throttle;
    out->throttle[1] = throttle;
    out->throttle[2] = throttle;
    out->speedMph = car->m_speed * kMpsToMph;
    out->turboLevel = turboLevel;
}
