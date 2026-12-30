// esc466: the real body of SetupPairFromBody 0x10AAD0 (MATCH in src/vehicle/hullcollision.cpp), for 0x109EA0
// CollideWithWorld. Undefined, the call was an opaque cdecl call (conv verdict UNRES-REGS: game pair=EAX, body=ECX).
// BuildContactManifold 0x10B500 stays undefined: the game's call is cdecl (two pushes, add esp,8) as ours.
#define OWN_g_nearRampKinds            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_onlineCoOpCrash
#define OWN_g_onlineCompCrash
#include "vehicle/collisionhull.h"

bool BuildContactManifold(CCollisionPair *pair, CVec4 *scratch);   // 0x0010B500
extern CVec4 g_contactScratch;                                      // 0x005A62D0
#include "core/vec4init.h"
CVec4F g_gravity4(0.0f, -20.0f, 0.0f, 0.0f);                        // 0x0040A8A0, .data: movaps-loaded

bool SetupPairFromBody(CCollisionPair *pair, CCollisionBody *body)
{
    pair->hullA = body->hull;
    pair->matrixA = *body->matrix;
    pair->invMatrixA = body->invMatrix;
    pair->dataB = body->shapeData;
    pair->hullB = (CHull *)body->shape;
    if (!body->fixedAxis)
        pair->axis = -body->matrix->row[2];
    else
        pair->axis = body->axis;
    pair->fixedAxis = body->fixedAxis;
    return BuildContactManifold(pair, &g_contactScratch);
}
