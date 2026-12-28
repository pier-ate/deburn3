// Two state tests of the vehicle classes, slot 5 of their vtables (0x1A98C0, 0x1A98D0).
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
bool SVehicleFlags::IsOutsideStream()
{
    return m_streamSection == -1;
}

// FUNCTION: 0x001a98d0
int SVehicleFlags::IsCarOutsideStream()
{
    if (m_streamSection != -1 && m_wheelsCollided)
        return 0;
    return 1;
}
