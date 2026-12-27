// Fits the part damage and effects object to a car model (0x131780, 0x1318F0): measures the ends of the car's mesh.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/smallranges.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/randomfloat.h"
#include "core/consts/irradiance.h"
#include "core/consts/frametime.h"
#include <string.h>
#include "core/vec4.h"
#include "core/rdataconst.h"            // g_k3A7950 g_k3A69BC
#include "core/conv.h"
#include "core/deadlocals.h"            // DEAD_LOCALS_64
#include "core/assign.h"
#include "physics/partfx.h"
#include "audio/trackaudio.h"
#include "audio/ambientaudio.h"
#include "gamemodes/carparts.h"
#include "core/maths.h"
#include "debug/entitymgr.h"
#include "core/random.h"
#include "vehicle/crashprops.h"
#include "fx/fxtypes.h"
#include "camera/pathcamera.h"
#include "physics/physicsdebug.h"
#include "vehicle/collisionhull.h"
#include "game/raceobj.h"
#include "traffic/carview.h"
#include "render/water.h"
#include "core/vec4init.h"

// The file's own constants, in the original's order.
const float krPartRefitValue03  = 0.3f;
const float krPartRefitValue003 = 0.03f;

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants381(float r) { return r * krPartRefitValue03 + r * krPartRefitValue003; }

// FUNCTION: 0x00131780
// Finds the mesh's surface at the eight corners of its box; out[0..3] = the height between the lower and the upper one at
// each upright edge. (sic) The last loop then sets all four from out[0], so the other three are lost.
void PartProbeExtents(const SPartMesh *mesh, CPartProbe *probe, float *out)
{
    CVec4 a, b, c, d, e, f, g, h;
    const SPartMeshVerts *m = (const SPartMeshVerts *)mesh;
    probe->FindPointNearestTo(&g_partProbeT[0], mesh, m->verts, 8, &a);
    probe->FindPointNearestTo(&g_partProbeT[1], mesh, m->verts, 8, &b);
    probe->FindPointNearestTo(&g_partProbeT[2], mesh, m->verts, 8, &c);
    probe->FindPointNearestTo(&g_partProbeT[3], mesh, m->verts, 8, &d);
    probe->FindPointNearestTo(&g_partProbeT[4], mesh, m->verts, 8, &e);
    probe->FindPointNearestTo(&g_partProbeT[5], mesh, m->verts, 8, &f);
    probe->FindPointNearestTo(&g_partProbeTZero, mesh, m->verts, 8, &g);
    probe->FindPointNearestTo(&g_partProbeT[6], mesh, m->verts, 8, &h);
    out[0] = b.y - a.y;
    out[1] = f.y - e.y;
    out[2] = d.y - c.y;
    out[3] = h.y - g.y;
    for (int i = 0; i < 4; i++)
        out[i] = MaxF(out[0], g_k3A69BC);
}

// Room for a part's matrix. Must not be a CMatrix: its alignment would change PartProbeExtents (0x131780) and
// ModelPartMatrix (0x128680).
struct SPartMatrixSlot { float m[4][4]; };
// must be a helper, and must take the row by reference
static inline void CopyAnchorRow(CVec4 *dst, const CVec4 &row) { *dst = row; }

// FUNCTION: 0x001318f0 ?Prepare@SCarPartFx@@
// Binds the effects object to a car definition: fits the part box extents from the model's mesh, takes the
// two anchor rows from part matrices 2 and 3, then resets everything (0x12FEE0).
bool SCarPartFx::Prepare(SCarDefinition *def_, SCarDamage *damage_)
{
    SPartMatrixSlot m2, m3;
    CONV_STACK(def_); CONV_STACK(damage_);
    model = 0;
    wreckOnWall = 0;
    damage = 0;
    hits[0].dirTime.w = 0.0f;
    hits[1].dirTime.w = 0.0f;
    hits[2].dirTime.w = 0.0f;
    hits[3].dirTime.w = 0.0f;
    rngStep = 0x2b9d6f8;
    rngSeed = 0xfd462907;
    def = def_;
    model = def_->model;
    PartProbeExtents((const SPartMesh *)((char *)def_->model + 0x1060), (CPartProbe *)this, meshExtents);
    CopyAnchorRow(&part2Pos, ((CPartFx *)this)->ModelPartMatrix((CMatrix *)&m2, 2)->row[3]);
    CopyAnchorRow(&part3Pos, ((CPartFx *)this)->ModelPartMatrix((CMatrix *)&m3, 3)->row[3]);
    def = 0;
    model = 0;
    roofCrushed = 0;
    ((CPartEffects *)this)->Reset((CCarDef *)def_, (CCarDamage *)damage_);
    return true;
}
#include "core/startvalue.h"
#include "core/vec4init.h"
extern const float g_k3A69BC;
CVec4F g_partProbeT[7] = {                               // 0x0040B050 the corners to probe, 0 = min, 1 = max
    CVec4F(1.0f, 0.0f, 1.0f, 0.0f), CVec4F(1.0f, 1.0f, 1.0f, 0.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(0.0f, 1.0f, 1.0f, 0.0f),
    CVec4F(1.0f, 0.0f, 0.0f, 0.0f), CVec4F(1.0f, 1.0f, 0.0f, 0.0f), CVec4F(0.0f, 1.0f, 0.0f, 0.0f),
};
CVec4F g_partProbeTZero(0.0f, 0.0f, 0.0f, 0.0f);        // 0x004A38F0 the eighth corner; stored apart because it is all zeros
