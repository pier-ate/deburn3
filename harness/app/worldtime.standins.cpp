#include "common/align.h"
// Stand-in callees for src/app/worldtime.cpp, shaped for the originals' conventions.
#include "core/conv.h"
#include "common/pin.h"
#include "app/racetask.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/viewcamera.h"
#include "app/feloader.h"

static void (*volatile g_op)();
static volatile int g_sink;

CGraphicsManager g_graphicsManager;
CViewCamera      g_viewCamera;
CViewCamera     *g_currentView;
void            *g_currentView2;
CEntityMgr       g_entityMgr;
CFeLoader        g_feLoader;
struct CBoostEffectView { int x[4]; };
CBoostEffectView g_boostEffectView;

// 0x17450 CTaskLink::StartRace: this=ECX (copied to ESI), returns AL.
bool CTaskLink::StartRace()
{
    g_op();
    g_sink = reset;
    g_op();
    return g_sink + (int)mode != 0;
}
typedef bool (CTaskLink::*PFN_StartRace)();
PIN_METHOD(CTaskLink, StartRace, PFN_StartRace);

// 0x2F380 CGraphicsManager::SetView: this=EDI, view on the stack, ret 4.
static int g_viewTab[8];
void CGraphicsManager::SetView(int view)
{
    CONV_STACK(view);
    int *p = &g_viewTab[g_sink];
    g_op();
    p[0] = (int)this;
    g_op();
    p[1] = m_shapeParticleVS;
    m_trailVS = (DWORD)p;
}

// 0x3D9E0 CGraphicsManager::RenderWater: this=ESI, pass=EDI (both arrive directly).
void CGraphicsManager::RenderWater(int pass)
{
    g_op();
    if (pass == 0) {
        g_sink = m_trailPS;
        g_op();
    }
    m_screenBlurPS = m_trailVS;
    g_op();
    g_sink = pass + m_screenBlurPS2;
}

// 0x1C8A60 CViewCamera::Update: this=EDI.
static volatile int g_camN;
void CViewCamera::Update()
{
    ALIGN_NEED();
    for (int i = 0; i < g_camN; i++) {
        g_op();
        g_viewTab[i] = (int)m_target;
    }
    m_fov = m_aspect;
}

// 0x179FD0 UpdateBoostEffects: racers=EAX, camera=EBX, view on the stack.
void SetupBoostFx(CRacer *racers, const CBoostView *boostView, CBoostFx *fx)
{
    CViewCamera *camera = (CViewCamera *)boostView;
    CBoostEffectView *view = (CBoostEffectView *)fx;
    CONV_STACK(view);
    ALIGN_NEED();
    g_sink = (int)racers;
    for (int i = 0; i < g_sink; i++)
        for (int j = 0; j < g_sink; j++)
            g_op();
    g_sink = (int)camera->m_target;
    camera->m_fov = 1.0f;
    view->x[0] = 0;
}

// 0x1AE2A0 CEntityMgr::BeginFrame: this=ESI.
static volatile int g_entSink;
void CEntityMgr::BeginFrame()
{
    ALIGN_NEED();
    g_op();
    g_entSink = (int)this;
    g_op();
    g_entSink = *(int *)this;
}

void HudBeginBatch() { g_op(); }
void HudEndBatch() { g_op(); g_sink++; }
void Flush2D() { g_op(); g_2dBatchCount = 0; }
// 0x1C82E0: mode=ESI.
void HudFlush(int mode)
{
    g_op();
    g_sink = mode;
    g_op();
    g_viewTab[mode] = 0;
}
void DrawWorldTime() { g_op(); }
#include <xmmintrin.h>
static __m128 g_vecSink;
// 0x1A1E0: racer=EAX (copied to ESI).
void DrawRaceMessages(CRacer *racer)
{
    g_sink = (int)racer;
    g_op();
    g_sink = (int)racer + 1;
    g_op();
    g_sink = (int)racer + 2;
    __m128 v = _mm_set1_ps((float)g_sink);
    g_op();
    g_vecSink = _mm_add_ps(v, g_vecSink);
    racer = 0;
    for (int i = 0; i < g_sink; i++)
        g_sink += i;
}

// 0x535E0 CHud::Update: this=EBX, dt on the stack (ret 4).
static volatile int g_hudN, g_hudM;
void CHud::Update(float dt)
{
    for (int i = 0; i < g_hudN; i++)
        for (int j = 0; j < g_hudM; j++) {
            g_op();
            g_sink = i + j;
        }
    players[0].fade = dt;
    m_174 = 0;
}
// 0x536C0 CHud::Render: this=EBX.
void CHud::Render()
{
    for (int i = 0; i < g_hudN; i++)
        for (int j = 0; j < g_hudM; j++) {
            g_op();
            g_sink = i + j;
        }
    m_174 = 1;
    players[1].fade = 0.0f;
}

__declspec(naked) RwCamera *RwCameraEndUpdate(RwCamera *camera)
{
    __asm mov eax, [esp + 4]
    __asm ret
}

bool CNetRaceTask::Start() { g_op(); return g_sink != 0; }
int  CNetRaceTask::GetLapCount() { g_op(); return g_sink; }
void CNetRaceTask::Stop() { g_op(); }
