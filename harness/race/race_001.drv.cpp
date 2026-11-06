// Harness driver for src/race/race_001.cpp: call sites shaped like the originals.
extern const float g_k3A7F34 = 10.0f;       // 0x003A7F34 (rdataconst.h)
// esc203: the other .rdata const objects the TU's functions read are in race_001.rdata.nogl.cpp (opaque).
#include "race/flowrecord.h"
#include "camera/C_vt_003A93D0.h"
#include "race/playerflow.h"
#include "game/raceobj.h"
#include "common/pin.h"
#include "common/conv.h"
#include "common/align.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "audio/sound3d.h"
extern float g_raceFrameTime;

CB3Game g_game;                        // 0x004A71A0
CB3Game *volatile g_racePin = &g_game;
CFlowRecord g_flowRecords[2];           // 0x00737710
CFlowCar   *g_flowCars[16];             // 0x00731E90
int         g_numFlowCars;              // 0x00731F9C
float       g_raceFrameTime;            // 0x004D53B0
volatile int g_sink;
void *volatile harness_escape[] = { g_flowRecords, g_flowCars, &g_numFlowCars, &g_raceFrameTime };

bool FlowStepCallback(struct CFlowMsgSrc *src, int msg, struct CFlowMsgArg *arg, float *out);
bool FlowKindCallback(struct CFlowCbObj *obj, bool *out);
PIN_FUNC(FlowStepCallback);
PIN_FUNC(FlowKindCallback);
bool FlowQueryCb(SSphereNode *node, int result, SSphereHit *box, void *ctx);
PIN_FUNC(FlowQueryCb);

void FlowResetWeights(CFlowRecord *rec);
CFlowEntry *FlowFastestEntry(CFlowRecord *rec);
void FlowMoveLeaf(const CVec4 *pos, CSphereTree *tree, SSphereNode *node);
int FlowScanEntries(CFlowRecord *rec, float t0, float dt);
CBreakerState g_breakerState;           // 0x00739C60
void __fastcall FlowProjectCars(int unused, struct CFlowPathV *path, struct CFlowRecordV *rec, float *lo, float *hi);
volatile float g_projLo, g_projHi;
float __stdcall FlowEntryScore(struct CFlowEntryS *e, struct CFlowRecordS *rec);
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
CRaceState g_raceState;
CRacerSlotRec g_slotCars[8];            // 0x0064B380
SFxContact g_fxContacts[8];             // 0x00731FC4
struct SFxContactV { int m_stamp; SFxEnt *e0, *e1; bool active; char pad[0x30 - 0x0D]; };
SFxContactV g_fxContactTable[8];        // 0x00731FC0 (src/race/race_001.cpp's view of the contact table)
int g_fxContactCount;                   // 0x00734FA0
static void (*volatile g_fpd)();
// 0x1BF040 CSphereTree::Init: this=ECX, a leaf that keeps ECX (real body, src/cg1/online/online_010.cpp).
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
int g_pickupState[10];
void *volatile harness_escape2[] = { g_slotCars, g_fxContacts, &g_fxContactCount, &g_raceState };                  // 0x0073A164
static CFlowRecord *volatile g_nRec;
static const CVec4 *volatile g_nV;
static void *volatile g_nB2;
static CFlowNode *volatile g_nB;
static CFlowPartState *volatile g_nPart;
static CCamRig *volatile g_nRig;
static CRigOwner *volatile g_nOwner;
static CFlowSnapshot *volatile g_nSnap;
static volatile bool g_nW, g_nF;
static CFlowPartState *volatile g_updPart;
static CFlowSnapshot *volatile g_bSnap;
static CFlowPartState *volatile g_bPart;
static CFlowLeaf *volatile g_bLeaf;
extern "C" __declspec(dllexport) void HarnessEntry(int which, CPlayerFlow *flow, CFlowRecord *rec, CFlowNode *node, CKeyCtx *ctx)
{
    CFlowPartState *part = (CFlowPartState *)((char *)flow + 0x18);
    switch (which) {
    case 0: part->Start(true); break;
    case 1: g_updPart = part; ALIGN_UNTRUSTED_CALL(g_updPart->Update(g_raceFrameTime)); break;
    case 2: part->Init(flow); break;
    case 3: g_sink = part->Func_166C30(ctx); break;
    case 4: g_sink = part->Func_166D60((char *)ctx + 0x80); break;   // game caller: 0x1662A0 (MVP-only here)
    case 5: rec->ForCars(); break;
    case 6: rec->Clear(); break;
    case 8: FlowResetWeights(rec); break;
    case 9: g_sink = (int)FlowFastestEntry(rec); break;
    case 10: FlowMoveLeaf((const CVec4 *)ctx, rec, (SSphereNode *)node); break;
    case 11: g_sink = FlowScanEntries(rec, g_raceFrameTime, *(float *)ctx); break;
    case 12: g_fsink3 = FlowEntryScore((CFlowEntryS *)node, (CFlowRecordS *)rec); break;
    case 13: ((CFlowEntryShot *)node)->StartShot(part, (CMatrix *)ctx); break;
    case 15: g_sink = rec->Begin((CFlowCar *)node); break;
    case 16: rec->ApplyContacts(); break;
    case 19: rec->Setup(); break;
    case 20: g_nRec = rec; g_nV = (const CVec4 *)ctx; g_nB = node; ALIGN_UNTRUSTED_CALL(g_fsink3 = g_nRec->Func_164C80(g_nV, g_nB)); break;
    case 23: rec->Func_164FB0(g_raceFrameTime); break;
    case 25: g_nPart = part; g_nRig = (CCamRig *)ctx; g_nOwner = (CRigOwner *)node; g_nPart->Func_1655A0(g_nRig, g_nOwner); break;
    case 24: { const CVec4 *v = (const CVec4 *)ctx; float t, dd; FlowSegDist(v, v + 1, v + 2, v + 3, &t, &dd); g_fsink3 = t + dd; break; }
    case 22: g_nPart = part; g_nSnap = (CFlowSnapshot *)ctx; g_nW = which != 0; g_nF = node != 0; ALIGN_UNTRUSTED_CALL(g_fsink3 = g_nPart->Func_166DA0(g_nW, g_nSnap, g_nF)); break;
    case 17: g_bSnap = (CFlowSnapshot *)ctx; g_bPart = part; g_bLeaf = (CFlowLeaf *)node; ALIGN_UNTRUSTED_CALL(g_bSnap->Build(g_bPart, g_bLeaf)); break;
    case 18: g_bSnap = (CFlowSnapshot *)ctx; g_bPart = part; g_bLeaf = (CFlowLeaf *)node; ALIGN_UNTRUSTED_CALL(g_bSnap->Build2(g_bPart, g_bLeaf)); break;
    case 26: { float lo, hi; FlowProjectCars(0, (struct CFlowPathV *)node, (struct CFlowRecordV *)rec, &lo, &hi); g_projLo = lo; g_projHi = hi; break; }
    case 14: g_sink = part->Func_166C90(ctx); break;
    case 7: g_sink = (int)rec->SumWeights(node); g_sink = (int)rec->BestLeaf(node); break;
    }
}
