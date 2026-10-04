// Vehicle object C_vt_003B1108 (config/tu_split.csv tu 371, 0x106630-0x10A9D0).
#include <string.h>
#include "core/defs.h"
#include "vehicle/vtcar.h"
#include "vehicle/playercar.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "render/water.h"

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

// FUNCTION: 0x001066a0 (NONMATCHING m_B0 vector loaded last (xmm1) instead of first (xmm2), cross-product register naming; tried: early __m128/CVec4 base load, one-expression)
CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CVec4 pos = m_matrix->row[3];
    CVec4 r = Vec4Sub(*p, pos);
    CVec4 c = Vec4Cross(m_D0, r);
    CVec4 out;
    out.v = _mm_add_ps(c.v, *(const __m128 *)&m_B0);
    return out;
}

// FUNCTION: 0x0010a8e0 (NONMATCHING list pointer/count held in regs differently (car lands in EDI/ESI swapped, count read once); original compares [list] in memory then reloads count; tried: cached count, nested ifs, local list, re-read)
bool AddContactTri(CMeshItem *item, CVtCar *car)
{
    if (!g_contactLock) {
        if (car->m_contacts->count < 0x60) {
            CContactList *list = car->m_contacts;
            int n = list->count;
            const CVec4 *src = (const CVec4 *)item;
            CMatrix *t = &list->tris[n];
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

// FUNCTION: 0x0010a960 (NONMATCHING m_matrix load hoisted above the movss stores of m_B0..m_BC (5 lines); tried: pointer local, volatile, B stores first, float zero local, CVec4 B store)
void Func_10A960(CPlayerCar *car)
{
    car->m_D0 = CVec4(_mm_setzero_ps());
    car->m_E0 = CVec4(_mm_setzero_ps());
    car->m_B0 = 0.0f;
    car->m_B4 = 0.0f;
    car->m_B8 = 0.0f;
    car->m_BC = 0.0f;
    car->m_C0 = car->m_matrix->row[2];
    car->ZeroForces();
}
