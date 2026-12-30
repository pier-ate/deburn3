// Harness driver for src/race/crashcamera.cpp: call sites shaped like the originals.
extern const float g_k3A7F34 = 10.0f;       // 0x003A7F34 (rdataconst.h)
// esc203: the other .rdata const objects the TU's functions read are in crashcamera.rdata.nogl.cpp (opaque).
#include "core/inobject.h"
#include "race/flowrecord.h"
#include "camera/camerarig.h"
#include "race/playerflow.h"
#include "game/b3game.h"
#include "common/pin.h"
#include "common/conv.h"
#include "common/align.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0

CB3Game g_game;                        // 0x004A71A0
CB3Game *volatile g_racePin = &g_game;
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0
volatile int g_sink;
void *volatile harness_escape[] = { g_flowRecords, g_crashedTraffic, &g_numCrashedTraffic, &g_raceFrameTime };

bool FlowStepCallback(struct CFlowMsgSrc *src, int msg, struct CFlowMsgArg *arg, float *out);
bool FlowKindCallback(struct CFlowCbObj *obj, bool *out);
PIN_FUNC(FlowStepCallback);
PIN_FUNC(FlowKindCallback);
bool FlowQueryCb(SSphereNode *node, int result, SSphereHit *box, void *ctx);
PIN_FUNC(FlowQueryCb);

void FlowResetWeights(CB3CrashAnalyser *rec);
CB3ChildBody *FlowFastestEntry(CB3CrashAnalyser *rec);
void FlowMoveLeaf(const CVec4 *pos, CSphereTree *tree, SSphereNode *node);
int FlowScanEntries(CB3CrashAnalyser *rec, float t0, float dt);
void __fastcall FlowProjectCars(int unused, struct CFlowPathV *path, struct CFlowRecordV *rec, float *lo, float *hi);
volatile float g_projLo, g_projHi;
float __stdcall FlowEntryScore(CB3ChildBody *e, CB3CrashAnalyser *rec);
// 0x194380 LapDistance stand-in: this=ECX preserved, result XMM0 (busy ECX at entry pins this=ECX).
volatile float g_lapScale;
volatile int g_lapSink;
// esc203: the game body uses XMM0-XMM3 (FlowEntryScore 0x164200 keeps its score in XMM4 and the first
// lap progress in XMM5 across the calls); XmmBusy4 gives callers that clobber set.
#include "common/xmmparam.h"
float CRaceProgress::LapDistance()
{
    g_lapSink <<= (int)this;
    XmmBusy4();
    return g_lapScale;
}
static void (*volatile g_fpd)();
// 0x1BF040 CSphereTree::Init: this=ECX, a leaf that keeps ECX (real body, src/cg1/math/spheretree.cpp).
bool CSphereTree::Init()
{
    m_pending.m_next = &m_pending;
    m_pending.m_prev = &m_pending;
    m_dirty.m_next = &m_dirty;
    m_dirty.m_prev = &m_dirty;
    m_roots.m_next = &m_roots;
    m_roots.m_prev = &m_roots;
    m_free.m_next = &m_free;
    m_free.m_prev = &m_free;
    m_numFree = m_numNodes;
    for (int i = 0; i < m_numNodes; i++) {
        SSphereNode *node = &m_nodes[i];
        node->m_numChildren = 0;
        node->m_parent = NULL;
        node->m_children.m_next = &node->m_children;
        node->m_children.m_prev = &node->m_children;
        node->m_link.m_next = m_free.m_next;
        node->m_link.m_prev = &m_free;
        m_free.m_next->m_prev = &node->m_link;
        m_free.m_next = &node->m_link;
    }
    return true;
}
volatile float g_fsink3;
void *volatile harness_escape2[] = { g_slotCars, g_fxContacts, &g_fxContactCount, &g_raceState };                  // 0x0073A164
static CB3CrashAnalyser *volatile g_nRec;
static const CVec4 *volatile g_nV;
static void *volatile g_nB2;
static CFlowNode *volatile g_nB;
static CB3CrashCameraDirector *volatile g_nPart;
static CCamRig *volatile g_nRig;
static CRigOwner *volatile g_nOwner;
static CB3ClusterRig *volatile g_nSnap;
static volatile bool g_nW, g_nF;
static CB3CrashCameraDirector *volatile g_updPart;
static CB3ClusterRig *volatile g_bSnap;
static CB3CrashCameraDirector *volatile g_bPart;
static CFlowLeaf *volatile g_bLeaf;
extern "C" __declspec(dllexport) void HarnessEntry(int which, CB3PlayerCameraManager *flow, CB3CrashAnalyser *rec, CFlowNode *node, CWorldPos *ctx)
{
    CB3CrashCameraDirector *part = (CB3CrashCameraDirector *)((char *)flow + 0x18);
    switch (which) {
    case 0: part->Start(true); break;
    case 1: g_updPart = part; ALIGN_UNTRUSTED_CALL(g_updPart->Update(g_raceFrameTime)); break;
    case 2: part->Init(flow); break;
    case 3: g_sink = part->IsPlaceOnRoad(ctx); break;
    case 4: g_sink = part->IsPointInsideVehicle((char *)ctx + 0x80); break;   // game caller: 0x1662A0 (MVP-only here)
    case 5: rec->ForCars(); break;
    case 6: rec->Clear(); break;
    case 8: FlowResetWeights(rec); break;
    case 9: g_sink = (int)FlowFastestEntry(rec); break;
    case 10: FlowMoveLeaf((const CVec4 *)ctx, rec, (SSphereNode *)node); break;
    case 11: g_sink = FlowScanEntries(rec, g_raceFrameTime, *(float *)ctx); break;
    case 12: g_fsink3 = FlowEntryScore((CB3ChildBody *)node, rec); break;
    case 13: FlowStartShot(part, (CMatrix *)ctx, (CB3ChildBody *)node); break;
    case 15: g_sink = rec->Begin((CCarEntity *)node); break;
    case 16: rec->ApplyContacts(); break;
    case 19: rec->Setup(); break;
    case 20: g_nRec = rec; g_nV = (const CVec4 *)ctx; g_nB = node; ALIGN_UNTRUSTED_CALL(g_fsink3 = g_nRec->GetFrustumInterest(g_nV, g_nB)); break;
    case 23: rec->UpdateAnalysis(g_raceFrameTime); break;
    case 25: g_nPart = part; g_nRig = (CCamRig *)ctx; g_nOwner = (CRigOwner *)node; g_nPart->GetRigImpact(g_nRig, g_nOwner); break;
    case 24: { const CVec4 *v = (const CVec4 *)ctx; float t, dd; FlowSegDist(&t, &dd, v, v + 2, v + 1, v + 3); g_fsink3 = t + dd; break; }
    case 22: g_nPart = part; g_nSnap = (CB3ClusterRig *)ctx; g_nW = which != 0; g_nF = node != 0; ALIGN_UNTRUSTED_CALL(g_fsink3 = g_nPart->ShotWeight(g_nW, g_nSnap, g_nF)); break;
    case 17: g_bSnap = (CB3ClusterRig *)ctx; g_bPart = part; g_bLeaf = (CFlowLeaf *)node; ALIGN_UNTRUSTED_CALL(g_bSnap->BuildStill(g_bPart, g_bLeaf)); break;
    case 18: g_bSnap = (CB3ClusterRig *)ctx; g_bPart = part; g_bLeaf = (CFlowLeaf *)node; ALIGN_UNTRUSTED_CALL(g_bSnap->BuildFollowing(g_bPart, g_bLeaf)); break;
    case 26: { float lo, hi; FlowProjectCars(0, (struct CFlowPathV *)node, (struct CFlowRecordV *)rec, &lo, &hi); g_projLo = lo; g_projHi = hi; break; }
    case 14: g_sink = part->IsAboveGround(ctx); break;
    case 7: g_sink = (int)rec->SumWeights(node); g_sink = (int)rec->BestLeaf(node); break;
    }
}
