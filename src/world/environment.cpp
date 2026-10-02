// Track environment (config/tu_split.csv tu 483, 0x188750-0x189D50, .CRT$XCU segment 464; header
// blocks H1 H2 H3 H5 H4). A set of small classes: the lighting/flash effects and CEnvironment.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "world/environment.h"

// 0x001C8E20 (this=ECX, plain thiscall): registers/loads the resource at p.
struct CResource
{
    void Prepare();
};

// 0x00032DC0 (eax = position, edi = colour, stack: size, id): spawns a lens flare.
void SpawnFlare(const CVec4 *pos, const CVec4 *colour, float size, int id);

// FUNCTION: 0x00188880
void CEnvironment::FixupPointers()
{
    if (m_98 != 0) {
        m_98 = m_98 + (int)this;
        ((CResource *)m_98)->Prepare();
    }
    if (m_9C != 0) {
        m_9C = m_9C + (int)this;
        ((CResource *)m_9C)->Prepare();
    }
    if (m_A0 != 0) {
        m_A0 = m_A0 + (int)this;
        ((CResource *)m_A0)->Prepare();
    }
    if (m_A4 != 0) {
        m_A4 = m_A4 + (int)this;
        ((CResource *)m_A4)->Prepare();
    }
}

// FUNCTION: 0x00189150 (NONMATCHING colour copy: original copies x,y,z with integer moves and w later; mine uses one movaps; tried: field copies, init vs assign, union .v, order of locals)
void CEnvironment::SpawnSunFlare()
{
    if (m_14C && m_13C) {
        const CEnvEntry *e = &m_entries[m_130];
        CVec4 colour;
        CVec4 pos;
        pos.x = m_sunDir[0];
        pos.y = m_sunDir[1];
        pos.z = m_sunDir[2];
        pos.w = e->m_30;
        colour = e->m_color;
        SpawnFlare(&pos, &colour, 12.0f, m_90);
    }
}
