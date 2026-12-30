// Whether a car or a loose body has left the loaded part of the track: slot 5 of the bodies' tables (0x1A98C0, 0x1A98D0). The
// only caller found drops such a car from the analysis of a crash (CB3CrashAnalyser::UpdateAnalysis, race/flowrecord.cpp).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/vec4.h"
#include "world/entitymgr.h"

// FUNCTION: 0x001a98c0
bool SStreamedBody::IsOutsideStream()
{
    return m_streamSection == -1;
}

// The version of the cars: also true before the car's wheels have been collided with the world. That test seems never to matter:
// the constructor sets the flag already, and nothing found clears it.
// FUNCTION: 0x001a98d0
int SStreamedBody::IsCarOutsideStream()
{
    if (m_streamSection != -1 && m_wheelsCollided)
        return 0;
    return 1;
}
