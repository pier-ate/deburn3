// physics_r381. Part of physics_002.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/deadlocals.h"            // DEAD_LOCALS_64 (t1x)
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
#include "camera/C_vt_003A93BC.h"
#include "physics/physicsdebug.h"
#include "vehicle/collisionhull.h"
#include "game/raceobj.h"
#include "traffic/carview.h"
#include "render/water.h"
#include "core/vec4init.h"

// The file's own constants, in the game's order (row 381 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krPartRefitValue03  = 0.3f;
const float krPartRefitValue003 = 0.03f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants381(float r) { return r * krPartRefitValue03 + r * krPartRefitValue003; }

// FUNCTION: 0x00131780
void PartProbeExtents(const SPartMesh *mesh, CPartProbe *probe, float *out)
{
    CVec4 a, b, c, d, e, f, g, h;
    const SPartMeshVerts *m = (const SPartMeshVerts *)mesh;
    probe->Func_130B40(&g_partProbeT[0], mesh, m->verts, 8, &a);
    probe->Func_130B40(&g_partProbeT[1], mesh, m->verts, 8, &b);
    probe->Func_130B40(&g_partProbeT[2], mesh, m->verts, 8, &c);
    probe->Func_130B40(&g_partProbeT[3], mesh, m->verts, 8, &d);
    probe->Func_130B40(&g_partProbeT[4], mesh, m->verts, 8, &e);
    probe->Func_130B40(&g_partProbeT[5], mesh, m->verts, 8, &f);
    probe->Func_130B40(&g_partProbeTZero, mesh, m->verts, 8, &g);
    probe->Func_130B40(&g_partProbeT[6], mesh, m->verts, 8, &h);
    out[0] = b.y - a.y;
    out[1] = f.y - e.y;
    out[2] = d.y - c.y;
    out[3] = h.y - g.y;
    for (int i = 0; i < 4; i++)
        out[i] = MaxF(out[0], g_k3A69BC);
}

// The part matrices come back through a plain 4-byte-aligned slot (RwMatrix layout, not the forced-alignment CMatrix)
// and the anchor row is copied in an inline helper: a forced-alignment object in this function's own body would
// re-home the EBX `out` parameter of PartProbeExtents (0x131780) and ModelPartMatrix (0x128680) to the stack (esc43).
struct SPartMatrixSlot { float m[4][4]; };
// The row is passed by reference (esc249): the reference forms &row[3] in EAX, which leaves the game's dead
// `add eax,0x30` after the movaps load (a `const CMatrix *` parameter reading m->row[3] did not).
static inline void CopyAnchorRow(CVec4 *dst, const CVec4 &row) { *dst = row; }

// FUNCTION: 0x001318f0 ?Func_1318F0@SCarPartFx@@
// esc560: 6 -> MATCH: PartProbeExtents declared (mesh, probe, out) instead of (out, probe, mesh). Arguments are
// evaluated right to left, so `out`'s lea now comes first and the scheduler hoists the mesh load above it (the
// game's load / lea / add); PartProbeExtents 0x131780 keeps its registers and MATCH.
// History (score 6 (esc323): only `lea ebx,[edi+0x28]` scheduled between the mesh load and its `add esi,0x1060` in the game; tried: mesh via inline helper, via a model local, an int* index, a 0x1060 member overlay, &m_028[0], an `ext` local, out as probe+0x28: all 6; class: esc281 load-use "ready" tie, skip; esc232 (by-value `CMatrix ModelPartMatrix(int)` tried 3 ways, all reverted): through a `return fx->ModelPartMatrix(part)` forwarder ModelPartMatrix keeps EBX and its MATCH but the rows are read from the slot ([esp+0x40]) and the two temporaries share one slot (24); `CVec4 f() { return ModelPartMatrix(part).row[3]; }` helper: EAX read + EBX, but PartProbeExtents 0x131780 loses MATCH (94); the same returning __m128: 33, PartProbeExtents lost; direct `*dst = ModelPartMatrix(part).row[3]` in a forceinline helper: slot pushed (44). The game keeps a dead `add eax,0x30` after each row[3] load from ModelPartMatrix and puts `lea ebx,[edi+0x28]` before `add esi,0x1060`; tried: a pointer-to-row copy helper (61); suspect: how ModelPartMatrix's row is addressed; best score 14)
// older: best score 14: our body = game except the game's dead `add eax,0x30` after each ModelPartMatrix row[3] load and `lea ebx,[edi+0x28]` scheduled before `add esi,0x1060`; tried: pointer-to-row copy helper, worse 61; suspect: the row copy was a CVec4 member operator returning a pointer/ref in the original; note tryfn's --show text for this VA prints Func_129640's diff, read --dump instead. Older note esc43: enabled; PartProbeExtents 0x131780 keeps EBX `out` and its MATCH, zero now in EAX as in the game; left: ModelPartMatrix 0x128680 still takes `out` on the stack (its own open problem: probably another caller of it in this harness holds a forced-alignment object, ltcg-conventions.md R11 / esc15) and the call set-up scheduling that follows from it
// Binds the effects object to a car definition: fits the part box extents from the model's mesh, takes the
// two anchor rows from part matrices 2 and 3, then resets everything (0x12FEE0).
bool SCarPartFx::Func_1318F0(SCarDefinition *def_, SCarDamage *damage_)
{
    SPartMatrixSlot m2, m3;
    CONV_STACK(def_); CONV_STACK(damage_);
    model = 0;
    m_044 = 0;
    damage = 0;
    hits[0].dirTime.w = 0.0f;
    hits[1].dirTime.w = 0.0f;
    hits[2].dirTime.w = 0.0f;
    hits[3].dirTime.w = 0.0f;
    rngStep = 0x2b9d6f8;
    rngSeed = 0xfd462907;
    def = def_;
    model = def_->model;
    PartProbeExtents((const SPartMesh *)((char *)def_->model + 0x1060), (CPartProbe *)this, m_028);
    CopyAnchorRow(&m_050, ((CPartFx *)this)->ModelPartMatrix((CMatrix *)&m2, 2)->row[3]);
    CopyAnchorRow(&m_060, ((CPartFx *)this)->ModelPartMatrix((CMatrix *)&m3, 3)->row[3]);
    def = 0;
    model = 0;
    m_047 = 0;
    ((CPartEffects *)this)->Func_12FEE0((CCarDef *)def_, (CCarDamage *)damage_);
    return true;
}
#include "core/startvalue.h"
#include "core/vec4init.h"
extern const float g_k3A69BC;
CVec4F g_partProbeT[7] = {                               // 0x0040B050 (q33x: from core/vecdata.cpp)
    CVec4F(1.0f, 0.0f, 1.0f, 0.0f), CVec4F(1.0f, 1.0f, 1.0f, 0.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(0.0f, 1.0f, 1.0f, 0.0f),
    CVec4F(1.0f, 0.0f, 0.0f, 0.0f), CVec4F(1.0f, 1.0f, 0.0f, 0.0f), CVec4F(0.0f, 1.0f, 0.0f, 0.0f),
};
CVec4F g_partProbeTZero(0.0f, 0.0f, 0.0f, 0.0f);        // 0x004A38F0 (q34x: a constructor with zeros, LTCG's block 0x4A1F70-0x4A4390)
