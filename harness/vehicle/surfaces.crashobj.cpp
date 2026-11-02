// CCrashObj::Init (0x11A020, matched in src/vehicle/playercarrumble.cpp) for 0x114730's two call sites: the real
// body, so LTCG gives it the game's convention (this=EAX, model=EDI, vec=EBX, cue on the stack, ret 4). Its
// callees as in harness/b3_vehicle_playercarrumble.crashobj.cpp / .standins.cpp.
// esc348: CVtCar is declared `class` before vehiclesim.h's `struct CVtCar;` so SetCarMatrix's mangled name
// matches the driver's definition (`struct` left it unresolved: /FORCE gave Init a stack-arg call at
// 0x10000000 and moved its vec from EBX to the stack, which cost 0x114730 its slot=ESI).
class CVtCar;
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "core/maths.h"
#include "core/random.h"
#include "vehicle/surfaces.h"
#include "vehicle/vehiclesim.h"
class CVtCar;
void SetCarMatrix(CVtCar *car, const CMatrix *m);   // 0x10A440 (stand-in in surfaces.drv.cpp)
#include "../../src/assets/assets_002.cpp"      // CHull::MakeBox 0x156510 (matching) as the real callee

extern char g_64ACE8[];                 // 0x0064ACE8 (surfaces.drv.cpp)
extern float g_worldTime;               // 0x0060EA20 (surfaces.p525.cpp)
extern float g_breakerRandScale;        // 0x0054F46C (surfaces.p525.cpp)
CHullVec g_axisNegY;                    // 0x00413110 (needed by MakeBox)

static int g_co;
static int CoSink(int x) { return g_co += x; }
static int (*volatile g_coclob)(int) = CoSink;
static void (*volatile g_cofp)();

// 0x109270: this on the stack, ret 4 (__stdcall free function; C_vt_003B1108.cpp).
struct CRumbleSlot;
bool __stdcall Func_109270(CRumbleSlot *s)
{
    CONV_STACK(s);
    g_cofp();
    return true;
}

// 0xFFC80 (v=EAX, this=ESI): writes the speed and direction, calls sqrt.
void CVehicle::SetVelocity(const CVec4 &v)
{
    float x = v.x;
    g_coclob(1);
    m_speed = x;
    g_coclob(2);
    m_220 = (int)this;
}

// The real Init and what it touches of the object (src/vehicle/playercarrumble.cpp).
struct CRumbleBufA
{
    int   m_head;                       // +0x00 (-1 = empty)
    char *m_lo;                         // +0x04 start of the data (+0x10)
    char *m_hi;                         // +0x08 end of the data (+0x310)
    char  m_data[0x330 - 12];
};
struct CRumbleBufB
{
    char *m_0;                          // +0x00 (+0x1C)
    char *m_4;                          // +0x04 (+0x40)
    char *m_8;                          // +0x08 (+0x100)
    char *m_c;                          // +0x0C (+0x180)
    char *m_10;                         // +0x10 (+0x1A4)
    char  m_data[0x210 - 20];
};
struct CCrashObjView
{
    char         pad000[0x1CC];
    float        m_1cc;                 // +0x1CC |vec[0]|
    CVec4        m_1d0;                 // +0x1D0 vec[0]
    CVec4        m_1e0;                 // +0x1E0 vec[1]
    float        m_1f0;                 // +0x1F0
    float        m_1f4;                 // +0x1F4
    char         pad1f8[0x200 - 0x1F8];
    CRumbleBufA *m_200;                 // +0x200
    CMatrix     *m_204;                 // +0x204 the model matrix
    CRumbleBufB *m_208;                 // +0x208
    char         pad20c;                // +0x20C (1)
    char         pad20d[0x220 - 0x20D];
    unsigned    *m_220;                 // +0x220
    float        m_224;                 // +0x224
    char         pad228[0x230 - 0x228];
    CRumbleBufA  m_230;                 // +0x230
    char         pad560[0x570 - 0x230 - sizeof(CRumbleBufA)];
    CRumbleBufB  m_570;                 // +0x570
};

static __forceinline void CrashMakeBox(CHull *h, const CVec4 *v)
{
    h->MakeBox(*(const CHullVec *)&v[1], *(const CHullVec *)&v[0]);
}

bool CCrashObj::Init(const CMatrix *model, const float *boxVec, unsigned *cue)
{
    CCrashObjView *obj = (CCrashObjView *)this;
    Func_109270((CRumbleSlot *)this);
    CMatrix savedMatrix;
    savedMatrix.row[0] = model->row[0];
    savedMatrix.row[1] = model->row[1];
    savedMatrix.row[2] = model->row[2];
    savedMatrix.row[3] = model->row[3];
    obj->m_220 = cue;
    obj->m_204 = (CMatrix *)model;
    SetCarMatrix((CVtCar *)this, model);
    ((CMatrix *)model)->row[0].w = savedMatrix.row[0].w;
    ((CMatrix *)model)->row[1].w = savedMatrix.row[1].w;
    ((CMatrix *)model)->row[2].w = savedMatrix.row[2].w;
    ((CMatrix *)model)->row[3].w = savedMatrix.row[3].w;
    CRumbleBufB *hullBuf = &obj->m_570;
    obj->m_208 = hullBuf;
    const CVec4 *box = (const CVec4 *)boxVec;
    obj->m_1d0 = box[0];
    obj->m_1e0 = box[1];
    obj->m_1cc = box[0].Length();
    hullBuf->m_4 = (char *)hullBuf + 0x40;
    hullBuf->m_0 = (char *)hullBuf + 0x1C;
    hullBuf->m_8 = (char *)hullBuf + 0x100;
    hullBuf->m_c = (char *)hullBuf + 0x180;
    hullBuf->m_10 = (char *)hullBuf + 0x1A4;
    obj->pad20c = 1;
    CrashMakeBox((CHull *)hullBuf, box);
    obj->m_1f0 = MaxF((obj->m_1d0.x - obj->m_1e0.x) * (obj->m_1d0.z - obj->m_1e0.z) * 200.0f, 100.0f);
    ((CVehicle *)this)->Func_109BB0();
    obj->m_224 = g_worldTime + 10.0f;
    CRumbleBufA *bufA = &obj->m_230;
    bufA->m_head = -1;
    obj->m_200 = bufA;
    CRumbleBufA *buf = obj->m_200;
    buf->m_head = 0;
    buf->m_lo = (char *)buf + 0x10;
    buf->m_hi = (char *)buf + 0x310;
    CRandom &rng = *(CRandom *)g_64ACE8;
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
    float top = obj->m_1d0.y;
    obj->m_1f4 = top - (top - obj->m_1e0.y) * 0.5f;
    return true;
}
