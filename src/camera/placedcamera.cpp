// A camera whose pose comes from a placement in the data (vtable 0x3A9384): fixed in the world, moved with a player's car, or
// moved and turned with it.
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
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "camera/placedcamera.h"
#include "audio/sound3d.h"
#include <xmmintrin.h>
#include "core/conv.h"


// a * b. Must stay a wrapper round the operator, defined behind Prepare.
static inline CMatrix MulMatrix(const CMatrix &a, const CMatrix &b);

// FUNCTION: 0x0015da10
// Fills the camera output from a placement: its matrix is used as-is (mode 0), offset by the
// car's position (mode 1) or composed with the car's matrix (mode 2); FOV is scaled from a byte
// to 0..120 degrees.
bool CB3BehaviourKeyFrame::Prepare(CCamOut *out)
{
    CCamCar *car = (CCamCar *) g_slotCars[m_place->m_player].car;
    int mode = 0xF & m_place->m_flags;
    CMatrix world;
    switch (mode) {
    case 2: {
        CMatrix *carMatrix = car->m_matrix;
        world = MulMatrix(m_place->GetMatrix(), *carMatrix);
        break;
    }
    case 1: {
        world = m_place->GetMatrix();
        CVec4 pos = world.row[3];
        world.row[3] = Vec4Add(pos, car->m_matrix->row[3]);
        break;
    }
    case 0:
        world = m_place->GetMatrix();
        break;
    }
    float fov = (float)m_place->m_fovByte * 120.0f;
    fov *= (1.0f / 255.0f);
    out->m_fov = fov;
    CVec4 *quatOut = &out->quat;
    GetQuatOf(*quatOut, world);
    quatOut[1] = world.row[3];
    return true;
}

static inline CMatrix MulMatrix(const CMatrix &a, const CMatrix &b)
{
    return a * b;
}

// FUNCTION: 0x0015db50
// The update: the same as Prepare, but only for the placements that move with the car. In kind 1 the copy `pos` must stay.
void CB3BehaviourKeyFrame::Update(CCamOut *out, int unused)
{
    unsigned kind = m_place->m_flags & 0xF;
    CCamCar *car = (CCamCar *)g_slotCars[m_place->m_player].car;
    CMatrix m;
    switch (kind) {
    case 2: {
        // Full car-relative placement: rotation and position.
        CMatrix *carMatrix = car->m_matrix;
        m = MulMatrix(m_place->GetMatrix(), *carMatrix);
        break;
    }
    case 1: {
        // Position-only offset from the car.
        m = m_place->GetMatrix();
        CVec4 pos = m.row[3];
        m.row[3] = Vec4Add(pos, car->m_matrix->row[3]);
        break;
    }
    case 0:
        return;
    }
    float fov = (float)m_place->m_fovByte * 120.0f;
    fov *= (1.0f / 255.0f);
    out->m_fov = fov;
    CVec4 *pose = &out->quat;
    GetQuatOf(*pose, m);
    pose[1] = m.row[3];
}
