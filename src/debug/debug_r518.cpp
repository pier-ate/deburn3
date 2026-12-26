// Two state tests of the vehicle classes, slot 5 of their vtables (0x1A98C0, 0x1A98D0).
// Part of entitymgr.cpp until q24x (row 518 of config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/vec4.h"
#include "debug/entitymgr.h"

// FUNCTION: 0x001a98c0
bool SVehicleFlags::Func_1A98C0()
{
    return m_216 == -1;
}

// FUNCTION: 0x001a98d0
int SVehicleFlags::Func_1A98D0()
{
    if (m_216 != -1 && m_1352)
        return 0;
    return 1;
}
