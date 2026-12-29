// The physics body every car has, a racer's as well as a crashed traffic car: first set-up (ConstructVehiclePhysics), clearing it
// (PrepareVehiclePhysics) and binding it to a car model and its damage state (BindModel). Then the parts that hang on their hinges
// after a hit (a door, the bonnet): their inertia, their contact with the world and their swing; UpdateHingedPart in
// wreckparts.cpp is their step. Also the contact of a box with triangles, and two matrix helpers.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fadelevel.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include <string.h>
#include <math.h>
#include "core/conv.h"
#include "traffic/carview.h"
#include "gamemodes/carparts.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"
#include "traffic/carbody.h"
#include "race/flowrecord.h"
#include "fx/fxtypes.h"
#include "ai/airoad.h"
#include "world/eventdata.h"
#include "core/matrix.h"                    // TransformPointsInline
#include "core/basis.h"                     // LookBasisCall / MakeBasisCall

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krTrailerMaxAngle  = 15.0f;
const float krTrailerAngleStep = 8.0f;
const float krTrailerUp        = 1.0f;                                  // read by CWheelRec::Reset, as the plain number 1

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants377(float r) { return r * krTrailerMaxAngle + r * krTrailerAngleStep; }

// FUNCTION: 0x00121bc0
// The matrix of something at `pos` with the up axis `up` that looks along `fwd` as far as that allows.
CMatrix MakeMatrix(const CVec4 &up, const CVec4 &pos, const CVec4 &fwd)
{
    CONV_STACK_ASM(up);
    CMatrix m = LookAt(up, fwd);
    m.row[3] = pos;
    return m;
}

// The cross product must be a macro here: MakeBasis is compiled with inline_depth(0), so that CVec4::Normalise
// (0x11640) stays a call.
#define CROSS(r, a, b)                              \
    { __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9);   \
      __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2);   \
      __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);     \
      __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);     \
      (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); }

#pragma inline_depth(0)
// A rotation with row 0 = a, which must have length 1; row 1 is b made square to a, and row 2 their cross product.
// Every caller must call it through MakeBasisCall (core/basis.h).
// FUNCTION: 0x00121c00
CMatrix MakeBasis(const CVec4 &a, const CVec4 &b)
{
    CMatrix m;
    m.row[0].v = a.v;
    m.row[1].v = b.v;
    CROSS(m.row[2].v, m.row[0].v, m.row[1].v);
    m.row[2].Normalise();
    CROSS(m.row[1].v, m.row[2].v, m.row[0].v);
    return m;
}
#pragma inline_depth()

// FUNCTION: 0x00122090
// Adds the turn that an impulse at `point` gives the part about its hinge's place. An impulse, in spite of the name: it goes into
// m_angImpulse, not m_torque.
void CInertiaView::AddTorqueAt(const CVec4 &point, const CVec4 &impulse)
{
    CVec4 r = Vec4Sub(point, Matrix()->row[3]);
    CVec4 t = Vec4Cross(r, impulse);
    m_angImpulse = Vec4Add(m_angImpulse, t);
}

// FUNCTION: 0x00121eb0
// Sets the body's inverse inertia to the diagonal (invX, invY, invZ) and works out its world version. Both products must use the
// one `product` and be read back through the returned pointer.
void CInertiaView::Init(float invX, float invY, float invZ)
{
    // The stores must go through these copies of the row pointer.
    CVec4 *localRows;
    CVec4 *firstRows;
    firstRows = localRows = m_local.row;
    firstRows[0].x = invX;
    firstRows[0].y = 0.0f;
    firstRows[0].z = 0.0f;
    firstRows[1].x = 0.0f;
    firstRows[1].z = 0.0f;
    localRows[1].y = invY;
    CVec4 *row = localRows;
    CVec4 *row2 = row;
    row2[2].x = 0.0f;
    row2[2].y = 0.0f;
    CMat3 basisT;
    localRows[2].z = invZ;
    CMat3 basis;
    basisT = basis = *m_basis;
    Mat3Transpose(&basisT);
    CMat3 product;
    m_world = *Mat3Mul(&product, basisT, m_local);
    m_world = *Mat3Mul(&product, m_world, basis);
}

// FUNCTION: 0x00121c90
void CWheelRec::Reset()
{
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    memset(this, 0, sizeof(*this));
    CVec4 zero;
    zero.v = _mm_setzero_ps();
    m_pos = zero;
    m_contactPoint = zero;
    m_contactNormal = up;
    m_lastPos.v = _mm_setzero_ps();
    m_lastContactPoint.v = _mm_setzero_ps();
    m_driveTorque = 0.0f;
    m_spinAngle = 0.0f;
    m_spinRate = 0.0f;
    m_lastRideHeight = 0.0f;
    m_rideHeight = 0.0f;
    m_68 = 0.0f;
    m_skidState = WHEEL_ROLLS;
    m_smoke = 0;
    m_dust = 0;
    m_dirt = 0;
    m_fxFrac0 = 0;
    m_fxFrac1 = 0;
    m_fxFrac2 = 0;
    m_fxFrac3 = 0;
    m_skid = 0;
    m_skidTime = -krTrailerUp;
    m_surface = 0;
    m_bump = 0;
    m_onGround = 0;
    m_landed = 0;
    m_restHeight = 0.0f;
}

// FUNCTION: 0x00122c20
CCarHull *__stdcall CopyCarHull(CCarHull *dst, const CCarHull *src)
{
    dst->m_hdr = src->m_hdr;
    for (int i = 0; i < 40; i++)
        dst->m_a[i] = src->m_a[i];
    for (int i = 0; i < 40; i++)
        dst->m_b[i] = src->m_b[i];
    for (int i = 0; i < 22; i++)
        dst->m_c[i] = src->m_c[i];
    for (int i = 0; i < 60; i++)
        dst->m_d[i] = src->m_d[i];
    for (int i = 0; i < 22; i++)
        dst->m_e[i] = src->m_e[i];
    return dst;
}

// ---- The car physics set-up reached from ResetEntityTable / InitRacerSlot. ----
#include "physics/cardamage.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/collisionhull.h"
// The car's own hull (the arrays of the CHull stand behind it).
#define CAR_HULL(car) ((CHull *)&(car)->m_hullStorage)
#include "vehicle/contactstore.h"       // g_contactStore 0x005A3AA0
#include "core/vec4init.h"
extern CVec4F g_carVecZero;          // 0x004A3830 (zero vector)

static inline void Mat3SetIdentity(CMat3 &m)
{
    m.row[0].x = 1.0f; m.row[0].y = 0.0f; m.row[0].z = 0.0f;
    m.row[1].x = 0.0f; m.row[1].y = 1.0f; m.row[1].z = 0.0f;
    m.row[2].x = 0.0f; m.row[2].y = 0.0f; m.row[2].z = 1.0f;
}

// FUNCTION: 0x00121d70
// Resets the body of one hinged part (CVehicle::m_partBodies): no motion, the hinge shut, the mass 260. m_world gets m_local turned
// by the identity, so the same numbers.
int __stdcall ResetPartRecord(CInertiaView *rec)
{
    CONV_STACK(rec);
    CMat3 identity;
    Mat3SetIdentity(identity);
    CMat3 identity2;
    Mat3SetIdentity(identity2);
    CMat3 identityCopy = identity;
    CMat3 product;
    Mat3Mul(&product, identityCopy, rec->m_local);
    rec->m_world = product;
    CMat3 product2;
    Mat3Mul(&product2, rec->m_world, identity2);
    rec->m_world = product2;
    CInertiaView *body = rec;              // must be a copy
    CVec4 *vectors = &body->m_lastVelocity;      // the five vectors from here on
    vectors[0].v = _mm_setzero_ps();
    vectors[1].v = _mm_setzero_ps();
    vectors[2].v = _mm_setzero_ps();
    vectors[3].v = _mm_setzero_ps();
    vectors[4].v = _mm_setzero_ps();
    body->m_hingeAngle = 0.0f;
    body->m_mass = 260.0f;
    body->m_basis = 0;
    body->m_BC = 0;
    return 0;
}

// FUNCTION: 0x00121f80
// The part's inverse inertia from its box (the largest corner, then the smallest) and mass, about the part's origin.
void SetPartInertia(CInertiaView *rec, const float *box)
{
    float hx = MaxF(box[0], 0.0f - box[4]);
    float hy = MaxF(box[1], 0.0f - box[5]);
    float hz = MaxF(box[2], 0.0f - box[6]);
    float z2 = hz * hz, y2 = hy * hy;
    CVec4 inv;                          // must hold the first two results only; keep the order of the squares
    inv.x = 1.0f / ((y2 + z2) * rec->m_mass * 0.5f);
    float x2 = hx * hx;
    inv.y = 1.0f / ((x2 + z2) * rec->m_mass * 0.5f);
    float c = 1.0f / ((x2 + y2) * rec->m_mass * 0.5f);
    rec->Init(inv.x, inv.y, c);
}

// FUNCTION: 0x001220f0
// The contact impulse of a hinged part, the twin of ContactImpulse (src/vehicle/rigidbody.cpp): j = -(1 + e)(n.v) / (1/mass +
// n.((I^-1 (r x n)) x r)), with n the normal, v the velocity at the point, e the restitution, r = point - the part's position and
// I^-1 = m_world. Returns j, negative when the two move apart; *out = n * |j|.
float __stdcall PartContactImpulse(CInertiaView *part, const CVec4 *n, const CVec4 *point, const CVec4 *v, float e,
                                   CVec4 *out)
{
    __m128 nv = n->v;                   // must be read once, here
    float vn = n->Dot(*v);
    CVec4 r = Vec4Sub(*point, ((const CMatrix *)part->m_basis)->row[3]);
    CVec4 rxn = Vec4Cross(r, *n);
    float x = rxn.x, y = rxn.y, z = rxn.z;
    __m128 pz = _mm_mul_ps(part->m_world.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(part->m_world.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(part->m_world.row[0].v, _mm_load1_ps(&x));
    CVec4 w;
    w.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    float denom = 1.0f / part->m_mass + Vec4Cross(w, r).Dot(*n);
    float num = (e + 1.0f) * vn;
    float j = (0.0f - num) / denom;
    float aj = fabsf(j);                // must be fabsf, not Abs
    out->v = _mm_mul_ps(nv, _mm_load1_ps(&aj));
    return j;
}

// FUNCTION: 0x00122500
// First-time set-up of a car's physics body (at boot, from ResetVehicleBank / SetUpLocalCar): the shared
// contact list, the body reset, six default wheels and the suspension defaults.
// ONLY-MATCHING: the three BLOCK_BORDERs, the three volatile reads and the order of the stores must stay.
void ConstructVehiclePhysics(CVehicle *car)
{
    car->m_driverKind = DRIVERKIND_NONE;
    car->m_matrix = 0;
    car->m_contacts = (CContactList *)&g_contactStore;
    g_contactStore.m_count = 0;
    g_contactStore.m_triList = g_contactStoreTris;
    g_contactStore.m_idList = g_contactStoreIds;
    PrepareCollidingBody((CB3CollidingBody *)car);
    // The six wheels, with a radius that BindModel replaces by the car's own. The first and the last must be written out, not
    // done in the loop.
    car->m_wheels[0].m_scaleY = 1.0f;
    car->m_wheels[0].m_scaleX = 1.0f;
    BLOCK_BORDER(wheel0)
    car->m_wheels[0].m_radius = 29.0f;
    car->m_wheelMounts[0] = 0;
    for (int i = 1; i < 5; i++) {
        CWheelRec *w = &car->m_wheels[i];
        w->m_scaleY = 1.0f;
        w->m_scaleX = 1.0f;
        w->m_radius = 29.0f;
        car->m_wheelMounts[i] = 0;
    }
    car->m_wheels[5].m_scaleY = 1.0f;
    car->m_wheels[5].m_scaleX = 1.0f;
    __m128 zero = _mm_setzero_ps();
    BLOCK_BORDER(limits)
    // MATCH_VOLATILE: the three limits must be read here and in this order.
    float limitB = *(const MATCH_VOLATILE float *)&k60000;          // 60000
    float limitC = *(const MATCH_VOLATILE float *)&k5000;           // 5000
    car->m_wheels[5].m_radius = 29.0f;
    float limitA = *(const MATCH_VOLATILE float *)&kFifth;          // 0.2
    car->m_wheelMounts[5] = 0;
    car->m_numWheels = 0;
    car->m_numWheelsCopy = 0;
    _mm_store_ss(&car->m_attachHeightFront, zero);
    _mm_store_ss(&car->m_attachHeightRear, zero);
    _mm_store_ss(&car->m_steerAngle, zero);
    car->m_inAir = 0;
    car->m_travelFront = limitA;
    car->m_stiffnessFront = limitB;
    car->m_dampingFront = limitC;
    car->m_travelRear = limitA;
    car->m_stiffnessRear = limitB;
    car->m_dampingRear = limitC;
    car->m_wheelsCollided = 1;
    BLOCK_BORDER(state)
    *(char *)&car->m_surface = 0;
    CAR_HULL(car)->numVerts = 0;
    CAR_HULL(car)->numPlanes = 0;
    CAR_HULL(car)->numEdges = 0;
    car->m_hullKind = HULLKIND_CAR;
    car->m_hull = CAR_HULL(car);
    car->m_boxMin = g_carVecZero;
    car->m_boxMax = g_carVecZero;
    car->m_boundCentreX = g_carVecZero.x;
    car->m_boundCentreY = g_carVecZero.y;
    car->m_boundCentreZ = g_carVecZero.z;
    car->m_boundRadius = 2.0f;
}

// FUNCTION: 0x00122710
// Clears a car's physics state (wheels, parts, contacts) before its set-up. Returns PrepareCollidingBody's
// result (the caller 0x110420 ignores it).
bool PrepareVehiclePhysics(CVehicle *car)
{
    bool ok = PrepareCollidingBody((CB3CollidingBody *)car);
    if (ok) {
        memset(CAR_HULL(car), 0, sizeof(CCarHull));
        memset(car->m_wheels, 0, sizeof(car->m_wheels));
        memset(&car->m_attachHeightFront, 0, 0x20);     // the suspension, front and rear
        car->m_def = 0;
        car->m_damage = 0;
        memset(car->m_wheelMounts, 0, sizeof(car->m_wheelMounts));
        memset(car->m_partBodies, 0, sizeof(car->m_partBodies));
        car->m_steerAngle = 0.0f;
        car->m_surface = 0;
        car->m_inAir = 0;
        car->m_numWheels = 0;
        car->m_numWheelsCopy = 0;
        car->m_crashSteering = 0;
        car->m_crashStartHeight = 9999.0f;
        memset(car->m_1170, 0, sizeof(car->m_1170));
        memset(car->m_scrapeEmitter, 0, sizeof(car->m_scrapeEmitter));
        memset(car->m_hullFaces, 0, sizeof(car->m_hullFaces));
        car->m_hull = CAR_HULL(car);
        car->m_rampFacesOn = 0;
        car->m_crashRampFacesOn = 0;
        car->m_hullKind = HULLKIND_CAR;
        car->m_collisionOff = 0;
        car->m_settleFrames = 0;
    }
    return ok;
}

// BindModel must call SCarPartFx::Prepare through this wrapper, or 0x131780 further down changes.
static __forceinline void BindPartFx(SCarDamage *dmg, SCarDefinition *def)
{
    dmg->fx.Prepare(def, dmg);
}

// FUNCTION: 0x00122830 ?BindModel@CVehicle@@
// Binds the car to its definition (SCarDefinition, with the model) and its damage state (SCarDamage): the wheels, the hinged parts,
// the damage solver, the box and the hull. The car starts whole and untouched. Always returns true.
bool CVehicle::BindModel(const void *defp, const void *damagep)
{
    SCarDefinition *def = (SCarDefinition *)defp;
    SCarDamage *dmg = (SCarDamage *)damagep;
    PrepareCollidingBody((CB3CollidingBody *)this);
    m_damage = dmg;
    m_def = def;
    m_matrix = &def->m;
    SCarPartModel *model = def->model;
    m_numWheels = model->numWheels;
    int i = 0;
    // Must stay a do-while behind a test, with walked pointers for the radius and the wheel and an index for the rest.
    if (i < m_numWheels) {
        int *radius = (int *)dmg->wheelRadius;
        int *wp = (int *)&m_wheels[0].m_scaleX;
        do {
            CMatrix *src = &dmg->wheelMatrix[i];
            ((CWheelRec *)(wp - 28))->Reset();  // the wheel's start is 28 ints before its m_scaleX
            m_wheelMounts[i] = src;
            wp[0] = *(int *)&src->row[0].x;
            wp[-1] = *(int *)&src->row[1].y;    // m_scaleY
            wp[-8] = *radius;                   // m_radius
            i++;
            radius++;
            wp += 48;                           // 0xC0
        } while (i < m_numWheels);
    }
    for (; i < 6; i++)
        m_wheels[i].m_restHeight = 0.0f;
    BindPartFx(m_damage, m_def);
    // ONLY-MATCHING: the zero made in front of the block border, and the three stores from it.
    __m128 zero = _mm_setzero_ps();
    BLOCK_BORDER(still)
    m_hullKind = HULLKIND_CAR;
    _mm_store_ss(&m_boundCentreX, zero);
    _mm_store_ss(&m_boundCentreY, zero);
    _mm_store_ss(&m_boundCentreZ, zero);
    *(int *)&m_boundRadius = *(int *)&def->model->boundRadius;
    const CVec4 *box = &def->model->boxMax;
    m_boxMax = box[0];
    m_boxMin = box[1];
    CCarHull *hull = &m_hullStorage;
    CopyCarHull(hull, (const CCarHull *)def->model->hull);
    hull->m_hdr.arr[1] = hull->m_b;
    hull->m_hdr.arr[0] = hull->m_a;
    hull->m_hdr.arr[2] = hull->m_c;
    hull->m_hdr.arr[3] = hull->m_d;
    hull->m_hdr.arr[4] = hull->m_e;
    m_hull = (CHull *)hull;
    m_hullKind = HULLKIND_CAR;
    memset(m_partBodies, 0, sizeof(m_partBodies));
    for (int k = 0; k < m_def->model->numParts; k++) {
        // m_partBodies must be indexed at every use.
        ResetPartRecord(&m_partBodies[k]);
        *(int *)&m_partBodies[k].m_hingeAngle = *(int *)&def->model->hingeLimit[k];
        m_partBodies[k].Matrix() = &dmg->partBase[k];
        m_partBodies[k].m_BC = 0;
        SetPartInertia(&m_partBodies[k], &m_def->model->partBox[k][0].x);
    }
    m_numWheelsCopy = m_numWheels;
    m_damage->level = 0;
    float *steerAngle = &m_steerAngle;  // these two must be stored through pointers
    *steerAngle = 0.0f;
    char *surface = (char *)&m_surface;
    *surface = 0;
    // m_damage must be read again at every use; each group of floats must go through one pointer.
    float *normal = m_damage->groundNormal;
    m_inAir = 0;
    m_restitution = 0.0f;
    normal[0] = 0.0f;
    normal[1] = 0.0f;
    normal[2] = 0.0f;
    m_damage->groundDist = 9999.0f;
    memset(m_hullFaces, 0, sizeof(m_hullFaces));
    m_rampFacesOn = 0;
    m_crashRampFacesOn = 0;
    m_damage->pointMask = 0;
    m_damage->payload = 0;
    m_damage->payloadDropped = 0;
    m_damage->pending = 0;
    m_damage->sparkCarry[0] = 0;
    m_damage->sparkCarry[2] = 0;
    m_damage->sparkCarry[1] = 0;
    m_damage->sparkCarry[3] = 0;
    float *z = m_damage->ramKick;
    z[0] = 0.0f;
    z[1] = 0.0f;
    z[2] = 0.0f;
    z[3] = 0.0f;
    z = m_damage->explosionPos;           // and explosionTime: the place and time of the last explosion
    z[0] = 0.0f;
    z[1] = 0.0f;
    z[2] = 0.0f;
    z[3] = 0.0f;
    m_crashSteering = 0;
    memset(m_scrapeEmitter, 0, sizeof(m_scrapeEmitter));
    m_collisionOff = 0;
    m_settleFrames = 0;
    return true;
}

#include "vehicle/carentity.h"

#include "core/maths.h"
#include "vehicle/playercar.h"
extern float g_crashWheelLever;                         // 0x003EBF84 (.data, 0.1)

// ---- The contact of a hinged part (PART_DETACHED: it swings, and can be knocked off). ----
#include "cg1/intersection.h"
#include "vehicle/crashdirector.h"
#include "render/viewrender.h"
#include "vehicle/playercar.h"
float AngleBetween(const CVec4 *a, const CVec4 *b);    // 0x000FF160 (src/net/networkplayer.cpp)
#include <math.h>
#include "vehicle/collisionhull.h"     // Vec4Min / Vec4Max (minps/maxps asm)
extern CVec4F g_boxClipMin;           // 0x0040A5E0 .data (1000, 1000, 1000, 0)
extern CVec4F g_boxClipMax;           // 0x0040A5F0 .data (-1000, -1000, -1000, 0)

// ClipTriangleAabb 0x1B0C00 (src/cg1/math/intersection.cpp) as the game expands it in BoxContactTriangles: clips a triangle
// to a box, by its x, z and y slabs. Must be a helper with `tmp` inside.
static __forceinline int ClipTriangleAabbInline(CVec4 *out, const CVec4 *tri, const CAabb *box)
{
    CVec4 tmp[15];
    int n = ClipPolyAxis(out, tri, 3, 0, box->lower.x, box->upper.x);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(tmp, out, n, 2, box->lower.z, box->upper.z);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(out, tmp, n, 1, box->lower.y, box->upper.y);
    if (n < 3)
        return 0;
    return n;
}

// FUNCTION: 0x00107950 ?BoxContactTriangles@@
// A box (boxp: a CAabb; m its matrix, invp the inverse) against a list of the world's triangles (listp: a CContactStore). Each
// triangle is taken into the box's space and clipped to the box; what is left of it adds the triangle's normal to the normal sum,
// its centroid (in the world) to the point sum, and its corners to the lowest and highest corner (in the box's space; both
// pointers may be 0). The first corner of each polygon is left out of these two, probably a mistake of the original. surf is the
// surface of the last triangle that touches. Out: the mean point, the normalised normal sum and the
// push-out along it: how far the box must move along it until the mean point is outside (at least 0.005). Returns whether it
// touches; also false when the normals cancel out.
bool BoxContactTriangles(void *boxp, CMatrix *m, void *invp, void *listp, CVec4 *point, CVec4 *normal, void *surf,
                         CVec4 *lowest, CVec4 *highest, CVec4 *push)
{
    const CAabb *box = (const CAabb *)boxp;
    const CContactStore *list = (const CContactStore *)listp;
    int nil;                                       // ONLY-MATCHING: a zero the compiler does not know to be constant
    memset(&nil, 0, sizeof(nil));
    bool hit = false;
    int count = nil;
    CVec4 mn, mx;
    mn = g_boxClipMin;
    mx = g_boxClipMax;
    push->v = _mm_setzero_ps();
    CVec4 sumP, sumN;
    sumP.v = _mm_setzero_ps();
    sumN.v = _mm_setzero_ps();
    CVec4 c;                                       // the centroid, and the box-space point after the loop (must be one variable)
    int i = 0;
    bool ret;
    if (list->m_count <= nil) {
        ret = *(bool *)&nil;
    out:
        return ret;
    }
    if (!hit) do {                          // ONLY-MATCHING: always true here
        // The triangle (list->m_triList + i * 0x40) must be read again at each use; no local for it.
        CVec4 poly[3];
        TransformPointsInline((const CMatrix *)invp, poly, (const CVec4 *)(list->m_triList + i * 0x40), 3);
        CVec4 clip[32];
        int n = ClipTriangleAabbInline(clip, poly, box);
        if (n < 3)
            continue;
        hit = true;
        sumN += ((const CVec4 *)(list->m_triList + i * 0x40))[3];
        c = clip[0];
        for (int k = 1; k < n; k++) {
            c += clip[k];
            mn = Vec4Min(mn, clip[k]);
            mx = Vec4Max(mx, clip[k]);
        }
        c = c * (1.0f / (float)n);
        CVec4 ln = TransformDirection(*(const CMatrix *)invp, ((const CVec4 *)(list->m_triList + i * 0x40))[3]);   // unused in the original too
        (void)ln;
        c = TransformPoint(*m, c);
        sumP += c;
        *(short *)surf = *(const short *)(list->m_idList + i * 2);
        count++;
    } while (++i < list->m_count);
    ret = hit;
    if (!ret)
        goto out;
    if (lowest)
        *lowest = mn;
    if (highest)
        *highest = mx;
    if (!(kVec4ZeroLenSq > LengthSq(sumN))) {
    sumN.Normalise();
    *normal = sumN;
    sumP = sumP * (1.0f / (float)count);
    *point = sumP;
    CVec4 dir;
    dir = TransformDirection(*(const CMatrix *)invp, sumN);
    // Along each axis: how far the point is from the face it must leave through (d), and how fast the push moves it there (a).
    // The smallest d / a is the push-out; compared by cross products, so that nothing is divided by 0.
    CVec4 &lp = c;
    lp = TransformPoint(*(const CMatrix *)invp, sumP);
    float dx, ax, dy, ay, dz, az;
    if (dir.x >= 0.0f) { dx = lp.x - box->lower.x; ax = dir.x; } else { dx = box->upper.x - lp.x; ax = 0.0f - dir.x; }
    if (dir.y >= 0.0f) { dy = lp.y - box->lower.y; ay = dir.y; } else { dy = box->upper.y - lp.y; ay = 0.0f - dir.y; }
    if (dir.z >= 0.0f) { dz = lp.z - box->lower.z; az = dir.z; } else { dz = box->upper.z - lp.z; az = 0.0f - dir.z; }
    float t;
    if (ay * dx < dy * ax) {
        if (az * dx < dz * ax)
            t = dx / ax;
        else
            t = dz / az;
    } else {
        if (az * dy < dz * ay)
            t = dy / ay;
        else
            t = dz / az;
    }
    if (0.005f > t)
        t = 0.005f;
    *push = sumN * t;
    return hit;
    }
    return false;
}


// Two of the tuning values at the end of the file. Must not be const.
extern float g_crashPartSwing;          // 0x003EBF7C
extern float g_crashPartKnockOff;       // 0x003EBF80

// FUNCTION: 0x00126d40 ?CollideHingedPartWithWorld@CVehicle@@QAEXH@Z
// A part of the car that hangs on its hinge against the triangles near the car: the part's box, in the part's world matrix.
// m_hingeAngle is how far the part may open, in degrees (UpdateHingedPart keeps it within that).
// - No contact: it goes towards the part's limit by 5% of it per step.
// - Contact: the part gets the angular impulse of the contact (restitution 0.1), and m_hingeAngle closes, not past zero, by the
//   angle that the push-out turns the part, taken as a direction at right angles to its hinge (EHingeAxis). The push-out along
//   the hinge itself is dropped. An impulse above 300 sets the part's wear to 1000, so that CrashStep (0x123000) knocks the part
//   off (DetachPart).
void CVehicle::CollideHingedPartWithWorld(int part)
{
    static const float kBrokenPartKnockOffLoad = 1000.0f;   // 0x003B16CC (must be a static of the function)
    CInertiaView *body = &m_partBodies[part];
    if (m_contacts->count == 0)
        return;
    CMatrix M = (*body->Matrix()) * (*m_matrix);
    CMatrix Mw, Minv;               // must be assigned afterwards, not initialised
    Mw = M;
    Minv = M;
    InvertRigid(&Minv);
    CVec4 pushv, point, normal, v, imp;
    short surf;
    bool hit = BoxContactTriangles((char *)m_def->model->partBox[part], &Mw, &Minv, m_contacts, &point,
                                   &normal, &surf, 0, 0, &pushv);
    if (hit) {
    v = ((CPlayerCar *)this)->VelocityAt(&point);
    float j = PartContactImpulse(body, &normal, &point, &v, 0.1f, &imp);
    const CMatrix &carInv = m_invMatrix;
    // To car space. The three vectors must be overwritten in place.
    point = TransformPoint(carInv, point);
    pushv = TransformDirection(carInv, pushv);
    imp = TransformDirection(carInv, imp);
    if (j > 0.0f)
        body->AddTorqueAt(point, imp);
    CVec4 axis;                         // x, y, z are written below (w is never read as a value)

    // Each arm must write the whole axis.
    int kind = m_def->model->partKind[part];
    if (kind == HINGE_X) {
        axis.x = 0.0f; axis.y = 0.0f; axis.z = 1.0f; pushv.x = 0.0f;
    } else if (kind == HINGE_Y) {
        axis.x = 0.0f; axis.y = 0.0f; axis.z = -1.0f; pushv.y = 0.0f;
    } else {
        axis.x = 1.0f; axis.y = 0.0f; axis.z = 0.0f; pushv.z = 0.0f;
    }
    CVec4 sum = Vec4Add(axis, pushv);
    float turn = AngleBetween(&axis, &sum);
    float &ang = body->m_hingeAngle;
    if (0.0f > ang) {
        ang += turn;
        if (ang > 0.0f)
            ang = 0.0f;
    } else {
        ang -= turn;
        if (0.0f > ang)
            ang = 0.0f;
    }
    if (j > g_crashPartKnockOff)
        m_damage->partWear[part] = kBrokenPartKnockOffLoad;
    } else {
        float limit = m_def->model->hingeLimit[part];
        float &angle = body->m_hingeAngle;
        if (Abs(angle) < Abs(limit)) {
            angle = limit * g_crashPartSwing + angle;
            if (Abs(angle) > Abs(limit))
                angle = limit;
        }
    }
}
#include "core/vec4init.h"
extern const CVec4F kPartAxisZ;  // 0x0040AE00 (0,0,1,0)


// The fields must be read through `rec` at each use, not through references.
// FUNCTION: 0x00122270 PartIntegrate
// Turns a hinged part for one step (rec: a CInertiaView): the torque and the impulses change the angular momentum, that times
// the inverse inertia is the spin, and the part's matrix turns by spin * dt and is made orthonormal again. Then m_world is worked
// out anew as R^T * m_local * R (the axes are the rows of R), and the torque and the impulse are cleared.
void __stdcall PartIntegrate(char *rec, float dt)
{
#define BODY ((CInertiaView *)rec)
    BODY->m_angImpulse += BODY->m_torque * dt;
    BODY->m_angMomentum += BODY->m_angImpulse;
    const CVec4 *I = BODY->m_world.row;
    float lx = BODY->m_angMomentum.x;
    float ly = BODY->m_angMomentum.y;
    float lz = BODY->m_angMomentum.z;
    CVec4 xy, z;
    xy.v = _mm_add_ps(_mm_mul_ps(I[0].v, _mm_load1_ps(&lx)), _mm_mul_ps(I[1].v, _mm_load1_ps(&ly)));
    z.v = _mm_mul_ps(I[2].v, _mm_load1_ps(&lz));
    BODY->m_angVelocity = Vec4Add(xy, z);
    CVec4 s = BODY->m_angVelocity * dt;
    CInertiaView *bv = (CInertiaView *)rec;
    bv->m_basis->row[2] -= Vec4Cross(bv->m_basis->row[2], s);
    bv->m_basis->row[1] -= Vec4Cross(bv->m_basis->row[1], s);
    bv->m_basis->row[0] -= Vec4Cross(bv->m_basis->row[0], s);
    BODY->Matrix()->Orthonormalise();
    const CMatrix *pm = BODY->Matrix();
    CMat3 R, RT;
    R.row[0] = pm->row[0]; R.row[1] = pm->row[1]; R.row[2] = pm->row[2];
    // the transpose, x, y, z only (the w parts of RT are never set)
    RT.row[0].x = R.row[0].x; RT.row[0].y = R.row[1].x; RT.row[0].z = R.row[2].x;
    RT.row[1].x = R.row[0].y; RT.row[1].y = R.row[1].y; RT.row[1].z = R.row[2].y;
    RT.row[2].x = R.row[0].z; RT.row[2].y = R.row[1].z; RT.row[2].z = R.row[2].z;
    CInertiaView *iv = (CInertiaView *)rec;
    // rtb must be a copy of RT, and each product must have a result of its own in a block.
    CMat3 rtb = RT;
    {
        CMat3 t;
        Mat3Mul(&t, rtb, iv->m_local);
        iv->m_world = t;
    }
    {
        CMat3 t;
        Mat3Mul(&t, iv->m_world, R);
        iv->m_world = t;
    }
    BODY->m_torque.v = _mm_setzero_ps();
    BODY->m_angImpulse.v = _mm_setzero_ps();
#undef BODY
}

#ifdef B3_WHOLE_PROGRAM
// ONLY-MATCHING: nothing calls this. Because it takes the address of UpdateHingedPart (0x126520), that function keeps all its
// arguments on the stack, as at the original's three calls (0x11C21E, 0x11C6DE, 0x123763). Why the original kept them
// there is not known. 0x11C490 needs it.
void LinkOnly_Pin126520(void (__stdcall **f)(CVehicle *, int, float))
{
    *f = &UpdateHingedPart;
}
#endif

// ==== data this file owns, in the original's order ====
#include "core/vec4init.h"
float g_crashPartBounce = 0.7f;                          // 0x003EBF6C hinged parts: spin kept, the other way, at the end of the hinge's way
float g_crashPartDrag = 3.0f;                            // 0x003EBF70 ... air drag
float g_crashPartVelDamp = 40.0f;                        // 0x003EBF74 ... how hard a change of the car's velocity swings them
float g_crashPartSpinKeep = 0.98f;                       // 0x003EBF78 ... spin kept in each step
float g_crashPartSwing = 0.05f;                          // 0x003EBF7C ... share of the limit by which they open further in each step
float g_crashPartKnockOff = 300.0f;                      // 0x003EBF80 ... the impulse that knocks them off
float g_crashWheelLever = 0.1f;                          // 0x003EBF84 UpdateCrashSteering: height above the wheel's contact point at which its
                                                         //            sideways force acts, and above the car's origin for the one along it
signed char g_crashSettleFrames = 5;                     // 0x003EBF88 CrashStep: steps that a wreck must be still before it comes to rest
CVec4F g_carVecZero(0.0f, 0.0f, 0.0f, 0.0f);         // 0x004A3830 (must be built with zeros, not left empty)
// ==== end of data ====
