// A camera behaviour that follows a placement (config/tu_split.csv, 0x15DA10-0x15DC60, vtable
// 0x3A9384). Placeholder names.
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
#include "camera/C_vt_003A9384.h"
#include "audio/sound3d.h"
#include <xmmintrin.h>
#include "core/conv.h"


// The pose matrix the placement selects: the placement's own, offset by the car's translation (kind 1),
// or composed with the car's pose (kind 2). CMatrix::operator* and GetQuat are called out of line
// (the program ran out of inlining budget; harness: HARNESS-LINK /d2:-inlT).

static inline CMatrix MulMatrix(const CMatrix &a, const CMatrix &b);

// FUNCTION: 0x0015da10
// (formerly not matching: : frame 0x148, calls and case order match; game evaluates GetMatrix() before loading car->m_204 for operator* (mov eax,[esi+8]; mov edi,[edi+0x204]; push after the call), ours pushes m_204 first; kind-1 add is addps xmm0,xmm1 into the shared tail store (ours xmm1); tried: fov split into two statements (48->46), pm local copy before operator* (46->43), depth(0), raw intrinsics, prod local, kind-first (helped), +=, raw _mm_add_ps, swapped Vec4Add, kind-1 copy local t as in FillPose 0x15DB50 MATCH (kept, ->38), esc118 out->Pose().FromMatrix(m) (game keeps out+0x20 in ESI across GetQuat, ->23), GetMatrix() * *cm with cm loaded first (50); hk5_01: MulMatrix(GetMatrix(), *cm) with cm first (build fails: MulMatrix defined later), car->m_204 read before GetMatrix via pm copy (45), cm + pm copy + pm*cm (45), cm + pm then m = pm*cm (76), GetMatrix result read as x.v after call (retslot esc179 hint, no change: game's edi=m_204 load before the call is the remaining diff); best score 23)
// Fills the camera output from a placement: its matrix is used as-is (mode 0), offset by the
// car's position (mode 1) or composed with the car's matrix (mode 2); FOV is scaled from a byte
// to 0..120 degrees.
bool C_vt_003A9384::Fill(CCamOut *out)
{
    CCamCar *car = (CCamCar *) g_slotCars[m_place->m_player].car;
    int mode = 0xF & m_place->m_flags;
    CMatrix world;
    switch (mode) {
    case 2: {
        CMatrix *carMatrix = car->m_204;
        world = MulMatrix(m_place->GetMatrix(), *carMatrix);
        break;
    }
    case 1: {
        world = m_place->GetMatrix();
        CVec4 pos = world.row[3];
        world.row[3] = Vec4Add(pos, car->m_204->row[3]);
        break;
    }
    case 0:
        world = m_place->GetMatrix();
        break;
    }
    float fov = (float)m_place->m_fovByte * 120.0f;
    fov *= (1.0f / 255.0f);
    out->m_10 = fov;
    CVec4 *quatOut = &out->quat;
    GetQuatOf(*quatOut, world);
    quatOut[1] = world.row[3];
    return true;
}

static inline CMatrix MulMatrix(const CMatrix &a, const CMatrix &b)
{
    return a * b;
}

// The kind-1 row is copied to a local before the add (a direct Vec4Add on m.row[3] keeps the sum in
// XMM1 and the row-3 store is not shared with kind 2).
// FUNCTION: 0x0015db50
// Fill the camera output (orientation quaternion, position, field of view) from the placed camera, relative to the player's car.
void C_vt_003A9384::FillPose(CCamOut *out, int unused)
{
    unsigned kind = m_place->m_flags & 0xF;
    CCamCar *car = (CCamCar *)g_slotCars[m_place->m_player].car;
    CMatrix m;
    switch (kind) {
    case 2: {
        // Full car-relative placement: rotation and position.
        CMatrix *carMatrix = car->m_204;
        m = MulMatrix(m_place->GetMatrix(), *carMatrix);
        break;
    }
    case 1: {
        // Position-only offset from the car.
        m = m_place->GetMatrix();
        CVec4 pos = m.row[3];
        m.row[3] = Vec4Add(pos, car->m_204->row[3]);
        break;
    }
    case 0:
        return;
    }
    float fov = (float)m_place->m_fovByte * 120.0f;
    fov *= (1.0f / 255.0f);
    out->m_10 = fov;
    CVec4 *pose = &out->quat;
    GetQuatOf(*pose, m);
    pose[1] = m.row[3];
}
