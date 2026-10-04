// Vehicle object C_vt_003B1108 (config/tu_split.csv tu 371, 0x106630-0x10A9D0).
#include <string.h>
#include "core/defs.h"
#include "vehicle/vtcar.h"
#include "vehicle/playercar.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "render/water.h"
#include "core/maths.h"
#include "traffic/carview.h"

extern char g_contactLock;              // 0x00478A30

// FUNCTION: 0x00106ef0
void CVtCar::ResetTarget()
{
    m_2B0 = 0;
    m_2BA = 3;
    m_2B4 = 0.0f;
    m_2BB = 0;
}

// FUNCTION: 0x00109ce0 (NONMATCHING type byte compared as movzx+and eax,0xff + cmp eax, ours cmp al; tried: &0xFF int, switch, unsigned compare)
bool CollectSurfaceCallback(CMeshItem *item, CVtCar *car)
{
    unsigned char t = item->surface->type;
    if (t == 0x22 || t == 0x23 || t == 0x24 || t == 0x20)
        return true;
    return AddContactTri(item, car);
}

// FUNCTION: 0x00109d20 ?CollectSurfaces@CVtCar@@ (NONMATCHING m_matrix kept in EAX with lea esi,[eax+0x30] after the w/xyz stores, store to g_contactLock placed one slot earlier; tried: pos pointer local, matrix local, row[3] direct reads, statement orders)
void CVtCar::CollectSurfaces()
{
    m_contacts->count = 0;
    CMatrix *m = m_matrix;
    char stream = m_stream;
    CVec4 p;
    p.w = m_1CC;
    p.x = m->row[3].x;
    p.y = m->row[3].y;
    g_contactLock = 0;
    p.z = m->row[3].z;
    const CVec4 *pos = &m->row[3];
    m_section = WorldSectionAt(&g_worldStreams[stream], pos);
    if (m_section == -1 && m_control != 1 && (void *)g_session == (void *)&g_crashSetup2P) {
        stream = 1 - stream;
        m_stream = stream;
        m_section = WorldSectionAt(&g_worldStreams[stream], pos);
    }
    // WalkB's 2nd and 3rd parameters are (position, callback) in the game (named fn, a in worldstream.h).
    if (m_section >= 0)
        g_worldStreams[m_stream].WalkB(m_section, &p, (void *)CollectSurfaceCallback, this);
}

// FUNCTION: 0x00109e10
void CVtCar::Arm(char value, int)
{
    if (!m_armed) {
        m_armValue = value;
        m_armed = true;
        m_20E = false;
    }
}

// FUNCTION: 0x00109e40 (NONMATCHING prologue/epilogue scheduling of the memset setup and pops; tried: 7 statement orders of the 3 byte stores and memset)
void CVtCar::Reset()
{
    m_20E = false;
    m_armed = false;
    memset(&m_160, 0, 0x60);
    m_armValue = -1;
    m_160 = CVec4(_mm_setzero_ps());
    m_190 = 0;
    m_198 = 0;
    m_170 = CVec4(_mm_setzero_ps());
    m_194 = 0.0f;
    m_150 = CVec4(_mm_setzero_ps());
}

// FUNCTION: 0x0010a440
void SetCarMatrix(const CMatrix *m, CVtCar *car)
{
    *car->m_matrix = *m;
    car->m_70 = *m;
    NormaliseLook(&car->m_70);
}

// FUNCTION: 0x00106630 (NONMATCHING car arrives in ECX not EAX, so scratch regs and the late reload of m_E0 differ; tried: ref vs copy of the row, one-expression, __m128 sub, operator-=, split n*d)
void Func_106630(CPlayerCar *car)
{
    const CVec4 &n = car->m_matrix->row[2];
    float d = n.Dot(car->m_E0);
    car->m_E0 = Vec4Sub(car->m_E0, n * d);
}

// FUNCTION: 0x001066a0
CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CVec4 pos = 3 [m_matrix->row];
    CVec4 out;
    CVec4 tmp0;
    tmp0 = Vec4Cross(m_D0, Vec4Sub(*p, pos));
    out.v = _mm_add_ps(tmp0.v, *(const __m128 *)& m_B0);
    return out;
}

// FUNCTION: 0x0010a8e0
bool AddContactTri(CMeshItem *item, CVtCar *car)
{
    if (!g_contactLock) {
        if (car->m_contacts->count < 0x60) {
            CMatrix *t;
            CVtCar *tmp1 = car;
            int n = tmp1->m_contacts->count;
            const CVec4 *src = (const CVec4 *)item;
            t = &(*tmp1->m_contacts).tris[n];
            CVec4 *c0 = t->row;
            t->row[0] = src[2];
            t->row[1] = src[3];
            t->row[2] = src[4];
            t->row[3] = src[1];
            car->m_contacts->ids[n] = *(short *)((char *)item->surface + 4);
            car->m_contacts->count = n + 1;
            return true;
        }
    }
    g_contactLock = 1;
    return false;
}

// FUNCTION: 0x0010a960
void Func_10A960(CPlayerCar *car)
{
    car->m_D0 = CVec4(_mm_setzero_ps());
    car->m_E0 = CVec4(_mm_setzero_ps());
    car->m_B4 = car->m_B0 = 0.0f;
    CPlayerCar *tmp0 = car;
    car->m_B8 = 0.0f;
    CPlayerCar *tmp1 = tmp0;
    tmp1->m_BC = 0.0f;
    car->m_C0 = car->m_matrix->row[2];
    car->ZeroForces();
}

// FUNCTION: 0x00107fd0 (NONMATCHING frame: the game shares the four projection slots with the MinF/MaxF asm spill slots (frame 0x10, a0/b1/b0/a1 at +0/+4/+8/+C); ours allocates fresh slots for the asm temps (frame 0x20); conventions match; tried: local decl orders, stand-in operand order)
bool Func_107FD0(const CVec4 *axis, const CMatrix *a, const CMatrix *b, float *overlap)
{
    float a0, b1, b0, a1;
    Func_107E90(a, axis, &a0, &a1);
    Func_107E90(b, axis, &b0, &b1);
    if (a0 > b1 || b0 > a1)
        return true;
    *overlap = MinF(a1, b1) - MaxF(a0, b0);
    return false;
}

// FUNCTION: 0x00108f90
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

// Both transforms and the matrix product are called out of line here (the header copies are COMDAT).
#pragma inline_depth(0)
// The returned temporary is read through the address the callee returns in EAX.
#define AddrOf(e) (&(const CVec4 &)(e))
// FUNCTION: 0x00108ef0 (NONMATCHING only the stand-in side differs: body matches the game apart from instruction scheduling of the product copy and the ECX/EDX loads, caused by the 0x1084E0 stand-in keeping `c` (ECX) on the stack; the real callee has not been decompiled; tried: CMatrix operator= vs __m128 rows, AddrOf for the EAX read, 4 stand-in shapes)
bool Func_108EF0(const CMatrix *a, CVec4 *pt, CVec4 *dir, const void *b, const CMatrix *m, int c, const CMatrix *p4, const void *s1)
{
    // CVec4/CMatrix assignment would be out of line under inline_depth(0): copy the rows as __m128.
    const CMatrix &t = *m * *a;
    CMatrix prod;
    ((__m128 *)&prod)[0] = ((const __m128 *)&t)[0];
    ((__m128 *)&prod)[1] = ((const __m128 *)&t)[1];
    ((__m128 *)&prod)[2] = ((const __m128 *)&t)[2];
    ((__m128 *)&prod)[3] = ((const __m128 *)&t)[3];
    bool hit = Func_1084E0(&prod, c, b, s1, pt, dir);
    if (pt) {
        *(__m128 *)pt = *(const __m128 *)AddrOf(TransformPoint(*p4, *pt));
    }
    if (dir) {
        *(__m128 *)dir = *(const __m128 *)AddrOf(TransformDirection(*p4, *dir));
    }
    return hit;
}
#pragma inline_depth()

// What 0x109190 touches of the vehicle: the diagonal tensor at +0x10, the world-space product at +0x40
// and the body matrix pointer at +0x204 (same shape as CInertiaView in traffic/C_vt_003B1188.cpp).
struct CVehicleTensor
{
    char   pad00[0x10];
    CMat3  m_local;                     // +0x10
    CMat3  m_world;                     // +0x40
    char   pad70[0x204 - 0x70];
    CMat3 *m_basis;                     // +0x204
};

// FUNCTION: 0x00109190 (NONMATCHING the b store (+0x24) is scheduled after the c store instead of before the +0x30/+0x34 zeros, the original re-leas the rt address after the Mat3Transpose call (real callee keeps EAX) and shares one Mat3Mul result slot (0x74) for both products; same sibling as 0x121EB0; tried: memory-order stores, zeros-first, b-first, construct order, row reference)
void CVehicle::Func_109190(float a, float b, float c)
{
    CVehicleTensor *v = (CVehicleTensor *)this;
    v->m_local.row[0].x = a;
    v->m_local.row[0].y = 0.0f;
    v->m_local.row[0].z = 0.0f;
    v->m_local.row[1].x = 0.0f;
    v->m_local.row[1].z = 0.0f;
    v->m_local.row[1].y = b;
    v->m_local.row[2].x = 0.0f;
    v->m_local.row[2].y = 0.0f;
    v->m_local.row[2].z = c;
    CMat3 r;
    r = *v->m_basis;
    CMat3 rt;
    rt = r;
    Mat3Transpose(&rt);
    v->m_world = Mat3Mul(v->m_local, rt);
    v->m_world = Mat3Mul(r, v->m_world);
}
