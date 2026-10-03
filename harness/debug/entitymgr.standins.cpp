// Stand-ins for the callees of src/debug/entitymgr.cpp.
#include "debug/entitymgr.h"
#include "app/racetask.h"
#include "cg1/raceclock.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "world/staticworld.h"
#include "world/worldstream.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
extern volatile int g_sink;
int g_frameCount;

// 0x1AE340: mgr on the stack (ret 4), flag in EBX.
void __stdcall EntityMgr_Prepare(CEntityMgr *mgr, int flag)
{
    __asm xor esi, esi
    __asm xor edi, edi
    CONV_STACK(mgr);
    g_fp();
    g_sink = flag;
    g_fp();
    g_sink = flag;
}
// 0x1A99F0: p=EBX
void EntityMgr_InitBuffers(void *p)
{
    __asm xor esi, esi
    __asm xor edi, edi
    g_fp();
    *(volatile int *)p = 0;
    g_fp();
    *((volatile int *)p + 1) = 0;
}
// 0x38D10 / 0x39140
static void *volatile g_e1, *volatile g_e2;
void Render_Begin() { g_e1 = 0; g_fp(); }
void Render_End() { g_e2 = 0; g_fp(); }

void CRaceClock::Update() { g_sink = m_lastFrame; g_fp(); }
typedef void (CRaceClock::*PFN_Update)();
PIN_METHOD(CRaceClock, Update, PFN_Update);
bool CWorldStream::Follow() { g_sink = m_curA; g_fp(); return g_sink != 0; }
// CMeshGroupList::Render (0x19B1B0, this=EDI): the real body; RenderGroup (this on the stack, group=EBX) is a stand-in.
void CMeshRenderer::RenderGroup(CMeshGroup *group)
{
    __asm xor esi, esi
    __asm xor edi, edi
    CONV_STACK_THIS();
    g_fp();
    g_sink = (int)group;
    g_fp();
    g_sink = (int)group;
}
#include "../../src/world/world_005.cpp"
// 0x19D7F0: copy of the matched body in src/world/worldstream.cpp
bool BlockContains(const SBlockBounds *bounds, const CVec4 *pos)
{
    float x = pos->x;
    float z = pos->z;
    CVec4 v;
    v.v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(bounds->x.v, _mm_load1_ps(&x)),
                                _mm_mul_ps(bounds->z.v, _mm_load1_ps(&z))), bounds->offset.v);
    if (v.x < 0.0f || v.y < 0.0f || v.z < 0.0f || v.w < 0.0f)
        return false;
    return true;
}
void CRacer::Retire(int reason) { CONV_STACK(reason); g_sink = (int)this; g_sink = reason; g_fp(); }
bool CRaceObj::IsShowingReplay() { g_sink = (int)this; g_fp(); return g_sink != 0; }
// CgsIDToString, CIdList::IsEnabled/Find: the real bodies
#include "../../src/cg1/valuedb/valuedb_001.cpp"
#include "../../src/assets/assets_007.cpp"
