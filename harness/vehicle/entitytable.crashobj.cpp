// CCrashObj::Init (0x11A020, matched in src/vehicle/playercarphysics.cpp) for 0x114730's two call sites: the real
// body, so LTCG gives it the game's convention (this=EAX, model=EDI, vec=EBX, prop on the stack, ret 4). Its
// callees as in harness/vehicle/playercarphysics.crashobj.cpp / .standins.cpp.
// esc348: CB3CollidingBody is declared `class` before vehiclesim.h's `struct CB3CollidingBody;` so SetCarMatrix's mangled name
// matches the driver's definition (`struct` left it unresolved: /FORCE gave Init a stack-arg call at
// 0x10000000 and moved its vec from EBX to the stack, which cost 0x114730 its slot=ESI).
class CB3CollidingBody;
#include "core/inobject.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "core/maths.h"
#include "core/random.h"
#include "vehicle/entitycontacts.h"
#include "vehicle/vehiclesim.h"
class CB3CollidingBody;
void SetCarMatrix(CB3CollidingBody *car, const CMatrix *m);   // 0x10A440 (stand-in in entitytable.drv.cpp)
#include "../../src/assets/hull.cpp"            // CHull::MakeBox 0x156510 (matching) as the real callee

#define g_crashActionDirector IN_OBJECT(g_world, 0x3c2e8, char (*)[])  // 0x0064ACE8 (entitytable.drv.cpp)
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20 (entitytable.p525.cpp)
extern float g_breakerRandScale;        // 0x0054F46C (entitytable.p525.cpp)

static int g_co;
static int CoSink(int x) { return g_co += x; }
static int (*volatile g_coclob)(int) = CoSink;
static void (*volatile g_cofp)();

// 0xFFC80 (v=EAX, this=ESI): writes the speed and direction, calls sqrt.
void CVehicle::SetVelocity(const CVec4 &v)
{
    float x = v.x;
    g_coclob(1);
    m_speed = x;
    g_coclob(2);
    m_contactKind = (int)this;
}

// The real Init (src/vehicle/propphysics.cpp).

static __forceinline void CrashMakeBox(CHull *h, const CVec4 *v)
{
    h->MakeBox(*(const CHullVec *)&v[1], *(const CHullVec *)&v[0]);
}

bool CCrashObj::Init(const CMatrix *model, const float *boxVec, unsigned *prop)
{
    CCrashObj *obj = this;
    PrepareCollidingBody(this);
    CMatrix savedMatrix;
    savedMatrix.row[0] = model->row[0];
    savedMatrix.row[1] = model->row[1];
    savedMatrix.row[2] = model->row[2];
    savedMatrix.row[3] = model->row[3];
    obj->m_prop = prop;
    obj->m_matrix = (CMatrix *)model;
    SetCarMatrix((CB3CollidingBody *)this, model);
    ((CMatrix *)model)->row[0].w = savedMatrix.row[0].w;
    ((CMatrix *)model)->row[1].w = savedMatrix.row[1].w;
    ((CMatrix *)model)->row[2].w = savedMatrix.row[2].w;
    ((CMatrix *)model)->row[3].w = savedMatrix.row[3].w;
    CBoxHull *hullBuf = &obj->m_hullStorage;
    obj->m_hull = (CHull *)hullBuf;
    const CVec4 *box = (const CVec4 *)boxVec;
    obj->m_boxMax = box[0];
    obj->m_boxMin = box[1];
    obj->m_boundRadius = box[0].Length();
    hullBuf->m_planes = hullBuf->m_planeStore;
    hullBuf->m_tris = hullBuf->m_triStore;
    hullBuf->m_verts = hullBuf->m_vertStore;
    hullBuf->m_edges = hullBuf->m_edgeStore;
    hullBuf->m_weights = hullBuf->m_weightStore;
    obj->m_hullKind = 1;
    CrashMakeBox((CHull *)hullBuf, box);
    obj->m_mass = MaxF((obj->m_boxMax.x - obj->m_boxMin.x) * (obj->m_boxMax.z - obj->m_boxMin.z) * 200.0f, 100.0f);
    ((CVehicle *)this)->SetRealisticMomentsOfInertia();
    obj->m_endTime = g_worldTime + 10.0f;
    CPropContacts *bufA = &obj->m_contactBuffer;
    bufA->m_count = -1;
    obj->m_contacts = (CContactList *)bufA;
    CPropContacts *buf = (CPropContacts *)obj->m_contacts;
    buf->m_count = 0;
    buf->m_triList = buf->m_tris[0];
    buf->m_idList = buf->m_ids;
    CRandom &rng = *(CRandom *)g_crashActionDirector;
    CVec4 vel;
    vel.x = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.x -= 0.5f;
    vel.y = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.y *= 0.5f;
    vel.z = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.z -= 0.5f;
    float speed = ((float)(unsigned)rng.Int() * g_breakerRandScale + 1.0f) * 5.0f;
    vel *= speed;
    ((CVehicle *)this)->SetVelocity(vel);
    float top = obj->m_boxMax.y;
    obj->m_comHeight = top - (top - obj->m_boxMin.y) * 0.5f;
    return true;
}
