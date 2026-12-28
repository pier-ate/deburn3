// CCrashObj::Init (0x11A020, matched in src/vehicle/playercarphysics.cpp) for 0x114730's two call sites: the real
// body, so LTCG gives it the game's convention (this=EAX, model=EDI, vec=EBX, prop on the stack, ret 4). Its
// callees as in harness/b3_vehicle_playercarrumble.crashobj.cpp / .standins.cpp.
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

// 0x109270: the real body (entitytable.bind.cpp).
struct CLooseProp;
bool __stdcall PrepareCollidingBody(CLooseProp *s);

// 0xFFC80 (v=EAX, this=ESI): writes the speed and direction, calls sqrt.
void CVehicle::SetVelocity(const CVec4 &v)
{
    float x = v.x;
    g_coclob(1);
    m_speed = x;
    g_coclob(2);
    m_prop = (int)this;
}

// The real Init and what it touches of the object (src/vehicle/playercarphysics.cpp).
struct CPropContacts
{
    int   m_head;                       // +0x00 (-1 = empty)
    char *m_lo;                         // +0x04 start of the data (+0x10)
    char *m_hi;                         // +0x08 end of the data (+0x310)
    char  m_data[0x330 - 12];
};
struct CPropHull
{
    char *m_0;                          // +0x00 (+0x1C)
    char *m_planes;                          // +0x04 (+0x40)
    char *m_verts;                          // +0x08 (+0x100)
    char *m_c;                          // +0x0C (+0x180)
    char *m_10;                         // +0x10 (+0x1A4)
    char  m_data[0x210 - 20];
};
struct CCrashObjView
{
    char         pad000[0x1CC];
    float        m_boundRadius;                 // +0x1CC |vec[0]|
    CVec4        m_boxMax;                 // +0x1D0 vec[0]
    CVec4        m_boxMin;                 // +0x1E0 vec[1]
    float        m_mass;                 // +0x1F0
    float        m_comHeight;                 // +0x1F4
    char         pad1f8[0x200 - 0x1F8];
    CPropContacts *m_contacts;                 // +0x200
    CMatrix     *m_matrix;                 // +0x204 the model matrix
    CPropHull *m_hull;                 // +0x208
    char         pad20c;                // +0x20C (1)
    char         pad20d[0x220 - 0x20D];
    unsigned    *m_prop;                 // +0x220
    float        m_endTime;                 // +0x224
    char         pad228[0x230 - 0x228];
    CPropContacts  m_contactBuffer;                 // +0x230
    char         pad560[0x570 - 0x230 - sizeof(CPropContacts)];
    CPropHull  m_hullStorage;                 // +0x570
};

static __forceinline void CrashMakeBox(CHull *h, const CVec4 *v)
{
    h->MakeBox(*(const CHullVec *)&v[1], *(const CHullVec *)&v[0]);
}

bool CCrashObj::Init(const CMatrix *model, const float *boxVec, unsigned *prop)
{
    CCrashObjView *obj = (CCrashObjView *)this;
    PrepareCollidingBody((CLooseProp *)this);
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
    CPropHull *hullBuf = &obj->m_hullStorage;
    obj->m_hull = hullBuf;
    const CVec4 *box = (const CVec4 *)boxVec;
    obj->m_boxMax = box[0];
    obj->m_boxMin = box[1];
    obj->m_boundRadius = box[0].Length();
    hullBuf->m_planes = (char *)hullBuf + 0x40;
    hullBuf->m_0 = (char *)hullBuf + 0x1C;
    hullBuf->m_verts = (char *)hullBuf + 0x100;
    hullBuf->m_c = (char *)hullBuf + 0x180;
    hullBuf->m_10 = (char *)hullBuf + 0x1A4;
    obj->pad20c = 1;
    CrashMakeBox((CHull *)hullBuf, box);
    obj->m_mass = MaxF((obj->m_boxMax.x - obj->m_boxMin.x) * (obj->m_boxMax.z - obj->m_boxMin.z) * 200.0f, 100.0f);
    ((CVehicle *)this)->SetRealisticMomentsOfInertia();
    obj->m_endTime = g_worldTime + 10.0f;
    CPropContacts *bufA = &obj->m_contactBuffer;
    bufA->m_head = -1;
    obj->m_contacts = bufA;
    CPropContacts *buf = obj->m_contacts;
    buf->m_head = 0;
    buf->m_lo = (char *)buf + 0x10;
    buf->m_hi = (char *)buf + 0x310;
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
