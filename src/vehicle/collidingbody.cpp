// More of CB3CollidingBody, the part that all cars, loose props and loose car parts share (0x109CE0-0x10A9D0; the rest is in
// rigidbody.cpp): collects the road and wall triangles near the body, starts and clears its crash state, sets its matrix; also
// the impulse of a hit between such a body and a driving traffic car. "car" stands for any body here.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krFrontProbe  = 100.0f;                                     // no reader found
const float krRearProbe   = 120.0f;                                     // no reader found
const float krContactGap  = 0.1f;                                       // no reader found
const float krContactPull = -0.75f;                                     // no reader found

#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include <string.h>
#include <stddef.h>

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krRestSpin        = 0.3f;                                   // read squared (0x109EA0)
const float krRestSpeed       = 0.3f;                                   // 0x109EA0 (vehicle/playercarphysics.cpp)
const float krSlideSpeed      = 1200.0f;                                // read squared (0x109EA0)
const float krContactFriction = -0.6f;                                  // 0x109EA0 (vehicle/playercarphysics.cpp)

extern const float krRestSpin2 = krRestSpin * krRestSpin;               // 0x005A3A94 0.09 read by 0x109EA0 (vehicle/playercarphysics.cpp)
extern const float krSkidMinSq = krSlideSpeed * krSlideSpeed;           // 0x005A538C 1.44e+06 read by 0x109EA0 (vehicle/playercarphysics.cpp)

// The original file has these constants too: where it reads the first four is not known, and the last two are read from another file
// here (0x109EA0). This function only keeps them.
inline float UnplacedConstants366(float r) { return r * krFrontProbe + r * krRearProbe + r * krContactGap + r * krContactPull + r * krRestSpeed + r * krContactFriction; }
#include "hud/playercars.h"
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
#include "core/random.h"
#include "gamemodes/offlinemodes.h"
#include "cg1/intersection.h"
#include "vehicle/carentity.h"
#include "traffic/trafficcar.h"
#include "vehicle/surfacetypes.h"
#include "game/b3game.h"                // g_game.crashSetup2P

extern char g_contactLock;              // 0x00478A30 1 = the list being gathered is full; each gathering clears it first

// One row of a 3x3 matrix from its components (the same helper as in 0x109190). Must take the row by reference.
static __forceinline void SetRow3(CVec4 &row, float x, float y, float z)
{
    row.x = x;
    row.y = y;
    row.z = z;
}

// FUNCTION: 0x00109ce0
// Called for each world triangle near the body: keeps it, unless its surface type is one of the four that wrecks and loose
// things pass through: what is there for the camera only, shadows, what is there for driving cars only, and the game's chevrons
// (the walls against driving the wrong way).
bool CollectSurfaceCallback(CMeshItem *item, CB3CollidingBody *car)
{
    // MATCH_VOLATILE: the byte must be read once and then masked.
    unsigned int type = *(MATCH_VOLATILE unsigned char *)&item->surface->type;
    type &= 0xFF;
    if (type == SURFACE_CAMERA_COLLISION_ONLY || type == SURFACE_SHADOW || type == SURFACE_DRIVE_COLLIDE_ONLY || type == SURFACE_GAME_CHEVRONS)
        return true;
    return AddContactTri(item, car);
}

// Builds the probe point (matrix position, w = radius) and opens the contact lock. Must be a helper that gets the matrix
// as an argument.
static __forceinline void BeginSurfaceProbe(CVec4 *p, const CMatrix *mat, float w)
{
    const CVec4 *pos = &mat->row[3];
    p->w = w;
    p->x = pos->x;
    p->y = pos->y;
    float z = pos->z;
    g_contactLock = 0;
    p->z = z;
}

// FUNCTION: 0x00109d20 ?CollectSurfaces@CB3CollidingBody@@
// Collects the world triangles within m_boundRadius of the body into m_contacts. If it is outside the loaded part of its world
// stream, it may move to the other stream (only in split screen, and not a car that a local player drives).
void CB3CollidingBody::CollectSurfaces()
{
    m_contacts->count = 0;
    CMatrix *mat = m_matrix;
    char stream = m_streamIndex;
    CVec4 p;
    BeginSurfaceProbe(&p, mat, m_boundRadius);
    const CVec4 *pos = &mat->row[3];
    m_streamSection = WorldSectionAt(&g_worldStreams[stream], pos);
    if (m_streamSection == -1 && m_driverKind != DRIVERKIND_LOCAL && g_session == &g_splitScreenStage) {
        stream = 1 - stream;
        m_streamIndex = stream;
        m_streamSection = WorldSectionAt(&g_worldStreams[stream], pos);
    }
    // WalkB's 2nd and 3rd parameters are really the position and the callback (worldstream.h calls them fn and a).
    if (m_streamSection >= 0)
        g_worldStreams[m_streamIndex].WalkB(m_streamSection, &p, (void *)CollectSurfaceCallback, this);
}

// FUNCTION: 0x00109e10
// Marks the car as crashed; `value` is the racer that caused it.
void CB3CollidingBody::Arm(char value, int)
{
    if (!m_crashed) {
        m_racerIndex = value;
        m_crashed = true;
        m_atRest = false;
    }
}

// FUNCTION: 0x00109e40
// Clears the crash state and the contact sums.
void CB3CollidingBody::Reset()
{
    m_crashed = false;
    m_atRest = false;
    m_racerIndex = -1;
    memset(&m_contactPoint, 0, 0x60);
    m_contactPoint.v = _mm_setzero_ps();
    m_contactNormal.v = _mm_setzero_ps();
    m_contactSurface = 0;
    m_hitStrength = 0.0f;
    m_contactKind = CONTACTKIND_NONE;
    m_carContactPoint.v = _mm_setzero_ps();
}

// FUNCTION: 0x0010a440
void SetCarMatrix(CB3CollidingBody *car, const CMatrix *m)
{
    *car->m_matrix = *m;
    car->m_invMatrix = *m;
    InvertRigid(&car->m_invMatrix);
}

// v * m (v's w ignored).
static __forceinline CVec4 HitRotate(const CMat3 &m, const CVec4 &v)
{
    float x = v.x, y = v.y, z = v.z;
    __m128 pz = _mm_mul_ps(m.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(m.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(m.row[0].v, _mm_load1_ps(&x));
    CVec4 w;
    w.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    return w;
}

// FUNCTION: 0x0010a490
// The impulse between a body with physics (a) and a driving traffic car (b) at a contact, as in ContactImpulse2 (0x10F8D0), but
// the traffic car, which has no inertia, gets one here: from its own mass, but from the box and the matrix of the other body,
// where its own would be expected; perhaps a mistake of the original. Returns the impulse j and writes n * -|j| to force.
// The restitution comes as the bits of a float.
float __stdcall ContactImpulseBox(CB3TrafficVehicle *b, CCarEntity *a, const CVec4 *point, const CVec4 *vel, const CVec4 *normal, int restitutionBits, CVec4 *force)
{
    float x = MaxF(a->m_boxMax.x, 0.0f - a->m_boxMin.x);
    float y = MaxF(a->m_boxMax.y, 0.0f - a->m_boxMin.y);
    float z = MaxF(a->m_boxMax.z, 0.0f - a->m_boxMin.z);
    CMatrix *matrixA = a->m_matrix;
    CMat3 basis, basisT;
    float vn;
    CVec4 ca, cb;                       // each body's angular part of the denominator
    {
        CMat3 invInertiaB;                        // the inverse inertia in box space, then in the world
        CMat3 tmp;                      // must be declared in this block
        SetRow3(invInertiaB.row[0], 1.0f / ((y * y + z * z) * b->m_mass * 0.5f), 0.0f, 0.0f);
        SetRow3(invInertiaB.row[1], 0.0f, 1.0f / ((x * x + z * z) * b->m_mass * 0.5f), 0.0f);
        SetRow3(invInertiaB.row[2], 0.0f, 0.0f, 1.0f / ((x * x + y * y) * b->m_mass * 0.5f));
        basis = *(CMat3 *)matrixA;
        basisT = basis;
        Mat3Transpose(&basisT);
        invInertiaB = *Mat3Mul(&tmp, basisT, invInertiaB);
        invInertiaB = *Mat3Mul(&tmp, invInertiaB, basis);
        vn = normal->Dot(*vel);
        CVec4 ra = Vec4Sub(*point, matrixA->row[3]);
        CVec4 rb = Vec4Sub(*point, b->m_matrix.row[3]);
        CVec4 rxn;
        rxn = Vec4Cross(ra, *normal);
        CVec4 wa = HitRotate(a->m_invInertia, rxn);
        // ca = wa x ra; must be mixed with the other body's terms like this
        __m128 wa1 = _mm_shuffle_ps(wa.v, wa.v, 0xC9);
        __m128 wa2 = _mm_shuffle_ps(wa1, wa1, 0xC9);
        __m128 ra1 = _mm_shuffle_ps(ra.v, ra.v, 0xD2);
        __m128 ra2 = _mm_shuffle_ps(ra1, ra1, 0xD2);
        rxn = Vec4Cross(rb, *normal);
        CVec4 wb = HitRotate(invInertiaB, rxn);
        cb = Vec4Cross(wb, rb);
        ca.v = _mm_sub_ps(_mm_mul_ps(wa1, ra1), _mm_mul_ps(wa2, ra2));
    }
    CVec4 sum = Vec4Add(ca, cb);
    float j = (0.0f - (1.0f + *(float *)&restitutionBits) * vn) / (sum.Dot(*normal) + (1.0f / b->m_mass + 1.0f / a->m_mass));
    float mag = -(float)fabs(j);
    force->v = _mm_mul_ps(normal->v, _mm_load1_ps(&mag));
    return j;
}

// FUNCTION: 0x0010a8e0
// Adds one triangle and its surface to the car's list, which holds 96. False once it is full, and then for
// every further triangle until the next gathering begins (g_contactLock).
bool AddContactTri(CMeshItem *item, CB3CollidingBody *car)
{
    if (!g_contactLock) {
        if (car->m_contacts->count < 0x60) {
            CMatrix *tri;                   // the three corners, then the normal
            CB3CollidingBody *tmp1 = car;
            int n = tmp1->m_contacts->count;
            const CVec4 *src = (const CVec4 *)item;
            tri = &(*tmp1->m_contacts).tris[n];
            CVec4 *c0 = tri->row;
            tri->row[0] = src[2];
            tri->row[1] = src[3];
            tri->row[2] = src[4];
            tri->row[3] = src[1];
            car->m_contacts->ids[n] = *(short *)&item->surface->type;        // the type and the flags
            car->m_contacts->count = n + 1;
            return true;
        }
    }
    g_contactLock = 1;
    return false;
}

// FUNCTION: 0x0010a960
// Stops the car: no speed, spin or forces; its direction of travel (m_direction) becomes the way it points.
void StopImmediately(CPlayerCar *car)
{
    car->m_angVelocity = CVec4(_mm_setzero_ps());
    car->m_angMomentum = CVec4(_mm_setzero_ps());
    car->m_velocityY = car->m_velocityX = 0.0f;
    CPlayerCar *tmp0 = car;
    car->m_velocityZ = 0.0f;
    CPlayerCar *tmp1 = tmp0;
    tmp1->m_speed = 0.0f;
    car->m_direction = car->m_matrix->row[2];
    car->ZeroForces();
}
#include "vehicle/contactstore.h"
CContactStore g_contactStore;                                // 0x005A3AA0
