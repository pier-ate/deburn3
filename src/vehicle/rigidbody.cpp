// The rigid body every car and loose part is built on: the integration step, the inertia tensor, the impulse of a
// collision and the box against box test. Also the loose parts a car throws off (virtual function table 0x3B1108).
#include "core/consts/barrier.h"

// The first constant of the game's file, in front of the headers'.
const float krMetresPerSecondToMph = 2.2369363f;

#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include <string.h>
#include <stddef.h>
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
#include "assets/hull.h"
#include "core/random.h"
#include "gamemodes/offlinemodes.h"
#include "cg1/intersection.h"
#include "vehicle/carentity.h"
#include "game/raceobj.h"               // g_game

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

// What 0x106720 touches of the body: the world-space inverse inertia rows at +0x40, the mass at
// +0x1F0 and the body matrix pointer at +0x204.
struct CImpulseBody
{
    char     pad00[0x40];
    CMat3    m_invInertia;              // +0x40
    char     pad70[0x1F0 - 0x70];
    float    m_mass;                    // +0x1F0
    char     pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204
};

// FUNCTION: 0x00106720
// Collision impulse along normal at `point` for a closing velocity `vel`: out = normal * |-(e + 1) (n.vel) /
// (1/m + n.((I^-1 (r x n)) x r))|, r = point - position. Must be `extern inline`.
extern inline float __stdcall ContactImpulse(CImpulseBody *car, const CVec4 *normal, const CVec4 *point, const CVec4 *vel, float restitution, CVec4 *out)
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

// ---- 0x1068A0: resets one 0x4E0-byte slot record (the 0x40-entry array walked by 0x110280) ----
// Sibling of ConstructProp (0x119F40, propphysics.cpp) with the +0x220 block set to the unit axes.
struct CLooseProp;
bool __stdcall PrepareCollidingBody(CLooseProp *s);     // 0x00109270
#include "vehicle/contactstore.h"       // g_contactStore 0x005A3AA0
struct CZero8 { int v[8]; void Clear() { v[0] = 0; v[1] = 0; v[2] = 0; v[3] = 0; v[4] = 0; v[5] = 0; v[6] = 0; v[7] = 0; } };
struct CBodyPartHull
{
    // A CHull (vehicle/collisionhull.h): five pointers to the arrays of a box, which stand behind it.
    char *m_tris;                       // +0x00
    char *m_planes;                     // +0x04
    char *m_verts;                      // +0x08
    char *m_edges;                      // +0x0C
    char *m_10;                         // +0x10
    char  m_counts[8];                  // +0x14
    char  m_triStore[0x40 - 0x1C];      // +0x1C
    char  m_planeStore[0x100 - 0x40];   // +0x40
    char  m_vertStore[0x180 - 0x100];   // +0x100
    char  m_edgeStore[0x1A4 - 0x180];   // +0x180
    char  m_store10[0x210 - 0x1A4];     // +0x1A4
};
struct CLooseBodyPart
{
    char         pad000[0x200];
    void        *m_contacts;                 // +0x200
    void        *m_matrix;                 // +0x204
    char         pad208[0x215 - 0x208];
    char         m_driverKind;                 // +0x215
    char         pad216[0x220 - 0x216];
    CVec4        m_partMatrixRight;                 // +0x220
    CVec4        m_partMatrixUp;                 // +0x230
    CVec4        m_partMatrixAt;                 // +0x240
    CVec4        m_partMatrixPos;                 // +0x250
    CVec4        m_centreOffset;                 // +0x260
    CZero8       m_scrapeEmitter;                 // +0x270
    CZero8       m_trailScrape;                 // +0x290
    int          m_ownerCar;                 // +0x2B0
    float        m_age;                 // +0x2B4
    unsigned short m_partIndex;               // +0x2B8
    char         m_partKind;                 // +0x2BA
    char         m_2bb;                 // +0x2BB
    char         pad2bc[4];
    CBodyPartHull m_hullStorage;                 // +0x2C0
};
typedef char CheckSize_CLooseBodyPart[sizeof(CLooseBodyPart) == 0x4D0 ? 1 : -1];


// FUNCTION: 0x001068a0
// Initialises a loose-part object: links it to the shared contact list, resets its transform to identity,
// zeroes its state and points its box hull at the tables inside the object. The two blocks at +0x270 and +0x290 must
// be cleared with memset.
void ConstructBodyPart(CLooseBodyPart *slot)
{
    slot->m_driverKind = 0;
    slot->m_matrix = 0;
    slot->m_contacts = &g_contactStore;
    g_contactStore.m_count = 0;
    g_contactStore.m_triList = g_contactStoreTris;
    g_contactStore.m_idList = g_contactStoreIds;
    PrepareCollidingBody((CLooseProp *)slot);
    slot->m_driverKind = 7;
    slot->m_partMatrixRight = g_vecX;
    slot->m_partMatrixUp = g_vecY;
    slot->m_partMatrixAt = g_vecZ;
    slot->m_partMatrixPos = g_vecOrigin;
    slot->m_ownerCar = 0;
    slot->m_partIndex = 0;
    slot->m_2bb = 0;
    slot->m_partKind = 3;
    slot->m_centreOffset = CVec4(_mm_setzero_ps());
    slot->m_age = 0.0f;
    memset(&slot->m_scrapeEmitter, 0, sizeof(slot->m_scrapeEmitter));
    memset(&slot->m_trailScrape, 0, sizeof(slot->m_trailScrape));
    CBodyPartHull *table = &slot->m_hullStorage;
    memset(table, 0, sizeof(CBodyPartHull));
    table->m_planes = table->m_planeStore;
    table->m_tris = table->m_triStore;
    table->m_verts = table->m_vertStore;
    table->m_edges = table->m_edgeStore;
    table->m_10 = table->m_store10;
}

// ---- 0x1069C0 binds a manager object (the 0x4E0-byte records of the entity table) to a car part ----
struct CBindWheel { float m_radius; char pad04[0xC0 - 4]; };            // 0xC0 per wheel at car+0x870
struct CBindPartRec { char pad00[0x0C]; signed char m_box; char pad0d[3]; CMatrix m_matrix; };   // 0x50 bytes
struct CBindRecTable { char pad00[8]; CBindPartRec *m_parts; };
struct CBindDamage { char pad000[0x180]; CMatrix m_partBase[16]; char pad580[0x1024 - 0x580]; CBindRecTable *m_looseParts; };
struct CBindDef { char pad00[0x40]; unsigned char *m_model; };         // box/extent tables: CVec4 pairs from +0xEA0, flag bytes from +0xADC
struct CBindCar
{
    char          pad000[0x870];
    CBindWheel    m_wheels[4];
    char          padB70[0xCC0 - 0xB70];
    CBindDef     *m_def;                // +0xCC0
    CBindDamage  *m_damage;             // +0xCC4
    CMatrix      *m_wheelMounts[4];             // +0xCC8
};
struct CBindObj
{
    char          pad000[0x1CC];
    float         m_boundRadius;                // +0x1CC extent length
    CVec4         m_boxMax;                // +0x1D0 upper extents
    CVec4         m_boxMin;                // +0x1E0 lower extents
    float         m_mass;                // +0x1F0 mass
    float         pad1f4;
    float         m_restitution;                // +0x1F8
    char          pad1fc[8];
    CMatrix      *m_matrix;                // +0x204 the matrix the object follows
    CHull        *m_hull;                // +0x208 its hull (the table at +0x2C0)
    char          m_hullReady;                // +0x20C
    char          pad20d[0x220 - 0x20D];
    CMatrix       m_partMatrix;                // +0x220
    CVec4         m_centreOffset;                // +0x260 offset of the centre
    char          pad270[0x2B0 - 0x270];
    CBindCar     *m_ownerCar;                // +0x2B0
    float         m_age;                // +0x2B4
    short         m_partIndex;                // +0x2B8 part
    char          m_partKind;                // +0x2BA kind
    unsigned char m_2bb;                // +0x2BB
    char          pad2bc[4];
    CBodyPartHull  m_hullStorage;                // +0x2C0
    char          m_skipNextStep;                // +0x4D0
    char          pad4d1[0x4E0 - 0x4D1];
};
typedef char CheckSize_BindObj[sizeof(CBindObj) == 0x4E0 ? 1 : -1];

static __forceinline CVec4 BoxSum(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}

template <class T> static __forceinline void InitBoxHull(T *o)
{
    CBodyPartHull *b = &o->m_hullStorage;
    b->m_planes = b->m_planeStore;
    b->m_tris = b->m_triStore;
    b->m_verts = b->m_vertStore;
    b->m_edges = b->m_edgeStore;
    b->m_10 = b->m_store10;
    ((CHull *)b)->MakeBox(*(const CHullVec *)&o->m_boxMin, *(const CHullVec *)&o->m_boxMax);
}

// FUNCTION: 0x001069c0
// Binds a manager object to a car part (kind 0: wheel sphere, 1: damage-part box, 2: detached-part box):
// sets up its owner, collision shape and extents, then computes its inertia (SetRealisticMomentsOfInertia).
bool __stdcall BindMgrObj(struct CCarObject *car, int part, char kind, struct CMgrObj *obj)
{
    CBindObj *bound = (CBindObj *)obj;
    CBindCar *owner = (CBindCar *)car;
    PrepareCollidingBody((CLooseProp *)bound);
    bound->m_ownerCar = owner;
    bound->m_partIndex = (short)part;
    bound->m_partKind = kind;
    bound->m_age = 0.0f;
    bound->m_2bb = 0xFF;
    bound->m_skipNextStep = 0;
    if (kind == 0) {
        bound->m_matrix = owner->m_wheelMounts[part];
        float radius = owner->m_wheels[part].m_radius;
        bound->m_hullReady = 1;
        bound->m_hull = (CHull *)&bound->m_hullStorage;
        bound->m_boundRadius = radius;
        ((CHullVec *)&bound->m_boxMin)->Set(-0.1f, 0.0f - radius, 0.0f - radius);
        ((CHullVec *)&bound->m_boxMax)->Set(kTenth, radius, radius);
        InitBoxHull(bound);
        bound->m_centreOffset = CVec4(_mm_setzero_ps());
        bound->m_restitution = 0.7f;
    } else if (kind == 1) {
        bound->m_matrix = &owner->m_damage->m_partBase[part];
        bound->m_hullReady = 1;
        bound->m_hull = (CHull *)&bound->m_hullStorage;
        const CVec4 *srcBox = (const CVec4 *)(owner->m_def->m_model + (part + 0x75) * 32);
        CVec4 *ext = &bound->m_boxMax;
        ext[0] = srcBox[0];
        ext[1] = srcBox[1];
        InitBoxHull(bound);
        bound->m_boundRadius = bound->m_boxMax.Length();
        bound->m_centreOffset = BoxSum(bound->m_boxMin, bound->m_boxMax) * 0.5f;
        int axisFlag = owner->m_def->m_model[bound->m_partIndex + 0xADC];
        if (axisFlag == 0) {
            bound->m_centreOffset.y = 0.0f;
        } else if (axisFlag == 1) {
            bound->m_centreOffset.x = 0.0f;
        } else if (axisFlag == 2) {
            bound->m_centreOffset.z = 0.0f;
            bound->m_centreOffset.y = 0.0f;
        }
    } else if (kind == 2) {
        CBindPartRec *rec = &owner->m_damage->m_looseParts->m_parts[part];
        bound->m_partMatrix = rec->m_matrix;
        bound->m_matrix = &bound->m_partMatrix;
        bound->m_hullReady = 1;
        bound->m_hull = (CHull *)&bound->m_hullStorage;
        const CVec4 *srcBox = (const CVec4 *)(owner->m_def->m_model + (rec->m_box + 0x7B) * 32);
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
// Per-frame physics step of a loose part (m_partKind: 0 = a wheel, 1 = a body part): adds quadratic air drag, damps the
// spin or stops it when the part is slow, runs the rigid-body step, and moves a body part's matrix back from its
// centre of mass to its own origin.
void CB3CollidingBody::UpdateBodyPart(float dt)
{
    if (SkipUpdate()) {
        SkipUpdate() = false;
        return;
    }
    if (m_section == -1)
        return;
    float speed = m_speed;
    float drag = speed * speed * -1.0f;
    m_impulse += m_direction * drag;
    if (m_partKind != 0) {
        m_angMomentum *= 0.98f;
    } else if (m_touching) {
        float sideSpeed = Abs(m_matrix->row[0].Dot(m_contactNormal));
        if (speed < kTenth && sideSpeed < kTenth)
            m_angMomentum = g_carVecZero;
        if (m_touching && sideSpeed < kTenth) {
            RemoveRollMomentum((CPlayerCar *)this);
            CVec4 upComponent;
            upComponent = m_matrix->row[1] * m_matrix->row[1].Dot(m_angMomentum);
            m_angMomentum -= upComponent;
        }
    }
    ((CVehicleBaseView *)this)->CVehicleBaseView::Integrate(dt);   // the base's slot 0
    if (m_partKind == 1) {
        CVec4 offset;
        offset = TransformDirection(*m_matrix, m_centreOffset);
        m_matrix->row[3] -= offset;
        m_invMatrix = *m_matrix;
        NormaliseLook(&m_invMatrix);
    }
    m_age += dt;
}

// FUNCTION: 0x00106ef0
void CB3CollidingBody::ResetTarget()
{
    m_ownerCar = 0;
    m_partKind = 3;
    m_age = 0.0f;
    m_2BB = 0;
}

// ---- 0x106F20 starts a part that comes off its car ----
struct CBoxCarVtbl                      // the virtual slots of the object (a polymorphic class cannot hold the aligned fields)
{
    virtual void v0();
    virtual void v1();
    virtual void Release(int racerIndex, int zero);     // slot 2 (+8)
};
struct CBoxCar
{
    char          pad00[0x10];
    float         m_invInertiaX;        // +0x10 inverse inertia about the part's own x axis (a wheel's axle)
    char          pad14[0x70 - 0x14];
    CMatrix       m_invMatrix;                 // +0x70 copy of the matrix
    char          padB0[0xBC - 0xB0];
    float         m_speed;                 // +0xBC
    char          padC0[0xE0 - 0xC0];
    CVec4         m_angMomentum;                 // +0xE0 angular momentum
    char          padF0[0x100 - 0xF0];
    CVec4         m_angImpulse;                // +0x100
    char          pad110[0x1D0 - 0x110];
    CVec4         m_boxMax;                // +0x1D0
    CVec4         m_boxMin;                // +0x1E0
    float         m_mass;                // +0x1F0
    char          pad1f4[0x204 - 0x1F4];
    CMatrix      *m_matrix;                // +0x204
    CHull        *m_hull;                // +0x208
    char          m_hullReady;                // +0x20C
    char          pad20d[0x218 - 0x20D];
    signed char   m_racerIndex;                // +0x218
    char          pad219[0x260 - 0x219];
    CVec4         m_centreOffset;                // +0x260
    char          pad270[0x2B0 - 0x270];
    CBoxCar      *m_ownerCar;                // +0x2B0 the car it follows
    float         pad2b4;
    short         m_partIndex;                // +0x2B8 part
    char          m_partKind;                // +0x2BA kind
    char          pad2bb[5];
    CBodyPartHull  m_hullStorage;                // +0x2C0
};
typedef char CheckOff_BoxCar[offsetof(CBoxCar, m_hullStorage) == 0x2C0 && offsetof(CBoxCar, m_invMatrix) == 0x70 && offsetof(CBoxCar, m_matrix) == 0x204 && offsetof(CBoxCar, m_partKind) == 0x2BA ? 1 : -1];
extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// FUNCTION: 0x00106f20
// Initialises a detached car part: places it using the owner car's transform, gives it a
// velocity inherited from the owner (plus a random kick for kind 2), and sets up its box hull.
void CCarView::StartLoosePart()
{
    CBoxCar *part = (CBoxCar *) this;
    if (part->m_ownerCar->m_racerIndex >= 0) {
        ((CBoxCarVtbl *) part)->Release(part->m_ownerCar->m_racerIndex, 0);
    }
    const CMatrix worldMat = *part->m_matrix * *part->m_ownerCar->m_matrix;
    *part->m_matrix = worldMat;
    CMatrix *look = &part->m_invMatrix;
    look->row[0] = worldMat.row[0];
    look->row[1] = worldMat.row[1];
    look->row[2] = worldMat.row[2];
    look->row[3] = worldMat.row[3];
    NormaliseLook(look);
    CVec4 vel = ((CPlayerCar *) part->m_ownerCar)->VelocityAt(&part->m_matrix->row[3]) * 1.0f;
    if (2 == part->m_partKind) {
        CRandom &rng = *(CRandom *) g_crashActionDirector;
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
    if (part->m_partKind == 0) {
        part->m_angImpulse = part->m_matrix->row[0] * (part->m_speed / part->m_invInertiaX);
    } else {
        part->m_angMomentum = part->m_ownerCar->m_angMomentum;
        float massRatio = part->m_mass / part->m_ownerCar->m_mass;
        part->m_angMomentum *= massRatio;
        const CVec4 &hingeSpin = ((CVehicle *)part->m_ownerCar)->m_partBodies[part->m_partIndex].m_angMomentum;
        part->m_angMomentum += TransformDirection(*part->m_ownerCar->m_matrix, hingeSpin);
        part->m_angMomentum *= 2.5f;
    }
    if (part->m_partKind == 1) {
        part->m_boxMin -= part->m_centreOffset;
        part->m_boxMax -= part->m_centreOffset;
    }
    part->m_hullReady = 1;
    part->m_hull = (CHull *) & part->m_hullStorage;
    InitBoxHull(part);
}

// ---- 0x109BB0: the box inertia: half-sizes from the +0x1D0 / -(+0x1E0) extents, mass +0x1F0 ----
struct CVehicleBox
{
    char  pad000[0x1D0];
    float m_boxMaxX, m_boxMaxY, m_boxMaxZ;          // +0x1D0 upper extents
    char  pad1dc[4];
    float m_boxMinX, m_boxMinY, m_boxMinZ;          // +0x1E0 lower extents (negated)
    char  pad1ec[4];
    float m_mass;                        // +0x1F0 mass
};

// ---- 0x1072A0 (virtual slot 4: per-frame contact step) and 0x107E90 (box projection) ----
// The offset at +0x260 turned by the car's matrix is added to its position; the copy at +0x70 follows.
static __forceinline void MoveByOffset(CB3CollidingBody *car)
{
    car->m_matrix->row[3] += TransformDirection(*car->m_matrix, car->m_centreOffset);
    car->m_invMatrix = *car->m_matrix;
    NormaliseLook(&car->m_invMatrix);
}

// FUNCTION: 0x001072a0
// Per-frame contact step of a loose part, unless it is at rest (m_atRest): empties the contact list, collects the
// surfaces near it, then handles a wheel (m_partKind 0) as a sphere and everything else as a box.
void CB3CollidingBody::CollideLoosePart()
{
    if (m_atRest) {
        if (m_partKind == 1)
            MoveByOffset(this);
        return;
    }
    m_contacts = (CContactList *)&g_contactStore;
    g_contactStore.m_count = 0;
    g_contactStore.m_triList = g_contactStoreTris;
    g_contactStore.m_idList = g_contactStoreIds;
    if (m_partKind == 0) {
        CollectSurfaces();
        CollideWheelWithWorld(this);
        return;
    }
    if (m_partKind == 1)
        MoveByOffset(this);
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

// A box as 0x107E90 reads it: three axes, the centre and the half extents.
struct CBoxView
{
    char  pad00[0x20];
    CVec4 m_axis[3];                    // +0x20
    CVec4 m_centre;                     // +0x50
    CVec4 m_half;                       // +0x60
};

// What 0x1073E0 touches of the car: the velocity and spin, the force/torque accumulators, the contact
// result (+0x160 point, +0x170 normal), the contact list and the tuning floats.
struct CVtCarBody
{
    char           pad00[0xB0];
    CVec4          m_vel;               // +0xB0 (w = speed at +0xBC)
    CVec4          m_up;                // +0xC0
    CVec4          m_spin;              // +0xD0
    CVec4          m_angMomentum;                // +0xE0
    CVec4          m_force;             // +0xF0
    CVec4          m_torque;            // +0x100
    char           pad110[0x130 - 0x110];
    CVec4          m_push;              // +0x130
    char           pad140[0x160 - 0x140];
    CVec4          m_point;             // +0x160
    CVec4          m_normal;            // +0x170
    char           pad180[0x190 - 0x180];
    short          m_surface;           // +0x190
    char           pad192[2];
    float          m_hitStrength;               // +0x194
    int            m_contactKind;               // +0x198
    char           pad19C[0x1CC - 0x19C];
    float          m_radius;            // +0x1CC
    char           pad1D0[0x1F0 - 0x1D0];
    float          m_mass;              // +0x1F0
    char           pad1F4[4];
    float          m_restitution;       // +0x1F8
    char           pad1FC[4];
    CContactList  *m_contacts;          // +0x200
    CMatrix       *m_matrix;            // +0x204
    char           pad208[0x20E - 0x208];
    bool           m_atRest;               // +0x20E
    char           pad20F[0x212 - 0x20F];
    bool           m_hit;               // +0x212
    bool           m_pushedBack;               // +0x213
};

// FUNCTION: 0x001073e0
// Sphere-vs-contact-triangle response: accumulates the touching triangles, then pushes the car out
// and applies the impulse along the averaged normal.
void __stdcall CollideWheelWithWorld(CB3CollidingBody *carIn)
{
    CONV_STACK(carIn);
    CVtCarBody *car = (CVtCarBody *) carIn;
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
    car->m_hit = false;
    car->m_contactKind = 0;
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
    pos.w = car->m_radius;
    for (int i = 0; i < count; i++) {
        if (0.1f > car->m_up.Dot(list->tris[i].row[3])) {
            CVec4 n;
            if (TriangleBoxTest((const CAabb *)&pos, &list->tris[i].row[0], &list->tris[i].row[1], &list->tris[i].row[2], &n)) {
                sumN += n;
                CVec4 touch = n * (0.0f - pos.w);
                touch += pos;
                sumP += touch;
                car->m_hit = true;
                car->m_push += n * MaxF(0.0f, pos.w - Vec4Sub(pos, list->tris[i].row[0]).Dot(n));
                list = car->m_contacts;
                car->m_surface = list->ids[i];
                hits++;
            }
        }
        count = car->m_contacts->count;
    }
    if (car->m_hit) {
        float inv = 1.0f / (float) hits;
        car->m_contactKind = 1;
        car->m_point = sumP * inv;
        if (sumN.Dot(sumN) < 2.3283064e-10f) {
            sumN = -car->m_up;
        } else {
            sumN.Normalise();
        }
        car->m_normal = sumN;
        CVec4 v;
        v = ((CPlayerCar *) car)->VelocityAt(&car->m_point);
        float j = ContactImpulse((CImpulseBody *) car, &car->m_normal, &car->m_point, &v, car->m_restitution, &imp);
        if (j > 0.0f) {
            ((CCarEntity *) car)->ApplyForce(imp, car->m_point);
            car->m_hitStrength = j;
            car->m_pushedBack = true;
        } else {
            car->m_hitStrength = 0.0f;
        }
        CVec4 slide = Vec4Sub(v, car->m_normal * v.Dot(car->m_normal)) * car->m_mass * -0.5f;
        if (slide.Dot(slide) > 1.0f) {
            car->m_force += slide;
            ((CCarEntity *) car)->TorqueAt(tq, car->m_point, slide);
            car->m_torque += tq;
        } else {
            CVec4 d = car->m_vel * 0.95f;
            car->m_vel.x = d.x;
            car->m_vel.y = d.y;
            car->m_vel.z = d.z;
            car->m_vel.w *= 0.95f;
        }
        car->m_angMomentum *= 0.99f;
        if (car->m_spin.Dot(car->m_spin) < 1.0f) {
            if (car->m_vel.w < 1.0f) {
                car->m_atRest = true;
            }
        }
    }
}

// FUNCTION: 0x00107940
void CB3CollidingBody::SetFlagAndReset()
{
    SkipUpdate() = true;
    Reset();
}

// FUNCTION: 0x00107e90
// Projects an oriented box onto `axis` and returns the covered interval [*outMin, *outMax].
// The box must be read through the parameter itself, not through a local copy of the pointer, or 0x1084E0 changes.
void ProjectBox(const CMatrix *box, const CVec4 *axis, float *outMin, float *outMax)
{
    CVec4 proj;
    proj.x = axis->Dot(((const CBoxView *)box)->m_axis[0]);
    proj.y = axis->Dot(((const CBoxView *)box)->m_axis[1]);
    proj.z = axis->Dot(((const CBoxView *)box)->m_axis[2]);
    proj = AbsOf(proj) * ((const CBoxView *)box)->m_half;
    float radius = proj.z + proj.y + proj.x;
    float centre = ((const CBoxView *)box)->m_centre.Dot(*axis);
    *outMin = centre - radius;
    *outMax = centre + radius;
}

// FUNCTION: 0x00107fd0
// Whether `axis` separates the two boxes; if not, *overlap gets how far they overlap along it.
bool IsSeparatingAxis(const CVec4 *axis, const CMatrix *a, const CMatrix *b, float *overlap)
{
    float a0, b1, b0, a1;
    ProjectBox(a, axis, &a0, &a1);
    ProjectBox(b, axis, &b0, &b1);
    if (a0 > b1 || b0 > a1)
        return true;
    *overlap = MinF(a1, b1) - MaxF(a0, b0);
    return false;
}

// An oriented box as 0x108080 reads it: the three local axes at +0x20, the centre at +0x50 and
// the half extents at +0x60.
struct COrientedBox
{
    char  pad00[0x20];
    CVec4 m_axis[3];                    // +0x20
    CVec4 m_centre;                     // +0x50
    float m_extent[3];                  // +0x60
};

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
        corner.v = _mm_add_ps(corner.v, (axis0 * box->m_extent[0]).v);
    else if (proj0 > krFaceEpsilon)
        corner.v = _mm_sub_ps(corner.v, (axis0 * box->m_extent[0]).v);
    if (proj1 < -krFaceEpsilon)
        corner.v = _mm_add_ps(corner.v, (axis1 * box->m_extent[1]).v);
    else if (proj1 > krFaceEpsilon)
        corner.v = _mm_sub_ps(corner.v, (axis1 * box->m_extent[1]).v);
    if (proj2 < -krFaceEpsilon)
        corner.v = _mm_add_ps(corner.v, (axis2 * box->m_extent[2]).v);
    else if (proj2 > krFaceEpsilon)
        corner.v = _mm_sub_ps(corner.v, (axis2 * box->m_extent[2]).v);
    return corner;
}

// The constant -0.001f. 0x108240 must read it from here, not as a number.
extern const float g_k3B1A54[];         // 0x003B1A54  -0.001f
#define kMinusThousandth g_k3B1A54[0]

// FUNCTION: 0x00108240
// Moves the box centre to the face/edge side of the box that point `in` lies on, per axis
// (written to `res`), and fills `out6` with the (min, max) offsets of each axis' limit.
CVec4 *SnapToBoxFace(const CBoxLimits *box, float *out6, CVec4 *res, const CVec4 *in)
{
    CONV_STACK(res);
    const __m128 axisX = box->m_frame.row[0].v;
    const __m128 axisY = box->m_frame.row[1].v;
    const __m128 axisZ = box->m_frame.row[2].v;
    CVec4 pos;
    pos = box->m_frame.row[3];
    float dotX = in->Dot(box->m_frame.row[0]);
    float dotY = in->Dot(box->m_frame.row[1]);
    const float minusTwo = -2.0f;
    float dotZ = in->Dot(box->m_frame.row[2]);
    const float lowEdge = kMinusThousandth;
    if (dotX < lowEdge) {
        pos += CVec4(axisX) * box->m_limit[0];
        out6[0] = box->m_limit[0] * minusTwo;
        out6[1] = 0.0f;
    } else {
        if (dotX > krFaceEpsilon) {
            pos -= CVec4(axisX) * box->m_limit[0];
            out6[0] = 0.0f;
            out6[1] = box->m_limit[0] * 2.0f;
        } else {
            out6[0] = 0.0f - box->m_limit[0];
            out6[1] = box->m_limit[0];
        }
    }
    if (dotY < lowEdge) {
        pos += CVec4(axisY) * box->m_limit[1];
        out6[2] = box->m_limit[1] * minusTwo;
        out6[3] = 0.0f;
    } else {
        if (dotY > krFaceEpsilon) {
            pos -= CVec4(axisY) * box->m_limit[1];
            out6[2] = 0.0f;
            out6[3] = box->m_limit[1] * 2.0f;
        } else {
            out6[2] = 0.0f - box->m_limit[1];
            out6[3] = box->m_limit[1];
        }
    }
    if (dotZ < lowEdge) {
        pos += CVec4(axisZ) * box->m_limit[2];
        out6[4] = box->m_limit[2] * minusTwo;
        out6[5] = 0.0f;
    } else {
        if (dotZ > krFaceEpsilon) {
            pos -= CVec4(axisZ) * box->m_limit[2];
            out6[4] = 0.0f;
            out6[5] = box->m_limit[2] * 2.0f;
        } else {
            out6[4] = 0.0f - box->m_limit[2];
            out6[5] = box->m_limit[2];
        }
    }
    memcpy(res, &pos, sizeof(CVec4));
    return res;
}

// An oriented box as 0x1084E0 builds it: the two corner vectors it came from, then what COrientedBox and CBoxLimits
// name (axes +0x20, centre +0x50, half extents +0x60).
struct CSatBox
{
    CVec4 corner[2];                    // +0x00 (max, min)
    CVec4 axis[3];                      // +0x20
    CVec4 centre;                       // +0x50
    CVec4 extent;                       // +0x60
};
// 0x0040A5B0: the unit axes box C takes are kXAxis, kYAxis and kZAxis of core/consts/worldaxes.h.

static __forceinline __m128 ScaleRow(__m128 v, float s) { return _mm_mul_ps(v, _mm_load1_ps(&s)); }

// FUNCTION: 0x001084e0 ?BoxVsBox@@
// Separating-axis test of box B (corners b, placed by matrix a) against box C (corners c, identity axes): the
// three face axes of each (in the order 0, 2, 1) and the nine edge cross products (0x107FD0 per axis, any gap
// returns false). With pt given, the axis of least overlap (per unit length) is the contact normal, pointing
// from C to B; the contact point is C's deepest corner (a B face), B's deepest corner (a C face) or the closest
// point of the two edges, and *s1 gets the overlap. The 15 tests must be written out, and the x product of B's centre
// must go through ScaleRow.
bool BoxVsBox(const void *b, int c, const CMatrix *a, const void *s1, CVec4 *pt, CVec4 *dir)
{
    CVec4 p;                            // the middle of box B, then the contact point (must be one variable)
    CVec4 n;                            // the contact normal
    CVec4 m;                            // the edge plane's normal in the edge arm
    CSatBox boxC, boxB;
    CVec4 axes[15];
    float overlap[15];
    const CVec4 *bb = (const CVec4 *)b;
    const CVec4 *cc = (const CVec4 *)c;
    p = Vec4Add(bb[1], bb[0]) * 0.5f;
    CVec4 alongZ = a->row[2] * p.z;
    CVec4 alongY = a->row[1] * p.y;
    boxB.centre.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(a->row[3].v, ScaleRow(a->row[0].v, p.x)), alongY.v), alongZ.v);
    boxB.corner[0] = bb[0];
    boxB.corner[1] = bb[1];
    boxB.extent = Vec4Sub(bb[0], bb[1]) * 0.5f;
    boxB.axis[0] = a->row[0];
    boxB.axis[1] = a->row[1];
    boxB.axis[2] = a->row[2];
    boxC.centre = Vec4Add(cc[1], cc[0]) * 0.5f;
    boxC.axis[0] = *(const CVec4 *)&kXAxis;
    boxC.axis[1] = *(const CVec4 *)&kYAxis;
    boxC.axis[2] = *(const CVec4 *)&kZAxis;
    boxC.corner[0] = cc[0];
    boxC.corner[1] = cc[1];
    boxC.extent = Vec4Sub(cc[0], cc[1]) * 0.5f;
#define SAT_TEST(k) \
    if (IsSeparatingAxis(&axes[k], (const CMatrix *)&boxB, (const CMatrix *)&boxC, &overlap[k])) return false
#define SAT_CROSS(k, i, j) axes[k] = Vec4Cross(boxB.axis[i], boxC.axis[j]); SAT_TEST(k)
    axes[0] = boxB.axis[0]; SAT_TEST(0);
    axes[1] = boxB.axis[2]; SAT_TEST(1);
    axes[2] = boxB.axis[1]; SAT_TEST(2);
    axes[3] = boxC.axis[0]; SAT_TEST(3);
    axes[4] = boxC.axis[2]; SAT_TEST(4);
    axes[5] = boxC.axis[1]; SAT_TEST(5);
    SAT_CROSS(6, 0, 0); SAT_CROSS(7, 0, 2); SAT_CROSS(8, 0, 1);
    SAT_CROSS(9, 2, 0); SAT_CROSS(10, 2, 2); SAT_CROSS(11, 2, 1);
    SAT_CROSS(12, 1, 0); SAT_CROSS(13, 1, 2); SAT_CROSS(14, 1, 1);
#undef SAT_CROSS
#undef SAT_TEST
    if (!pt)
        return true;
    float best = 3.4028235e+38f;
    int bi = -1;
    for (int i = 0; i < 15; i++) {
        if (IsNearZero(axes[i]))
            continue;
        float len = axes[i].NormaliseLength();
        overlap[i] /= len;
        if (best > overlap[i]) {
            best = overlap[i];
            bi = i;
        }
    }
    if (bi == -1)
        return false;
    CVec4 d;
    d.v = _mm_sub_ps(boxC.centre.v, boxB.centre.v);
    // Each case below must have its own result stores and return.
    n = axes[bi];
    if (d.Dot(n) > 0.0f)
        n *= -1.0f;
    if (bi < 3) {
        p = DeepestCorner((const COrientedBox *)&boxC, &(const CVec4 &)-n);
        {
            float deep = best;          // must be read once for both uses
            p.v = _mm_sub_ps(p.v, _mm_mul_ps(n.v, _mm_load1_ps(&deep)));
            *(float *)s1 = deep;
        }
        *pt = p;
        *dir = n;
        return true;
    }
    if (bi < 6) {
        p = DeepestCorner((const COrientedBox *)&boxB, &n);
        {
            float deep = best;
            p.v = _mm_add_ps(p.v, _mm_mul_ps(n.v, _mm_load1_ps(&deep)));
            *(float *)s1 = deep;
        }
        *pt = p;
        *dir = n;
        return true;
    }
    int k = bi - 6;
    int i = s_satAxisOrder[k / 3];
    k -= k / 3 * 3;             // must not be `%`
    int j = s_satAxisOrder[k];
    float lim[6];
    {
        CVec4 res;                      // must be in a block of its own
        p = *SnapToBoxFace((const CBoxLimits *)&boxB, lim, &res, &n);
    }
    CVec4 q;
    q = DeepestCorner((const COrientedBox *)&boxC, &(const CVec4 &)-n);
    m = Vec4Cross(n, boxC.axis[j]);
    float dd = boxB.axis[i].Dot(m);
    if (Abs(dd) < krEdgeEpsilon)
        return false;
    float t = (m.Dot(q) - p.Dot(m)) / dd;
    t = ClampF(t, lim[2 * i], lim[2 * i + 1]);
    p += boxB.axis[i] * t;
    {
        float deep = best;
        p.v = _mm_add_ps(p.v, _mm_mul_ps(n.v, _mm_load1_ps(&deep)));
        *(float *)s1 = deep;
    }
    *pt = p;
    *dir = n;
    return true;
}

// 0x108EF0 must call the box test through this wrapper, and must be compiled with inline_depth(1): then the wrapper
// is expanded, but the transforms and the matrix product stay calls.
static __forceinline bool SatTest(const CMatrix *a, const void *b, int c, const void *s1, CVec4 *pt, CVec4 *dir)
{
    return BoxVsBox(b, c, a, s1, pt, dir);
}
#pragma inline_depth(1)
// The address of a returned temporary.
#define AddrOf(e) (&(const CVec4 &)(e))
// FUNCTION: 0x00108ef0
// The box against box test (0x1084E0) for two bodies: first box B's matrix (m * a, B in C's space) is worked out, and
// the contact point and normal are turned back to the world with p4.
bool BodiesTouch(const void *b, const CMatrix *m, int c, const CMatrix *p4, const CMatrix *a, const void *s1, CVec4 *pt, CVec4 *dir)
{
    // With inline_depth(1) a CMatrix assignment would become a call, so the rows are copied as __m128.
    const CMatrix &t = *m * *a;
    CMatrix prod;
    ((__m128 *)&prod)[0] = ((const __m128 *)&t)[0];
    ((__m128 *)&prod)[1] = ((const __m128 *)&t)[1];
    ((__m128 *)&prod)[2] = ((const __m128 *)&t)[2];
    ((__m128 *)&prod)[3] = ((const __m128 *)&t)[3];
    bool hit = SatTest(&prod, b, c, s1, pt, dir);
    if (pt) {
        *(__m128 *)pt = *(const __m128 *)AddrOf(TransformPoint(*p4, *pt));
    }
    if (dir) {
        *(__m128 *)dir = *(const __m128 *)AddrOf(TransformDirection(*p4, *dir));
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

// What 0x109190 touches of the vehicle: the diagonal tensor at +0x10, the world-space product at +0x40
// and the body matrix pointer at +0x204 (same shape as CInertiaView in traffic/carbody.cpp).
struct CVehicleTensor
{
    char   pad00[0x10];
    CMat3  m_local;                     // +0x10
    CMat3  m_world;                     // +0x40
    char   pad70[0x204 - 0x70];
    CMat3 *m_basis;                     // +0x204
};

// Sets one row of a 3x3 matrix from its components. 0x109190 must set its rows with this.
static __forceinline void SetRow3(CVec4 &row, float x, float y, float z)
{
    row.x = x;
    row.y = y;
    row.z = z;
}

// FUNCTION: 0x00109190
// Sets the body's inverse inertia (a, b, c on the diagonal) and works out its world-space form: R * I * R^T.
void CVehicle::SetInertia(float a, float b, float c)
{
    CVehicleTensor *v = (CVehicleTensor *) this;
    SetRow3(v->m_local.row[0], a, 0.0f, 0.0f);
    SetRow3(v->m_local.row[1], 0.0f, b, 0.0f);
    SetRow3(v->m_local.row[2], 0.0f, 0.0f, c);
    CMat3 r;
    CMat3 rt;
    rt = r = *v->m_basis;
    Mat3Transpose(&rt);
    CMat3 t;
    v->m_world = *Mat3Mul(&t, rt, v->m_local);
    v->m_world = *Mat3Mul(&t, v->m_world, r);
}

// ---- 0x109270: resets the rigid body of a car, a loose part or a crash object ----
// The layout is the first 0x219 bytes shared by CLooseProp (propphysics.cpp), CLooseBodyPart and CCrashObj.
struct CBodyReset
{
    char          pad00[0x10];
    CMat3         m_local;              // +0x10 inertia tensor
    CMat3         m_world;              // +0x40 world-space tensor
    CVec4         m_invMatrixRight, m_invMatrixUp, m_invMatrixAt, m_invMatrixPos;   // +0x70 unit axes X, Y, Z and the origin
    float         m_velocityX, m_velocityY, m_velocityZ, m_speed, m_directionX, m_directionY, m_directionZ;     // +0xB0
    CVec4         m_vectors[7];              // +0xD0
    float         m_contactAxisX, m_contactAxisY, m_contactAxisZ;  // +0x140
    CVec4         m_carContactPoint;                // +0x150
    CVec4         m_contactPoint;                // +0x160 (the 0x60 bytes +0x160..+0x1BF are cleared)
    CVec4         m_contactNormal;                // +0x170
    char          pad180[0x190 - 0x180];
    unsigned short m_contactSurface;               // +0x190
    char          pad192[2];
    float         m_hitStrength;                // +0x194
    int           m_contactKind;                // +0x198
    char          pad19c[0x1c0 - 0x19c];
    float         m_boundCentreX, m_boundCentreY, m_boundCentreZ, m_boundRadius;   // +0x1C0
    CVec4         m_boxMax, m_boxMin;         // +0x1D0
    float         m_mass, m_comHeight, m_restitution, m_1fc;   // +0x1F0
    CContactStore  *m_contacts;                // +0x200
    int           m_matrix, m_hull;         // +0x204
    char          m_hullReady, m_debugSlot, m_atRest, m_20f, m_crashed, m_touchingCar, m_touching, m_pushedBack, m_fixedAxis;
    char          pad215;
    char          m_streamSection, m_streamIndex, m_racerIndex;  // +0x216
};
typedef char CheckOff_BodyReset[offsetof(CBodyReset, m_racerIndex) == 0x218 ? 1 : -1];
typedef char CheckOff_BodyReset2[offsetof(CBodyReset, m_mass) == 0x1f0 && offsetof(CBodyReset, m_contactPoint) == 0x160 ? 1 : -1];

// FUNCTION: 0x00109270
// Puts a rigid body in its start state: no speed, no forces, no contacts, mass 1, not at rest, no racer (-1), and
// empties the shared contact list. m_hullReady and m_hull must be stored through pointers.
bool __stdcall PrepareCollidingBody(CLooseProp *slot)
{
    CBodyReset *s = (CBodyReset *)slot;
    CMat3 r;
    memset(&r, 0, sizeof(CMat3));
    memset(&s->m_local, 0, sizeof(CMat3));
    memset(&s->m_world, 0, sizeof(CMat3));
    CMat3 id;
    id.row[0].x = 1.0f; id.row[0].y = 0.0f; id.row[0].z = 0.0f;
    id.row[1].x = 0.0f; id.row[1].y = 1.0f; id.row[1].z = 0.0f;
    id.row[2].x = 0.0f; id.row[2].y = 0.0f; id.row[2].z = 1.0f;
    r.row[0].x = 1.0f; r.row[0].y = 0.0f; r.row[0].z = 0.0f;
    r.row[1].x = 0.0f; r.row[1].y = 1.0f; r.row[1].z = 0.0f;
    r.row[2].x = 0.0f; r.row[2].y = 0.0f; r.row[2].z = 1.0f;
    CMat3 rt(id);
    CMat3 t;
    Mat3Mul(&t, rt, s->m_local);
    s->m_world = t;
    CMat3 t2;
    Mat3Mul(&t2, s->m_world, r);
    s->m_world = t2;
    s->m_contacts->m_count = 0;
    s->m_invMatrixRight = g_vecX;
    s->m_invMatrixUp = g_vecY;
    s->m_invMatrixAt = g_vecZ;
    s->m_invMatrixPos = g_vecOrigin;
    s->m_velocityX = 0.0f;
    s->m_velocityY = 0.0f;
    s->m_velocityZ = 0.0f;
    s->m_speed = 0.0f;
    s->m_directionX = 0.0f;
    s->m_directionY = 0.0f;
    s->m_directionZ = 1.0f;
    CVec4 zero4(_mm_setzero_ps());
    s->m_vectors[0] = zero4;
    s->m_vectors[1] = zero4;
    s->m_vectors[2] = zero4;
    s->m_vectors[3] = zero4;
    s->m_vectors[4] = zero4;
    s->m_vectors[5] = zero4;
    s->m_vectors[6] = zero4;
    s->m_contactAxisY = 0.0f;
    s->m_contactAxisZ = 0.0f;
    s->m_contactAxisX = 1.0f;
    s->m_matrix = 0;
    memset(&s->m_contactPoint, 0, 0x60);
    s->m_hitStrength = 0.0f;
    s->m_contactPoint = zero4;
    s->m_contactNormal = zero4;
    s->m_contactSurface = 0;
    s->m_contactKind = 0;
    s->m_carContactPoint = zero4;
    char *b20c = &s->m_hullReady;
    *b20c = 0;
    int *p208 = &s->m_hull;
    *p208 = 0;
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
    s->m_20f = 0;
    s->m_crashed = 0;
    s->m_touchingCar = 0;
    s->m_touching = 0;
    s->m_pushedBack = 0;
    s->m_fixedAxis = 0;
    s->m_mass = 1.0f;
    s->m_1fc = -0.75f;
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

// What 0x109560 reads and writes of the vehicle's rigid body (the CVtCar/CCarEntity layout, one struct).
struct CRigidBody
{
    char     pad00[0x10];
    CMat3    m_local;           // +0x10 body-space inverse inertia
    CMat3    m_invInertia;      // +0x40 world-space inverse inertia (R * local * R^T)
    CMatrix  m_invMatrix;              // +0x70 copy of the world matrix
    CVec4    m_vel;             // +0xB0 (w lane = speed)
    CVec4    m_up;              // +0xC0
    CVec4    m_w;               // +0xD0 angular velocity
    CVec4    m_L;               // +0xE0 angular momentum
    CVec4    m_impulse;         // +0xF0
    CVec4    m_angImpulse;      // +0x100
    CVec4    m_force;           // +0x110
    CVec4    m_torque;          // +0x120
    CVec4    m_shift;           // +0x130
    char     pad140[0x194 - 0x140];
    float    m_hitStrength;             // +0x194
    int      m_contactKind;             // +0x198
    char     pad19C[0x1F0 - 0x19C];
    float    m_mass;            // +0x1F0
    float    m_arm;             // +0x1F4 offset of the force point along the up row
    char     pad1F8[0x204 - 0x1F8];
    CMatrix *m_matrix;          // +0x204
    char     pad208[0x20E - 0x208];
    char     m_atRest;             // +0x20E
    char     pad20F;
    char     m_crashed;             // +0x210
    char     m_touchingCar;             // +0x211
    char     m_touching;             // +0x212
    char     m_pushedBack;             // +0x213
    char     pad214;
    char     m_driverKind;             // +0x215
};
__forceinline void CVehicle::IntegrateStep(float dt)
{
    CRigidBody *b = (CRigidBody *)this;
    CVec4 g = g_gravity4;
    CVec4 dtv;
    dtv.x = dt;
    dtv.y = dt;
    dtv.z = dt;
    if (b->m_touchingCar)
        b->m_atRest = 0;
    CVec4 s;
    s.x = kUnity;
    s.y = b->m_mass;
    s.z = kUnity;
    g *= s;
    if (!b->m_crashed && b->m_driverKind != 6) {
        b->m_impulse.v = _mm_add_ps(b->m_impulse.v, g.v);
    } else {
        CMatrix *mat = b->m_matrix;
        __m128 pos = mat->row[3].v;
        __m128 up = mat->row[1].v;
        float arm = b->m_arm;
        CVec4 point;
        point.v = _mm_add_ps(_mm_mul_ps(up, _mm_load1_ps(&arm)), pos);
        ((CCarEntity *)b)->ApplyImpulse(g, point);
    }
    if (b->m_atRest) {
        b->m_w.v = _mm_setzero_ps();
        b->m_L.v = _mm_setzero_ps();
        float *vel0 = &b->m_vel.x;
        vel0[0] = 0.0f;
        vel0[1] = 0.0f;
        vel0[2] = 0.0f;
        vel0[3] = 0.0f;
        b->m_up = b->m_matrix->row[2];
        b->m_impulse.v = _mm_setzero_ps();
        b->m_angImpulse.v = _mm_setzero_ps();
        b->m_force.v = _mm_setzero_ps();
        b->m_torque.v = _mm_setzero_ps();
        b->m_shift.v = _mm_setzero_ps();
        b->m_hitStrength = 0.0f;
        b->m_contactKind = 0;
        b->m_touching = 0;
        b->m_pushedBack = 0;
    }
    b->m_force += CVec4(_mm_mul_ps(b->m_impulse.v, dtv.v));
    CVec4 da;
    da.v = _mm_mul_ps(b->m_angImpulse.v, dtv.v);
    CVec4 zero(_mm_setzero_ps());
    b->m_impulse = zero;
    b->m_torque += da;
    float mass = b->m_mass;
    CVec4 sum;
    sum.v = _mm_add_ps(b->m_vel.v, _mm_div_ps(b->m_force.v, _mm_load1_ps(&mass)));
    b->m_angImpulse = zero;
    b->m_vel.x = sum.x;
    b->m_vel.y = sum.y;
    b->m_vel.z = sum.z;
    CVec4 v;
    v.v = b->m_vel.v;
    b->m_force = zero;
    if (v.y > 120.0f) {
        b->m_vel.x = v.x;
        b->m_vel.y = 120.0f;
        b->m_vel.z = v.z;
    }
    b->m_L += b->m_torque;
    b->m_torque = zero;
    float x = b->m_L.x, y = b->m_L.y, z = b->m_L.z;
    __m128 pz = _mm_mul_ps(b->m_invInertia.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(b->m_invInertia.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(b->m_invInertia.row[0].v, _mm_load1_ps(&x));
    b->m_w = Vec4Add(CVec4(_mm_add_ps(px, py)), CVec4(pz));
    float len2 = b->m_w.Dot(b->m_w);
    if (len2 > 10000.0f) {
        b->m_w.Normalise();
        float k = (kUnity / Sqrt(len2)) * 100.0f;
        b->m_w *= k;
        b->m_L *= 0.95f;
    }
    b->m_matrix->row[3] += CVec4(_mm_mul_ps(b->m_vel.v, dtv.v));
    CMatrix *m = b->m_matrix;
    CVec4 w;
    w.v = _mm_mul_ps(b->m_w.v, dtv.v);
    m->row[2].v = _mm_sub_ps(m->row[2].v, Vec4Cross(m->row[2], w).v);
    m->row[1].v = _mm_sub_ps(m->row[1].v, Vec4Cross(m->row[1], w).v);
    m->row[0].v = _mm_sub_ps(m->row[0].v, Vec4Cross(m->row[0], w).v);
    m->Orthonormalise();
    m->row[3].v = _mm_add_ps(m->row[3].v, b->m_shift.v);
    b->m_shift = zero;
    CMat3 r;
    r = *(const CMat3 *)m;
    CMat3 t;
    // The transpose must be written out here (not Mat3Transposed), or Mat3Transpose (0x108F90) changes.
    CMat3 rt;
    rt.row[0].x = r.row[0].x; rt.row[0].y = r.row[1].x; rt.row[0].z = r.row[2].x;
    rt.row[1].x = r.row[0].y; rt.row[1].y = r.row[1].y; rt.row[1].z = r.row[2].y;
    rt.row[2].x = r.row[0].z; rt.row[2].y = r.row[1].z; rt.row[2].z = r.row[2].z;
    Mat3Mul(&t, CMat3(rt), b->m_local);
    b->m_invInertia = t;
    CMat3 t2;
    Mat3Mul(&t2, b->m_invInertia, r);
    b->m_invInertia = t2;
    b->m_invMatrix = *b->m_matrix;
    NormaliseLook(&b->m_invMatrix);
    CVec4 vel;
    vel.v = b->m_vel.v;
    SetVelocity(vel);
}
// 0x000FF270 is CMatrix::Orthonormalise (core/matrix.h; src/net/networkplayer.cpp).

// FUNCTION: 0x00109560 ?Integrate@CVehicleBaseView@@UAEXM@Z
// One integration step of the rigid body: gravity and the accumulated impulses become force and torque,
// the velocity (its upward part limited to 120 m/s) and the angular velocity move the position and rotate the matrix
// rows, the world inverse inertia R*I*R^T is rebuilt, and the matrix copy and the velocity are set again.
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
    CVehicleBox *v = (CVehicleBox *) this;
    float hx = MaxF(v->m_boxMaxX, 0.0f - v->m_boxMinX);
    float hy = MaxF(v->m_boxMaxY, 0.0f - v->m_boxMinY);
    float hz = MaxF(v->m_boxMaxZ, 0.0f - v->m_boxMinZ);
    float zz = hz * hz, yy = hy * hy;
    CVec4 inv;
    inv.x = 1.0f / ((yy + zz) * v->m_mass * 0.5f);
    float xx = hx * hx;
    inv.y = 1.0f / ((xx + zz) * v->m_mass * 0.5f);
    float iz = 1.0f / ((xx + yy) * v->m_mass * 0.5f);
    SetInertia(inv.x, inv.y, iz);
}

// ==== data this file owns ====
char g_contactLock;                                      // 0x00478A30
// ==== end of data ====
