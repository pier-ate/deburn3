// Harness driver for src/race/race_001.cpp: call sites shaped like the originals.
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/raceobj.h"
#include "common/pin.h"
#include "common/conv.h"
#include "common/align.h"
extern float g_raceFrameTime;

CRaceObj g_race;                        // 0x004A71A0
CRaceObj *volatile g_racePin = &g_race;
CFlowRecord g_flowRecords[2];           // 0x00737710
CFlowCar   *g_flowCars[16];             // 0x00731E90
int         g_numFlowCars;              // 0x00731F9C
float       g_raceFrameTime;            // 0x004D53B0
volatile int g_sink;
void *volatile harness_escape[] = { g_flowRecords, g_flowCars, &g_numFlowCars };

bool FlowStepCallback(struct CFlowMsgSrc *src, int msg, struct CFlowMsgArg *arg, float *out);
bool FlowKindCallback(struct CFlowCbObj *obj, bool *out);
PIN_FUNC(FlowStepCallback);
PIN_FUNC(FlowKindCallback);

static CFlowPartState *volatile g_updPart;
extern "C" __declspec(dllexport) void HarnessEntry(int which, CPlayerFlow *flow, CFlowRecord *rec, CFlowNode *node, CKeyCtx *ctx)
{
    CFlowPartState *part = (CFlowPartState *)((char *)flow + 0x18);
    switch (which) {
    case 0: part->Start(true); break;
    case 1: g_updPart = part; ALIGN_UNTRUSTED_CALL(g_updPart->Update(g_raceFrameTime)); break;
    case 2: part->Init(flow); break;
    case 3: g_sink = part->Func_166C30(ctx); break;
    case 4: part->Func_166D60((char *)ctx + 0x80); break;
    case 5: rec->ForCars(); break;
    case 6: rec->Clear(); break;
    case 7: g_sink = (int)rec->SumWeights(node); g_sink = (int)rec->BestLeaf(node); break;
    }
}
