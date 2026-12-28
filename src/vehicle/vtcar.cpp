// CB3CollidingBody, the part all cars share (0x109CE0-0x10A960): collects the road and wall triangles near the car, resets its
// crash state, sets its matrix; also the impulse of a hit between a car and a loose body.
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
const float krRestSpeed       = 0.3f;                                   // 0x109EA0 (vehicle/playercarrumble.cpp)
const float krSlideSpeed      = 1200.0f;                                // read squared (0x109EA0)
const float krContactFriction = -0.6f;                                  // 0x109EA0 (vehicle/playercarrumble.cpp)

extern const float krRestSpin2 = krRestSpin * krRestSpin;               // 0x005A3A94 0.09 read by 0x109EA0 (vehicle/playercarrumble.cpp: g_contactRestSpin)
extern const float krSkidMinSq = krSlideSpeed * krSlideSpeed;           // 0x005A538C 1.44e+06 read by 0x109EA0 (vehicle/playercarrumble.cpp: g_contactSlideImpulse)

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants366(float r) { return r * krFrontProbe + r * krRearProbe + r * krContactGap + r * krContactPull + r * krRestSpeed + r * krContactFriction; }
#define CPlayerCar CPlayerCarRaceView     // hud/racestate.h declares its own CPlayerCar (clashes with vehicle/playercar.h)
#include "hud/racestate.h"
#undef CPlayerCar
#include "core/defs.h"
#include "vehicle/vtcar.h"
#include "core/rdataconst.h"
#include "vehicle/playercar.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "render/water.h"
#include "core/maths.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "core/random.h"
#include "gamemodes/offlinemodes.h"
#include "cg1/intersection.h"
#include "vehicle/carentity.h"
#include "game/raceobj.h"               // g_race.crashSetup2P

extern char g_contactLock;              // 0x00478A30
#include "core/rdataconst.h"

// One row of a 3x3 matrix from its components (the same helper as in 0x109190). Must take the row by reference.
static __forceinline void SetRow3(CVec4 &row, float x, float y, float z)
{
    row.x = x;
    row.y = y;
    row.z = z;
}

// FUNCTION: 0x00109ce0
// Called for each world triangle near the car: keeps it, unless its surface type is one of the four that cars pass through.
bool CollectSurfaceCallback(CMeshItem *item, CB3CollidingBody *car)
{
    // MATCH_VOLATILE: the byte must be read once and then masked.
    unsigned int t = *(MATCH_VOLATILE unsigned char *)&item->surface->type;
    t &= 0xFF;
    if (t == 0x22 || t == 0x23 || t == 0x24 || t == 0x20)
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
// Collects the world triangles near the car into m_contacts. If the car is outside the loaded part of its world stream,
// it may move to the other stream (only for cars that player 1 does not drive, in one of the two-player Crash modes).
void CB3CollidingBody::CollectSurfaces()
{
    m_contacts->count = 0;
    CMatrix *mat = m_matrix;
    char stream = m_stream;
    CVec4 p;
    BeginSurfaceProbe(&p, mat, m_boundRadius);
    const CVec4 *pos = &mat->row[3];
    m_section = WorldSectionAt(&g_worldStreams[stream], pos);
    if (m_section == -1 && m_control != 1 && (void *)g_session == (void *)&g_game.crashSetup2P) {
        stream = 1 - stream;
        m_stream = stream;
        m_section = WorldSectionAt(&g_worldStreams[stream], pos);
    }
    // WalkB's 2nd and 3rd parameters are really the position and the callback (worldstream.h calls them fn and a).
    if (m_section >= 0)
        g_worldStreams[m_stream].WalkB(m_section, &p, (void *)CollectSurfaceCallback, this);
}

// FUNCTION: 0x00109e10
// Marks the car as crashed; `value` is the racer that caused it.
void CB3CollidingBody::Arm(char value, int)
{
    if (!m_armed) {
        m_armValue = value;
        m_armed = true;
        m_atRest = false;
    }
}

// FUNCTION: 0x00109e40
// Clears the crash state and the contact sums.
void CB3CollidingBody::Reset()
{
    m_armed = false;
    m_atRest = false;
    m_armValue = -1;
    memset(&m_contactPoint, 0, 0x60);
    m_contactPoint.v = _mm_setzero_ps();
    m_contactNormal.v = _mm_setzero_ps();
    m_contactSurface = 0;
    m_hitStrength = 0.0f;
    m_contactKind = 0;
    m_carContactPoint.v = _mm_setzero_ps();
}

// FUNCTION: 0x0010a440
void SetCarMatrix(CB3CollidingBody *car, const CMatrix *m)
{
    *car->m_matrix = *m;
    car->m_invMatrix = *m;
    NormaliseLook(&car->m_invMatrix);
}

// What 0x10A490 reads of the first car: its box (+0x1D0/+0x1E0), the world-space inverse inertia rows at +0x40, the mass
// at +0x1F0 and the body matrix at +0x204; of the second body its centre and its mass.
struct CHitBoxCar
{
    char     pad00[0x40];
    CMat3    m_invInertia;              // +0x40
    char     pad70[0x1D0 - 0x70];
    float    m_boxMaxX, m_boxMaxY, m_boxMaxZ;       // +0x1D0 positive half extents
    char     pad1DC[0x1E0 - 0x1DC];
    float    m_boxMinX, m_boxMinY, m_boxMinZ;       // +0x1E0 negative half extents
    char     pad1EC[0x1F0 - 0x1EC];
    float    m_mass;                    // +0x1F0
    char     pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204
};
struct CHitMassCar
{
    char     pad00[0xA0];
    CVec4    m_position;                // +0xA0 row 3 of its copy of the world matrix (CB3CollidingBody::m_invMatrix)
    char     padB0[0x168 - 0xB0];
    float    m_mass;                    // +0x168
};
struct CHitCar;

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
// The impulse between two bodies at a contact, as in 0x10F8D0, but the second body's inverse inertia is made here, from
// the first car's box and orientation and the second body's mass. Returns j and writes n * -|j| to force. `stamp` holds the
// bits of a float, the restitution.
float __stdcall ContactImpulseBox(CHitCar *carB, CHitCar *carA, const CVec4 *point, const CVec4 *vel, const CVec4 *normal, int stamp, CVec4 *force)
{
    CHitBoxCar *a = (CHitBoxCar *)carA;
    CHitMassCar *b = (CHitMassCar *)carB;
    float x = MaxF(a->m_boxMaxX, 0.0f - a->m_boxMinX);
    float y = MaxF(a->m_boxMaxY, 0.0f - a->m_boxMinY);
    float z = MaxF(a->m_boxMaxZ, 0.0f - a->m_boxMinZ);
    CMatrix *m = a->m_matrix;
    CMat3 r, rt;
    float vn;
    CVec4 ca, cb;                       // each body's angular part of the denominator
    {
        CMat3 d;                        // the inverse inertia in box space, then in the world
        CMat3 tmp;                      // must be declared in this block
        SetRow3(d.row[0], 1.0f / ((y * y + z * z) * b->m_mass * 0.5f), 0.0f, 0.0f);
        SetRow3(d.row[1], 0.0f, 1.0f / ((x * x + z * z) * b->m_mass * 0.5f), 0.0f);
        SetRow3(d.row[2], 0.0f, 0.0f, 1.0f / ((x * x + y * y) * b->m_mass * 0.5f));
        r = *(CMat3 *)m;
        rt = r;
        Mat3Transpose(&rt);
        d = *Mat3Mul(&tmp, rt, d);
        d = *Mat3Mul(&tmp, d, r);
        vn = normal->Dot(*vel);
        CVec4 ra = Vec4Sub(*point, m->row[3]);
        CVec4 rb = Vec4Sub(*point, b->m_position);
        CVec4 rxn;
        rxn = Vec4Cross(ra, *normal);
        CVec4 wa = HitRotate(a->m_invInertia, rxn);
        // ca = wa x ra; must be mixed with the other body's terms like this
        __m128 wa1 = _mm_shuffle_ps(wa.v, wa.v, 0xC9);
        __m128 wa2 = _mm_shuffle_ps(wa1, wa1, 0xC9);
        __m128 ra1 = _mm_shuffle_ps(ra.v, ra.v, 0xD2);
        __m128 ra2 = _mm_shuffle_ps(ra1, ra1, 0xD2);
        rxn = Vec4Cross(rb, *normal);
        CVec4 wb = HitRotate(d, rxn);
        cb = Vec4Cross(wb, rb);
        ca.v = _mm_sub_ps(_mm_mul_ps(wa1, ra1), _mm_mul_ps(wa2, ra2));
    }
    CVec4 sum = Vec4Add(ca, cb);
    float j = (0.0f - (1.0f + *(float *)&stamp) * vn) / (sum.Dot(*normal) + (1.0f / b->m_mass + 1.0f / a->m_mass));
    float mag = -(float)fabs(j);
    force->v = _mm_mul_ps(normal->v, _mm_load1_ps(&mag));
    return j;
}

// FUNCTION: 0x0010a8e0
// Adds one triangle and its surface to the car's list, which holds 96. False, and no more this frame, once it is full.
bool AddContactTri(CMeshItem *item, CB3CollidingBody *car)
{
    if (!g_contactLock) {
        if (car->m_contacts->count < 0x60) {
            CMatrix *t;
            CB3CollidingBody *tmp1 = car;
            int n = tmp1->m_contacts->count;
            const CVec4 *src = (const CVec4 *)item;
            t = &(*tmp1->m_contacts).tris[n];
            CVec4 *c0 = t->row;
            t->row[0] = src[2];
            t->row[1] = src[3];
            t->row[2] = src[4];
            t->row[3] = src[1];
            car->m_contacts->ids[n] = *(short *)&item->surface->type;        // the type and the flags
            car->m_contacts->count = n + 1;
            return true;
        }
    }
    g_contactLock = 1;
    return false;
}

// FUNCTION: 0x0010a960
// Stops the car: no speed, spin or forces; it faces where its matrix does.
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
CRumbleHead g_rumbleHead;                                // 0x005A3AA0
extern char g_contactLock;
