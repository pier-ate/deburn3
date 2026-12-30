// The rigid body every car, prop and loose part is built on: the integration step, the inertia tensor, the impulse of a
// collision and the box against box test. Also the loose parts a car throws off (virtual function table 0x3B1108).
#include "core/consts/barrier.h"

// The first constant of the game's file, in front of the headers'.
const float krMetresPerSecondToMph = 2.2369363f;

// Without core/consts/matrixaxes.h, which nearly all files have here: the game has only three vectors (0x40A5B0) in front of g_boxClipMin.
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include <string.h>
#include <stddef.h>
#include "core/defs.h"
#include "vehicle/collidingbody.h"
#include "core/rdataconst.h"
#include "vehicle/playercar.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/snapshotbuffer.h"
#include "game/eventrequest.h"
#include "render/viewrender.h"
#include "core/maths.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "assets/hull.h"
#include "core/random.h"
#include "gamemodes/offlinemodes.h"
#include "cg1/intersection.h"
#include "vehicle/carentity.h"
#include "physics/cardamage.h"
#include "game/b3game.h"                // g_game

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krMinSeparation = 0.005f;
const float krFaceEpsilon   = 0.001f;
const float krEdgeEpsilon   = 0.0001f;
extern const signed char s_satAxisOrder[3] = { 0, 2, 1 };  // 0x0039A99C

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants365(float r) { return r * krMetresPerSecondToMph + r * krMinSeparation; }

extern char g_contactLock;              // 0x00478A30

#include "core/vec4init.h"
extern CVec4F g_carVecZero;          // 0x004A3830 (zero vector)

#include "core/rdataconst.h"

extern CVec4F g_gravity4;               // 0x0040A8A0 (0, -20, 0, 0) (networkcarphysics.cpp)
// The start values for finding the smallest and largest corner of a box.
extern CVec4F g_boxClipMin, g_boxClipMax;
CVec4F g_boxClipMin(1000.0f, 1000.0f, 1000.0f, 0.0f);    // 0x0040A5E0 read by BoxContactTriangles 0x107950 (traffic/carbody.cpp)
CVec4F g_boxClipMax(-1000.0f, -1000.0f, -1000.0f, 0.0f); // 0x0040A5F0

// FUNCTION: 0x00106630
// Takes the roll part (about the car's forward axis) out of its angular momentum. The row must be written out twice.
void RemoveRollMomentum(CPlayerCar *car)
{
    float d = car->m_matrix->row[2].Dot(car->m_angMomentum);
    car->m_angMomentum -= car->m_matrix->row[2] * d;
}

// FUNCTION: 0x001066a0
// The velocity of the body at the world point p. Must be `extern inline`.
extern inline CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CVec4 pos = 3 [m_matrix->row];
    CVec4 out;
    CVec4 tmp0;
    tmp0 = Vec4Cross(m_angVelocity, Vec4Sub(*p, pos));
    out.v = _mm_add_ps(tmp0.v, Velocity().v);
    return out;
}

// FUNCTION: 0x00106720
// Collision impulse along normal at `point` for a closing velocity `vel`: out = normal * |-(e + 1) (n.vel) /
// (1/m + n.((I^-1 (r x n)) x r))|, r = point - position. Returns the same size with its sign: > 0 when they are closing.
// Must be `extern inline`.
extern inline float __stdcall ContactImpulse(CB3CollidingBody *car, const CVec4 *normal, const CVec4 *point, const CVec4 *vel, float restitution, CVec4 *out)
{
    __m128 normalV = normal->v;
    float closingSpeed = normal->Dot(*vel);
    CVec4 arm = Vec4Sub(*point, car->m_matrix->row[3]);
    CVec4 armCrossN = Vec4Cross(arm, *normal);
    float x = armCrossN.x, y = armCrossN.y, z = armCrossN.z;
    __m128 pz = _mm_mul_ps(car->m_invInertia.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(car->m_invInertia.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(car->m_invInertia.row[0].v, _mm_load1_ps(&x));
    CVec4 angularResponse;
    angularResponse.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    float denom = 1.0f / car->m_mass + Vec4Cross(angularResponse, arm).Dot(*normal);
    float num = (restitution + 1.0f) * closingSpeed;
    float impulse = (0.0f - num) / denom;
    float magnitude = fabsf(impulse);   // must be fabsf, not Abs
    out->v = _mm_mul_ps(normalV, _mm_load1_ps(&magnitude));
    return impulse;
}

#include "vehicle/looseobjects.h"
#include "vehicle/contactstore.h"       // g_contactStore 0x005A3AA0

// FUNCTION: 0x001068a0
// Sets up a free loose-part object of the entity bank: links it to the shared contact list, resets its transform to identity,
// zeroes its state and points its box hull at the arrays inside the object. The two emitters must be cleared with memset.
void ConstructBodyPart(CLooseBodyPart *slot)
{
    slot->m_driverKind = DRIVERKIND_NONE;
    slot->m_matrix = 0;
    slot->m_contacts = (CContactList *)&g_contactStore;
    g_contactStore.m_count = 0;
    g_contactStore.m_triList = g_contactStoreTris;
    g_contactStore.m_idList = g_contactStoreIds;
    PrepareCollidingBody(slot);
    slot->m_driverKind = DRIVERKIND_PART;
    slot->m_partMatrix.row[0] = g_vecX;
    slot->m_partMatrix.row[1] = g_vecY;
    slot->m_partMatrix.row[2] = g_vecZ;
    slot->m_partMatrix.row[3] = g_vecOrigin;
    slot->m_ownerCar = 0;
    slot->m_partIndex = 0;
    slot->m_trailCarry = 0;
    slot->m_partKind = LOOSEPART_NONE;
    slot->m_centreOffset = CVec4(_mm_setzero_ps());
    slot->m_age = 0.0f;
    memset(&slot->m_scrapeEmitter, 0, sizeof(slot->m_scrapeEmitter));
    memset(&slot->m_trailScrape, 0, sizeof(slot->m_trailScrape));
    CBoxHull *table = &slot->m_hullStorage;
    memset(table, 0, sizeof(CBoxHull));
    table->m_planes = table->m_planeStore;
    table->m_tris = table->m_triStore;
    table->m_verts = table->m_vertStore;
    table->m_edges = table->m_edgeStore;
    table->m_weights = table->m_weightStore;
}

static __forceinline CVec4 BoxSum(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}

static __forceinline void InitBoxHull(CLooseBodyPart *o)
{
    CBoxHull *hull = &o->m_hullStorage;
    hull->m_planes = hull->m_planeStore;
    hull->m_tris = hull->m_triStore;
    hull->m_verts = hull->m_vertStore;
    hull->m_edges = hull->m_edgeStore;
    hull->m_weights = hull->m_weightStore;
    ((CHull *)hull)->MakeBox(*(const CHullVec *)&o->m_boxMin, *(const CHullVec *)&o->m_boxMax);
}

// FUNCTION: 0x001069c0
// Binds a free loose-part object to a part of a car (kind: ELoosePartKind; a wheel meets the road and the walls as a sphere, all
// else are boxes): sets up its owner, collision shape, size and mass (260 for any part), then its inertia (SetRealisticMomentsOfInertia).
bool __stdcall BindMgrObj(struct CCarObject *car, int part, char kind, CLooseBodyPart *obj)
{
    CLooseBodyPart *bound = obj;
    CCarEntity *owner = (CCarEntity *)car;
    PrepareCollidingBody(bound);
    bound->m_ownerCar = owner;
    bound->m_partIndex = (short)part;
    bound->m_partKind = kind;
    bound->m_age = 0.0f;
    bound->m_trailCarry = 0xFF;
    bound->m_skipNextStep = false;
    if (kind == LOOSEPART_WHEEL) {
        bound->m_matrix = owner->m_wheelMounts[part];
        float radius = owner->m_wheels[part].m_radius;
        bound->m_hullKind = HULLKIND_BOX;
        bound->m_hull = (CHull *)&bound->m_hullStorage;
        bound->m_boundRadius = radius;
        ((CHullVec *)&bound->m_boxMin)->Set(-0.1f, 0.0f - radius, 0.0f - radius);
        ((CHullVec *)&bound->m_boxMax)->Set(kTenth, radius, radius);
        InitBoxHull(bound);
        bound->m_centreOffset = CVec4(_mm_setzero_ps());
        bound->m_restitution = 0.7f;
    } else if (kind == LOOSEPART_BODY) {
        bound->m_matrix = &owner->m_damage->partBase[part];
        bound->m_hullKind = HULLKIND_BOX;
        bound->m_hull = (CHull *)&bound->m_hullStorage;
        const CVec4 *srcBox = owner->m_def->model->partBox[part];
        CVec4 *ext = &bound->m_boxMax;
        ext[0] = srcBox[0];
        ext[1] = srcBox[1];
        InitBoxHull(bound);
        bound->m_boundRadius = bound->m_boxMax.Length();
        bound->m_centreOffset = BoxSum(bound->m_boxMin, bound->m_boxMax) * 0.5f;
        int hinge = owner->m_def->model->partKind[bound->m_partIndex];
        if (hinge == HINGE_X) {
            bound->m_centreOffset.y = 0.0f;
        } else if (hinge == HINGE_Y) {
            bound->m_centreOffset.x = 0.0f;
        } else if (hinge == HINGE_Z) {
            bound->m_centreOffset.z = 0.0f;
            bound->m_centreOffset.y = 0.0f;
        }
    } else if (kind == LOOSEPART_PAYLOAD) {
        SCarPayloadPart *rec = &owner->m_damage->payload->parts[part];
        bound->m_partMatrix = rec->matrix;
        bound->m_matrix = &bound->m_partMatrix;
        bound->m_hullKind = HULLKIND_BOX;
        bound->m_hull = (CHull *)&bound->m_hullStorage;
        const CVec4 *srcBox = owner->m_def->model->payloadBox[rec->box];
        CVec4 *ext = &bound->m_boxMax;
        ext[0] = srcBox[0];
        ext[1] = srcBox[1];
        InitBoxHull(bound);
        bound->m_boundRadius = bound->m_boxMax.Length();
    }
    bound->m_mass = 260.0f;
    ((CVehicle *)bound)->SetRealisticMomentsOfInertia();
    return true;
}

// FUNCTION: 0x00106d00 ?UpdateBodyPart@CB3CollidingBody@@
// Per-frame physics step of a loose part: adds quadratic air drag, damps the spin (a wheel that touches the ground
// upright keeps only the spin about its axle, so that it rolls on, and none once it is slow), runs the
// rigid-body step, and moves a body part's matrix back from its centre of mass to its own origin.
void CB3CollidingBody::UpdateBodyPart(float dt)
{
    CLooseBodyPart *part = (CLooseBodyPart *)this;
    if (part->m_skipNextStep) {
        part->m_skipNextStep = false;
        return;
    }
    if (m_streamSection == -1)
        return;
    float speed = m_speed;
    float drag = speed * speed * -1.0f;
    m_force += m_direction * drag;
    if (part->m_partKind != LOOSEPART_WHEEL) {
        m_angMomentum *= 0.98f;
    } else if (m_touching) {
        float axleTilt = Abs(m_matrix->row[0].Dot(m_contactNormal));    // 0 = the wheel stands upright
        if (speed < kTenth && axleTilt < kTenth)
            m_angMomentum = g_carVecZero;
        if (m_touching && axleTilt < kTenth) {
            RemoveRollMomentum((CPlayerCar *)this);
            CVec4 upComponent;
            upComponent = m_matrix->row[1] * m_matrix->row[1].Dot(m_angMomentum);
            m_angMomentum -= upComponent;
        }
    }
    ((CVehicleBaseView *)this)->CVehicleBaseView::Integrate(dt);   // the base's slot 0
    if (part->m_partKind == LOOSEPART_BODY) {
        CVec4 offset;
        offset = TransformDirection(*m_matrix, part->m_centreOffset);
        m_matrix->row[3] -= offset;
        m_invMatrix = *m_matrix;
        InvertRigid(&m_invMatrix);
    }
    part->m_age += dt;
}

// FUNCTION: 0x00106ef0
// Frees the object: the loose part it was belongs to no car any more.
void CB3CollidingBody::FreePart()
{
    CLooseBodyPart *part = (CLooseBodyPart *)this;
    part->m_ownerCar = 0;
    part->m_partKind = LOOSEPART_NONE;
    part->m_age = 0.0f;
    part->m_trailCarry = 0;
}

extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// FUNCTION: 0x00106f20
// A part has just come off (`this` is really its CLooseBodyPart): it joins the crash its car is in, is placed in the world with
// the car's matrix, gets the car's velocity at its place (plus a random kick for a piece of load) and a spin. Any part but a wheel
// takes 2.5 times the sum of its share of the car's spin, by mass, and that of its own swinging; the box of a LOOSEPART_BODY is
// moved to its middle.
// Two probable mistakes of the original. A wheel is meant to roll on, but gets a torque where the momentum belongs: in one step
// that makes speed / 60 rad/s, next to nothing. And for a piece of load m_partIndex counts the pieces, not the hinged parts, so it
// takes the swing of a part that has nothing to do with it (or, from the seventh piece on, whatever lies behind m_partBodies).
void CCarView::StartLoosePart()
{
    CLooseBodyPart *part = (CLooseBodyPart *) this;
    if (part->m_ownerCar->m_racerIndex >= 0) {
        ((CBodySlots *)part)->StartCrashing(part->m_ownerCar->m_racerIndex, 0);
    }
    const CMatrix worldMat = *part->m_matrix * *part->m_ownerCar->m_matrix;
    *part->m_matrix = worldMat;
    CMatrix *look = &part->m_invMatrix;
    look->row[0] = worldMat.row[0];
    look->row[1] = worldMat.row[1];
    look->row[2] = worldMat.row[2];
    look->row[3] = worldMat.row[3];
    InvertRigid(look);
    CVec4 vel = ((CPlayerCar *) part->m_ownerCar)->VelocityAt(&part->m_matrix->row[3]) * 1.0f;
    if (LOOSEPART_PAYLOAD == part->m_partKind) {
        CRandom &rng = *(CRandom *) &g_crashActionDirector;       // its m_rng
        {
            CVec4 randomDir;
            randomDir.x = g_breakerRandScale * (float)(unsigned) rng.Int();
            randomDir.x -= 0.5f;
            randomDir.y = ((float)(unsigned) rng.Int() * g_breakerRandScale);
            randomDir.y *= 0.5f;
            randomDir.z = (float)(unsigned) rng.Int() * g_breakerRandScale;
            randomDir.z -= 0.5f;
            float speed = (rng.Int() * g_breakerRandScale + 1.0f) * 15.0f;
            vel += randomDir * speed;
        }
    }
    ((CVehicle *) part)->SetVelocity(vel);
    if (part->m_partKind == LOOSEPART_WHEEL) {
        part->m_torque = part->m_matrix->row[0] * (part->m_speed / part->m_invInertiaBody.row[0].x);
    } else {
        part->m_angMomentum = part->m_ownerCar->m_angMomentum;
        float massRatio = part->m_mass / part->m_ownerCar->m_mass;
        part->m_angMomentum *= massRatio;
        const CVec4 &hingeSpin = part->m_ownerCar->m_partBodies[part->m_partIndex].m_angMomentum;
        part->m_angMomentum += TransformDirection(*part->m_ownerCar->m_matrix, hingeSpin);
        part->m_angMomentum *= 2.5f;
    }
    if (part->m_partKind == LOOSEPART_BODY) {
        part->m_boxMin -= part->m_centreOffset;
        part->m_boxMax -= part->m_centreOffset;
    }
    part->m_hullKind = HULLKIND_BOX;
    part->m_hull = (CHull *) & part->m_hullStorage;
    InitBoxHull(part);
}

// ---- 0x1072A0 (virtual slot 4: per-frame contact step) and 0x107E90 (box projection) ----
// Moves a body part from its own origin to the middle of its box, about which it turns; the copy of the matrix follows.
static __forceinline void MoveByOffset(CLooseBodyPart *car)
{
    car->m_matrix->row[3] += TransformDirection(*car->m_matrix, car->m_centreOffset);
    car->m_invMatrix = *car->m_matrix;
    InvertRigid(&car->m_invMatrix);
}

// FUNCTION: 0x001072a0
// Per-frame contact step of a loose part, unless it is at rest (m_atRest): empties the contact list, collects the
// surfaces near it, then handles a wheel as a sphere and everything else as a box.
void CB3CollidingBody::CollideLoosePart()
{
    CLooseBodyPart *part = (CLooseBodyPart *)this;
    if (m_atRest) {
        if (part->m_partKind == LOOSEPART_BODY)
            MoveByOffset(part);
        return;
    }
    m_contacts = (CContactList *)&g_contactStore;
    g_contactStore.m_count = 0;
    g_contactStore.m_triList = g_contactStoreTris;
    g_contactStore.m_idList = g_contactStoreIds;
    if (part->m_partKind == LOOSEPART_WHEEL) {
        CollectSurfaces();
        CollideWheelWithWorld(this);
        return;
    }
    if (part->m_partKind == LOOSEPART_BODY)
        MoveByOffset(part);
    CollectSurfaces();
    ((CVehicleBaseView *)this)->CVehicleBaseView::CollideWithWorld();     // the base's slot 4
}

// Componentwise |a| (the AbsVec helper of 0xFF090, expanded here).
// HAND-ASM: Criterion's inline asm; see AbsVec in net/networkplayer.cpp for the evidence.
static __forceinline CVec4 AbsOf(const CVec4 &a)
{
#if defined(_M_IX86)
    int mask = 0x7fffffff;
    CVec4 r;
    __asm {
        mov     esi, a
        movss   xmm0, mask
        shufps  xmm0, xmm0, 0
        andps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_andnot_ps(_mm_set1_ps(-0.0f), a.v);
    return r;
#endif
}

// FUNCTION: 0x001073e0
// A wheel that came off, as a sphere, against the world: accumulates the triangles it touches, then pushes it out, applies
// the impulse along the averaged normal and a friction, and lets it come to rest when it is slow.
void __stdcall CollideWheelWithWorld(CB3CollidingBody *carIn)
{
    CONV_STACK(carIn);
    CB3CollidingBody *car = carIn;
    CVec4 tq;
    CVec4 imp;
    CContactList *list = car->m_contacts;
    CVec4 sumN;
    sumN.x = 0.0f;
    sumN.y = 0.0f;
    sumN.z = 0.0f;
    CVec4 sumP;
    sumP.x = 0.0f;
    sumP.y = 0.0f;
    sumP.z = 0.0f;
    int hits = 0;
    car->m_touching = false;
    car->m_contactKind = CONTACTKIND_NONE;
    car->m_hitStrength = 0.0f;
    car->m_pushedBack = false;
    int count = list->count;
    if (count == 0) {
        return;
    }
    CVec4 pos;
    const CVec4 *row3 = &car->m_matrix->row[3];
    pos.x = row3->x;
    pos.y = row3->y;
    pos.z = row3->z;
    pos.w = car->m_boundRadius;
    for (int i = 0; i < count; i++) {
        if (0.1f > car->m_direction.Dot(list->tris[i].row[3])) {
            CVec4 n;
            if (TriangleSphereTest(&pos, &list->tris[i].row[0], &list->tris[i].row[1], &list->tris[i].row[2], &n)) {
                sumN += n;
                CVec4 touch = n * (0.0f - pos.w);
                touch += pos;
                sumP += touch;
                car->m_touching = true;
                car->m_pushOut += n * MaxF(0.0f, pos.w - Vec4Sub(pos, list->tris[i].row[0]).Dot(n));
                list = car->m_contacts;
                car->m_contactSurface = list->ids[i];
                hits++;
            }
        }
        count = car->m_contacts->count;
    }
    if (car->m_touching) {
        float inv = 1.0f / (float) hits;
        car->m_contactKind = CONTACTKIND_WALL;
        car->m_contactPoint = sumP * inv;
        if (sumN.Dot(sumN) < 2.3283064e-10f) {
            sumN = -car->m_direction;
        } else {
            sumN.Normalise();
        }
        car->m_contactNormal = sumN;
        CVec4 v;
        v = ((CPlayerCar *) car)->VelocityAt(&car->m_contactPoint);
        float j = ContactImpulse(car, &car->m_contactNormal, &car->m_contactPoint, &v, car->m_restitution, &imp);
        if (j > 0.0f) {
            ((CCarEntity *) car)->ApplyImpulse(imp, car->m_contactPoint);
            car->m_hitStrength = j;
            car->m_pushedBack = true;
        } else {
            car->m_hitStrength = 0.0f;
        }
        CVec4 slide = Vec4Sub(v, car->m_contactNormal * v.Dot(car->m_contactNormal)) * car->m_mass * -0.5f;
        if (slide.Dot(slide) > 1.0f) {
            car->m_force += slide;
            ((CCarEntity *) car)->TorqueAt(tq, car->m_contactPoint, slide);
            car->m_torque += tq;
        } else {
            CVec4 d = car->Velocity() * 0.95f;
            car->m_velocityX = d.x;
            car->m_velocityY = d.y;
            car->m_velocityZ = d.z;
            car->m_speed *= 0.95f;
        }
        car->m_angMomentum *= 0.99f;
        if (car->m_angVelocity.Dot(car->m_angVelocity) < 1.0f) {
            if (car->m_speed < 1.0f) {
                car->m_atRest = true;
            }
        }
    }
}

// FUNCTION: 0x00107940
// Slot 3 (StopCrashing) of a loose part: Reset, and its next step does nothing.
void CB3CollidingBody::ResetAndSkipStep()
{
    ((CLooseBodyPart *)this)->m_skipNextStep = true;
    Reset();
}

// FUNCTION: 0x00107e90
// Projects an oriented box onto `axis` and returns the covered interval [*outMin, *outMax].
// The box must be read through the parameter itself, not through a local copy of the pointer, or 0x1084E0 changes.
void ProjectBox(const COrientedBox *box, const CVec4 *axis, float *outMin, float *outMax)
{
    CVec4 proj;
    proj.x = axis->Dot(box->m_axis[0]);
    proj.y = axis->Dot(box->m_axis[1]);
    proj.z = axis->Dot(box->m_axis[2]);
    proj = AbsOf(proj) * box->m_half;
    float radius = proj.z + proj.y + proj.x;
    float centre = box->m_centre.Dot(*axis);
    *outMin = centre - radius;
    *outMax = centre + radius;
}

// FUNCTION: 0x00107fd0
// Whether `axis` separates the two boxes; if not, *overlap gets how far they overlap along it.
bool IsSeparatingAxis(const CVec4 *axis, const COrientedBox *boxA, const COrientedBox *boxB, float *overlap)
{
    float minA, maxB, minB, maxA;
    ProjectBox(boxA, axis, &minA, &maxA);
    ProjectBox(boxB, axis, &minB, &maxB);
    if (minA > maxB || minB > maxA)
        return true;
    *overlap = MinF(maxA, maxB) - MaxF(minA, minB);
    return false;
}

// FUNCTION: 0x00108080
// Returns the box corner on the far side of point_dir: the centre moved by each half extent against the
// sign of point_dir's component along that axis.
CVec4 DeepestCorner(const COrientedBox *box, const CVec4 *point_dir)
{
    CVec4 axis0, axis1, axis2, corner;
    axis0.v = box->m_axis[0].v;
    axis1.v = box->m_axis[1].v;
    axis2.v = box->m_axis[2].v;
    corner.v = box->m_centre.v;
    float proj0 = point_dir->Dot(axis0);
    float proj1 = point_dir->Dot(axis1);
    float proj2 = point_dir->Dot(axis2);
    if (proj0 < -krFaceEpsilon)
        corner.v = _mm_add_ps(corner.v, (axis0 * box->m_half.x).v);
    else if (proj0 > krFaceEpsilon)
        corner.v = _mm_sub_ps(corner.v, (axis0 * box->m_half.x).v);
    if (proj1 < -krFaceEpsilon)
        corner.v = _mm_add_ps(corner.v, (axis1 * box->m_half.y).v);
    else if (proj1 > krFaceEpsilon)
        corner.v = _mm_sub_ps(corner.v, (axis1 * box->m_half.y).v);
    if (proj2 < -krFaceEpsilon)
        corner.v = _mm_add_ps(corner.v, (axis2 * box->m_half.z).v);
    else if (proj2 > krFaceEpsilon)
        corner.v = _mm_sub_ps(corner.v, (axis2 * box->m_half.z).v);
    return corner;
}

// The constant -0.001f. 0x108240 must read it from here, not as a number.
extern const float g_k3B1A54[];         // 0x003B1A54  -0.001f
#define kMinusThousandth g_k3B1A54[0]

// FUNCTION: 0x00108240
// Moves the box centre to the face, edge or corner of the box that looks away from the direction `in` (written to
// `res`), and fills `out6` with how far the box reaches from there along each axis (min, max).
CVec4 *SnapToBoxFace(const COrientedBox *box, float *out6, CVec4 *res, const CVec4 *in)
{
    CONV_STACK(res);
    const __m128 axisX = box->m_axis[0].v;
    const __m128 axisY = box->m_axis[1].v;
    const __m128 axisZ = box->m_axis[2].v;
    CVec4 pos;
    pos = box->m_centre;
    float dotX = in->Dot(box->m_axis[0]);
    float dotY = in->Dot(box->m_axis[1]);
    const float minusTwo = -2.0f;
    float dotZ = in->Dot(box->m_axis[2]);
    const float lowEdge = kMinusThousandth;
    if (dotX < lowEdge) {
        pos += CVec4(axisX) * box->m_half.x;
        out6[0] = box->m_half.x * minusTwo;
        out6[1] = 0.0f;
    } else {
        if (dotX > krFaceEpsilon) {
            pos -= CVec4(axisX) * box->m_half.x;
            out6[0] = 0.0f;
            out6[1] = box->m_half.x * 2.0f;
        } else {
            out6[0] = 0.0f - box->m_half.x;
            out6[1] = box->m_half.x;
        }
    }
    if (dotY < lowEdge) {
        pos += CVec4(axisY) * box->m_half.y;
        out6[2] = box->m_half.y * minusTwo;
        out6[3] = 0.0f;
    } else {
        if (dotY > krFaceEpsilon) {
            pos -= CVec4(axisY) * box->m_half.y;
            out6[2] = 0.0f;
            out6[3] = box->m_half.y * 2.0f;
        } else {
            out6[2] = 0.0f - box->m_half.y;
            out6[3] = box->m_half.y;
        }
    }
    if (dotZ < lowEdge) {
        pos += CVec4(axisZ) * box->m_half.z;
        out6[4] = box->m_half.z * minusTwo;
        out6[5] = 0.0f;
    } else {
        if (dotZ > krFaceEpsilon) {
            pos -= CVec4(axisZ) * box->m_half.z;
            out6[4] = 0.0f;
            out6[5] = box->m_half.z * 2.0f;
        } else {
            out6[4] = 0.0f - box->m_half.z;
            out6[5] = box->m_half.z;
        }
    }
    memcpy(res, &pos, sizeof(CVec4));
    return res;
}

// 0x0040A5B0: the unit axes box C takes are kXAxis, kYAxis and kZAxis of core/consts/worldaxes.h.

static __forceinline __m128 ScaleRow(__m128 v, float s) { return _mm_mul_ps(v, _mm_load1_ps(&s)); }

// FUNCTION: 0x001084e0 ?BoxVsBox@@
// Separating-axis test of box B (its two corners cornersB, placed by the matrix placeB) against box C (cornersC, identity
// axes): the three face axes of each (in the order 0, 2, 1) and the nine edge cross products (0x107FD0 per axis, any gap
// returns false). With pt given, the axis of least overlap (per unit length) is the contact normal, pointing
// from C to B; the contact point is C's deepest corner (a B face), B's deepest corner (a C face) or the closest
// point of the two edges, and *overlapOut gets the overlap. The 15 tests must be written out, and the x product of B's centre
// must go through ScaleRow.
bool BoxVsBox(const void *cornersB, int cornersC, const CMatrix *placeB, const void *overlapOut, CVec4 *pt, CVec4 *dir)
{
    CVec4 point;                        // the middle of box B, then the contact point (must be one variable)
    CVec4 normal;                       // the contact normal
    CVec4 edgePlane;                    // the edge plane's normal in the edge arm
    COrientedBox boxC, boxB;
    CVec4 axes[15];
    float overlap[15];
    const CVec4 *boundsB = (const CVec4 *)cornersB;
    const CVec4 *boundsC = (const CVec4 *)cornersC;
    point = Vec4Add(boundsB[1], boundsB[0]) * 0.5f;
    CVec4 alongZ = placeB->row[2] * point.z;
    CVec4 alongY = placeB->row[1] * point.y;
    boxB.m_centre.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(placeB->row[3].v, ScaleRow(placeB->row[0].v, point.x)), alongY.v), alongZ.v);
    boxB.m_corner[0] = boundsB[0];
    boxB.m_corner[1] = boundsB[1];
    boxB.m_half = Vec4Sub(boundsB[0], boundsB[1]) * 0.5f;
    boxB.m_axis[0] = placeB->row[0];
    boxB.m_axis[1] = placeB->row[1];
    boxB.m_axis[2] = placeB->row[2];
    boxC.m_centre = Vec4Add(boundsC[1], boundsC[0]) * 0.5f;
    boxC.m_axis[0] = *(const CVec4 *)&kXAxis;
    boxC.m_axis[1] = *(const CVec4 *)&kYAxis;
    boxC.m_axis[2] = *(const CVec4 *)&kZAxis;
    boxC.m_corner[0] = boundsC[0];
    boxC.m_corner[1] = boundsC[1];
    boxC.m_half = Vec4Sub(boundsC[0], boundsC[1]) * 0.5f;
#define SAT_TEST(k) \
    if (IsSeparatingAxis(&axes[k], &boxB, &boxC, &overlap[k])) return false
#define SAT_CROSS(k, i, j) axes[k] = Vec4Cross(boxB.m_axis[i], boxC.m_axis[j]); SAT_TEST(k)
    axes[0] = boxB.m_axis[0]; SAT_TEST(0);
    axes[1] = boxB.m_axis[2]; SAT_TEST(1);
    axes[2] = boxB.m_axis[1]; SAT_TEST(2);
    axes[3] = boxC.m_axis[0]; SAT_TEST(3);
    axes[4] = boxC.m_axis[2]; SAT_TEST(4);
    axes[5] = boxC.m_axis[1]; SAT_TEST(5);
    SAT_CROSS(6, 0, 0); SAT_CROSS(7, 0, 2); SAT_CROSS(8, 0, 1);
    SAT_CROSS(9, 2, 0); SAT_CROSS(10, 2, 2); SAT_CROSS(11, 2, 1);
    SAT_CROSS(12, 1, 0); SAT_CROSS(13, 1, 2); SAT_CROSS(14, 1, 1);
#undef SAT_CROSS
#undef SAT_TEST
    if (!pt)
        return true;
    // The axis of least overlap. The cross products are not unit vectors yet, so each overlap is divided by the axis's length;
    // two parallel edges give no axis.
    float best = 3.4028235e+38f;
    int bestAxis = -1;
    for (int i = 0; i < 15; i++) {
        if (IsNearZero(axes[i]))
            continue;
        float len = axes[i].NormaliseLength();
        overlap[i] /= len;
        if (best > overlap[i]) {
            best = overlap[i];
            bestAxis = i;
        }
    }
    if (bestAxis == -1)
        return false;
    CVec4 toC;
    toC.v = _mm_sub_ps(boxC.m_centre.v, boxB.m_centre.v);
    // Each case below must have its own result stores and return.
    normal = axes[bestAxis];
    if (toC.Dot(normal) > 0.0f)
        normal *= -1.0f;
    if (bestAxis < 3) {                 // a face of B
        point = DeepestCorner(&boxC, &(const CVec4 &)-normal);
        {
            float deep = best;          // must be read once for both uses
            point.v = _mm_sub_ps(point.v, _mm_mul_ps(normal.v, _mm_load1_ps(&deep)));
            *(float *)overlapOut = deep;
        }
        *pt = point;
        *dir = normal;
        return true;
    }
    if (bestAxis < 6) {                 // a face of C
        point = DeepestCorner(&boxB, &normal);
        {
            float deep = best;
            point.v = _mm_add_ps(point.v, _mm_mul_ps(normal.v, _mm_load1_ps(&deep)));
            *(float *)overlapOut = deep;
        }
        *pt = point;
        *dir = normal;
        return true;
    }
    // Edge i of B against edge j of C: from B's edge nearest to C (point), along it to where it meets the plane through C's
    // edge and the normal, but not past the ends of B's edge (reach).
    int k = bestAxis - 6;
    int i = s_satAxisOrder[k / 3];
    k -= k / 3 * 3;             // must not be `%`
    int j = s_satAxisOrder[k];
    float reach[6];
    {
        CVec4 res;                      // must be in a block of its own
        point = *SnapToBoxFace(&boxB, reach, &res, &normal);
    }
    CVec4 cornerC;
    cornerC = DeepestCorner(&boxC, &(const CVec4 &)-normal);
    edgePlane = Vec4Cross(normal, boxC.m_axis[j]);
    float slope = boxB.m_axis[i].Dot(edgePlane);
    if (Abs(slope) < krEdgeEpsilon)
        return false;
    float t = (edgePlane.Dot(cornerC) - point.Dot(edgePlane)) / slope;
    t = ClampF(t, reach[2 * i], reach[2 * i + 1]);
    point += boxB.m_axis[i] * t;
    {
        float deep = best;
        point.v = _mm_add_ps(point.v, _mm_mul_ps(normal.v, _mm_load1_ps(&deep)));
        *(float *)overlapOut = deep;
    }
    *pt = point;
    *dir = normal;
    return true;
}

// 0x108EF0 must call the box test through this wrapper, and must be compiled with inline_depth(1): then the wrapper
// is expanded, but the transforms and the matrix product stay calls.
static __forceinline bool SatTest(const CMatrix *placeB, const void *cornersB, int cornersC, const void *overlap, CVec4 *pt, CVec4 *dir)
{
    return BoxVsBox(cornersB, cornersC, placeB, overlap, pt, dir);
}
#pragma inline_depth(1)
// The address of a returned temporary.
#define AddrOf(e) (&(const CVec4 &)(e))
// FUNCTION: 0x00108ef0
// The box against box test (BoxVsBox) for two bodies: boxB placed by placeB, boxC by placeC, whose inverse is inverseC. First B's
// matrix in the space of C is worked out; the contact point and normal are turned back to the world with placeC. `overlap` gets how
// far they overlap.
bool BodiesTouch(const void *boxB, const CMatrix *placeB, int boxC, const CMatrix *placeC, const CMatrix *inverseC, const void *overlap, CVec4 *pt, CVec4 *dir)
{
    // With inline_depth(1) a CMatrix assignment would become a call, so the rows are copied as __m128.
    const CMatrix &t = *placeB * *inverseC;
    CMatrix prod;
    ((__m128 *)&prod)[0] = ((const __m128 *)&t)[0];
    ((__m128 *)&prod)[1] = ((const __m128 *)&t)[1];
    ((__m128 *)&prod)[2] = ((const __m128 *)&t)[2];
    ((__m128 *)&prod)[3] = ((const __m128 *)&t)[3];
    bool hit = SatTest(&prod, boxB, boxC, overlap, pt, dir);
    if (pt) {
        *(__m128 *)pt = *(const __m128 *)AddrOf(TransformPoint(*placeC, *pt));
    }
    if (dir) {
        *(__m128 *)dir = *(const __m128 *)AddrOf(TransformDirection(*placeC, *dir));
    }
    return hit;
}
#pragma inline_depth()

// FUNCTION: 0x00108f90 Mat3Transpose
// Transposes a 3x3 matrix in place. Must be inline and never expanded, like Mat3Mul.
inline __declspec(noinline)
void Mat3Transpose(CMat3 *m)
{
    CVec4 r0 = m->row[0];
    CVec4 r1 = m->row[1];
    CVec4 r2 = m->row[2];
    m->row[0].y = r1.x;
    m->row[0].z = r2.x;
    m->row[1].x = r0.y;
    m->row[1].z = r2.y;
    m->row[2].x = r0.z;
    m->row[2].y = r1.z;
}

// FUNCTION: 0x00109040 Mat3Mul
// Must be inline and never expanded.
inline __declspec(noinline)
// Multiplies two 3x3 matrices (rows stored as SSE vectors): each result row is the sum of lhs rows
// scaled by the components of the matching rhs row.
CMat3 *__stdcall Mat3Mul(CMat3 *out, const CMat3 &rhs, const CMat3 &lhs)
{
    CONV_STACK_ASM(rhs);
    CMat3 result;
    {
        CVec4 scaledZ = lhs.row[2] * rhs.row[0].z;
        CVec4 scaledY = lhs.row[1] * rhs.row[0].y;
        CVec4 scaledX = lhs.row[0] * rhs.row[0].x;
        result.row[0].v = _mm_add_ps(_mm_add_ps(scaledX.v, scaledY.v), scaledZ.v);
    }
    {
        CVec4 scaledZ = lhs.row[2] * rhs.row[1].z;
        CVec4 scaledY = lhs.row[1] * rhs.row[1].y;
        CVec4 scaledX = lhs.row[0] * rhs.row[1].x;
        result.row[1].v = _mm_add_ps(_mm_add_ps(scaledX.v, scaledY.v), scaledZ.v);
    }
    {
        CVec4 scaledZ = lhs.row[2] * rhs.row[2].z;
        CVec4 scaledY = lhs.row[1] * rhs.row[2].y;
        CVec4 scaledX = lhs.row[0] * rhs.row[2].x;
        result.row[2].v = _mm_add_ps(_mm_add_ps(scaledX.v, scaledY.v), scaledZ.v);
    }
    memcpy(out, &result, sizeof(CMat3));    // must be memcpy
    return out;
}

// Sets one row of a 3x3 matrix from its components. 0x109190 must set its rows with this.
static __forceinline void SetRow3(CVec4 &row, float x, float y, float z)
{
    row.x = x;
    row.y = y;
    row.z = z;
}

// FUNCTION: 0x00109190
// Sets the body's inverse inertia (the three values of the diagonal, for turns about its left, up and forward axes) and works out
// its world-space form: R^T * I * R, the axes being the rows of R.
void CVehicle::SetInertia(float aboutLeft, float aboutUp, float aboutForward)
{
    SetRow3(m_invInertiaBody.row[0], aboutLeft, 0.0f, 0.0f);
    SetRow3(m_invInertiaBody.row[1], 0.0f, aboutUp, 0.0f);
    SetRow3(m_invInertiaBody.row[2], 0.0f, 0.0f, aboutForward);
    CMat3 r;
    CMat3 rt;
    rt = r = *(const CMat3 *)m_matrix;
    Mat3Transpose(&rt);
    CMat3 t;
    m_invInertia = *Mat3Mul(&t, rt, m_invInertiaBody);
    m_invInertia = *Mat3Mul(&t, m_invInertia, r);
}

// ---- 0x109270: resets the rigid body of a car, a loose part or a crash object ----
// FUNCTION: 0x00109270
// Puts a rigid body in its start state: no speed, no forces, no contacts, mass 1, not at rest, no racer (-1), and
// empties the shared contact list. m_hullKind and m_hull must be stored through pointers.
bool __stdcall PrepareCollidingBody(CB3CollidingBody *s)
{
    CMat3 r;
    memset(&r, 0, sizeof(CMat3));
    memset(&s->m_invInertiaBody, 0, sizeof(CMat3));
    memset(&s->m_invInertia, 0, sizeof(CMat3));
    CMat3 id;
    id.row[0].x = 1.0f; id.row[0].y = 0.0f; id.row[0].z = 0.0f;
    id.row[1].x = 0.0f; id.row[1].y = 1.0f; id.row[1].z = 0.0f;
    id.row[2].x = 0.0f; id.row[2].y = 0.0f; id.row[2].z = 1.0f;
    r.row[0].x = 1.0f; r.row[0].y = 0.0f; r.row[0].z = 0.0f;
    r.row[1].x = 0.0f; r.row[1].y = 1.0f; r.row[1].z = 0.0f;
    r.row[2].x = 0.0f; r.row[2].y = 0.0f; r.row[2].z = 1.0f;
    CMat3 rt(id);
    CMat3 t;
    Mat3Mul(&t, rt, s->m_invInertiaBody);
    s->m_invInertia = t;
    CMat3 t2;
    Mat3Mul(&t2, s->m_invInertia, r);
    s->m_invInertia = t2;
    s->m_contacts->count = 0;
    s->m_invMatrix.row[0] = g_vecX;
    s->m_invMatrix.row[1] = g_vecY;
    s->m_invMatrix.row[2] = g_vecZ;
    s->m_invMatrix.row[3] = g_vecOrigin;
    s->m_velocityX = 0.0f;
    s->m_velocityY = 0.0f;
    s->m_velocityZ = 0.0f;
    s->m_speed = 0.0f;
    s->m_direction.x = 0.0f;
    s->m_direction.y = 0.0f;
    s->m_direction.z = 1.0f;
    CVec4 zero4(_mm_setzero_ps());
    s->m_angVelocity = zero4;
    s->m_angMomentum = zero4;
    s->m_force = zero4;
    s->m_torque = zero4;
    s->m_impulse = zero4;
    s->m_angImpulse = zero4;
    s->m_pushOut = zero4;
    s->m_contactAxis.y = 0.0f;
    s->m_contactAxis.z = 0.0f;
    s->m_contactAxis.x = 1.0f;
    s->m_matrix = 0;
    memset(&s->m_contactPoint, 0, 0x60);
    s->m_hitStrength = 0.0f;
    s->m_contactPoint = zero4;
    s->m_contactNormal = zero4;
    s->m_contactSurface = 0;
    s->m_contactKind = CONTACTKIND_NONE;
    s->m_carContactPoint = zero4;
    char *hullReady = &s->m_hullKind;
    *hullReady = HULLKIND_NONE;
    CHull **hull = &s->m_hull;
    *hull = 0;
    s->m_boundCentreX = 0.0f;
    s->m_boundCentreY = 0.0f;
    s->m_boundCentreZ = 0.0f;
    s->m_boundRadius = 0.0f;
    s->m_comHeight = 0.0f;
    s->m_restitution = 0.1f;
    s->m_boxMin.v = zero4.v;               // must copy the .v member
    s->m_boxMax.v = zero4.v;
    s->m_debugSlot = 0;
    s->m_atRest = 0;
    s->m_20F = 0;
    s->m_crashed = 0;
    s->m_touchingCar = 0;
    s->m_touching = 0;
    s->m_pushedBack = 0;
    s->m_fixedAxis = 0;
    s->m_mass = 1.0f;
    s->m_1FC = -0.75f;
    s->m_streamSection = 0;
    s->m_streamIndex = 0;
    s->m_racerIndex = -1;
    g_contactStore.m_count = 0;
    g_contactStore.m_triList = g_contactStoreTris;
    g_contactStore.m_idList = g_contactStoreIds;
    return true;
}

// R^T of a rotation's 3x3 part.
static __forceinline CMat3 Mat3Transposed(const CMat3 &r)
{
    CMat3 rt;
    rt.row[0].x = r.row[0].x; rt.row[0].y = r.row[1].x; rt.row[0].z = r.row[2].x;
    rt.row[1].x = r.row[0].y; rt.row[1].y = r.row[1].y; rt.row[1].z = r.row[2].y;
    rt.row[2].x = r.row[0].z; rt.row[2].y = r.row[1].z; rt.row[2].z = r.row[2].z;
    return rt;
}

__forceinline void CVehicle::IntegrateStep(float dt)
{
    CB3CollidingBody *body = (CB3CollidingBody *)this;
    CVec4 weight = g_gravity4;          // the gravity, then the force from it
    CVec4 dtv;
    dtv.x = dt;
    dtv.y = dt;
    dtv.z = dt;
    if (body->m_touchingCar)
        body->m_atRest = 0;
    // Gravity: on a wreck and a prop it acts at the point m_comHeight above the origin, so that it turns them too.
    CVec4 massY;                        // the gravity has only a y part
    massY.x = kUnity;
    massY.y = body->m_mass;
    massY.z = kUnity;
    weight *= massY;
    if (!body->m_crashed && body->m_driverKind != DRIVERKIND_PROP) {
        body->m_force.v = _mm_add_ps(body->m_force.v, weight.v);
    } else {
        CMatrix *mat = body->m_matrix;
        __m128 pos = mat->row[3].v;
        __m128 up = mat->row[1].v;
        float arm = body->m_comHeight;
        CVec4 point;
        point.v = _mm_add_ps(_mm_mul_ps(up, _mm_load1_ps(&arm)), pos);
        ((CCarEntity *)body)->ApplyForce(weight, point);
    }
    // A body at rest stays where it is.
    if (body->m_atRest) {
        body->m_angVelocity.v = _mm_setzero_ps();
        body->m_angMomentum.v = _mm_setzero_ps();
        float *vel0 = &body->m_velocityX;
        vel0[0] = 0.0f;
        vel0[1] = 0.0f;
        vel0[2] = 0.0f;
        vel0[3] = 0.0f;
        body->m_direction = body->m_matrix->row[2];
        body->m_force.v = _mm_setzero_ps();
        body->m_torque.v = _mm_setzero_ps();
        body->m_impulse.v = _mm_setzero_ps();
        body->m_angImpulse.v = _mm_setzero_ps();
        body->m_pushOut.v = _mm_setzero_ps();
        body->m_hitStrength = 0.0f;
        body->m_contactKind = CONTACTKIND_NONE;
        body->m_touching = 0;
        body->m_pushedBack = 0;
    }
    // Forces to impulses, impulses to velocity and angular momentum.
    body->m_impulse += CVec4(_mm_mul_ps(body->m_force.v, dtv.v));
    CVec4 turnImpulse;
    turnImpulse.v = _mm_mul_ps(body->m_torque.v, dtv.v);
    CVec4 zero(_mm_setzero_ps());
    body->m_force = zero;
    body->m_angImpulse += turnImpulse;
    float mass = body->m_mass;
    CVec4 newVel;
    newVel.v = _mm_add_ps(body->Velocity().v, _mm_div_ps(body->m_impulse.v, _mm_load1_ps(&mass)));
    body->m_torque = zero;
    body->m_velocityX = newVel.x;
    body->m_velocityY = newVel.y;
    body->m_velocityZ = newVel.z;
    CVec4 capped;                       // no faster than 120 m/s upwards
    capped.v = body->Velocity().v;
    body->m_impulse = zero;
    if (capped.y > 120.0f) {
        body->m_velocityX = capped.x;
        body->m_velocityY = 120.0f;
        body->m_velocityZ = capped.z;
    }
    body->m_angMomentum += body->m_angImpulse;
    body->m_angImpulse = zero;
    // The angular velocity: the inverse inertia times the angular momentum.
    float x = body->m_angMomentum.x, y = body->m_angMomentum.y, z = body->m_angMomentum.z;
    __m128 pz = _mm_mul_ps(body->m_invInertia.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(body->m_invInertia.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(body->m_invInertia.row[0].v, _mm_load1_ps(&x));
    body->m_angVelocity = Vec4Add(CVec4(_mm_add_ps(px, py)), CVec4(pz));
    float len2 = body->m_angVelocity.Dot(body->m_angVelocity);
    if (len2 > 10000.0f) {
        // Meant as a limit of 100 rad/s, but the vector is divided by its length twice: what is left is 100 / length, less than
        // 1 rad/s, so for this step the body all but stops turning. A mistake of the original.
        body->m_angVelocity.Normalise();
        float cut = (kUnity / Sqrt(len2)) * 100.0f;
        body->m_angVelocity *= cut;
        body->m_angMomentum *= 0.95f;
    }
    // Move and turn it, then push it out of what it touches.
    body->m_matrix->row[3] += CVec4(_mm_mul_ps(body->Velocity().v, dtv.v));
    CMatrix *place = body->m_matrix;
    CVec4 turn;                         // the turn of this step, radians about each axis
    turn.v = _mm_mul_ps(body->m_angVelocity.v, dtv.v);
    place->row[2].v = _mm_sub_ps(place->row[2].v, Vec4Cross(place->row[2], turn).v);
    place->row[1].v = _mm_sub_ps(place->row[1].v, Vec4Cross(place->row[1], turn).v);
    place->row[0].v = _mm_sub_ps(place->row[0].v, Vec4Cross(place->row[0], turn).v);
    place->Orthonormalise();
    place->row[3].v = _mm_add_ps(place->row[3].v, body->m_pushOut.v);
    body->m_pushOut = zero;
    // The inverse inertia in the world for the new place: rt * the body's own * r, where r is the rotation and rt its transpose.
    CMat3 r;
    r = *(const CMat3 *)place;
    CMat3 product;
    // The transpose must be written out here (not Mat3Transposed), or Mat3Transpose (0x108F90) changes.
    CMat3 rt;
    rt.row[0].x = r.row[0].x; rt.row[0].y = r.row[1].x; rt.row[0].z = r.row[2].x;
    rt.row[1].x = r.row[0].y; rt.row[1].y = r.row[1].y; rt.row[1].z = r.row[2].y;
    rt.row[2].x = r.row[0].z; rt.row[2].y = r.row[1].z; rt.row[2].z = r.row[2].z;
    Mat3Mul(&product, CMat3(rt), body->m_invInertiaBody);
    body->m_invInertia = product;
    CMat3 rotated;
    Mat3Mul(&rotated, body->m_invInertia, r);
    body->m_invInertia = rotated;
    body->m_invMatrix = *body->m_matrix;
    InvertRigid(&body->m_invMatrix);
    CVec4 vel;
    vel.v = body->Velocity().v;
    SetVelocity(vel);
}
// 0x000FF270 is CMatrix::Orthonormalise (core/matrix.h; src/net/networkplayer.cpp).

// FUNCTION: 0x00109560 ?Integrate@CVehicleBaseView@@UAEXM@Z
// One integration step of the rigid body: gravity and the accumulated forces become impulses, the impulses change
// the velocity and the spin; the velocity (its upward part limited to 120 m/s) and the angular velocity (above 100 rad/s it is
// cut down, see there) move the position and rotate the matrix rows, the world inverse inertia is rebuilt, and the inverse
// matrix, the speed and the direction are set again.
// Virtual slot 0 of the rigid-body base (vehiclesim.h CVehicleBaseView); the work is in IntegrateStep above.
void CVehicleBaseView::Integrate(float dt)
{
    CONV_STACK(dt);
    ((CVehicle *)this)->IntegrateStep(dt);
}

// FUNCTION: 0x00109bb0
// Sets the inverse inertia of the body from its box and mass, as SetPartInertia (0x121F80) does. The first two results
// must go through a CVec4, the third through a float.
void CVehicle::SetRealisticMomentsOfInertia()
{
    float hx = MaxF(m_boxMax.x, 0.0f - m_boxMin.x);
    float hy = MaxF(m_boxMax.y, 0.0f - m_boxMin.y);
    float hz = MaxF(m_boxMax.z, 0.0f - m_boxMin.z);
    float zz = hz * hz, yy = hy * hy;
    CVec4 inv;
    inv.x = 1.0f / ((yy + zz) * m_mass * 0.5f);
    float xx = hx * hx;
    inv.y = 1.0f / ((xx + zz) * m_mass * 0.5f);
    float iz = 1.0f / ((xx + yy) * m_mass * 0.5f);
    SetInertia(inv.x, inv.y, iz);
}

// ==== data this file owns ====
char g_contactLock;                                      // 0x00478A30
// ==== end of data ====
