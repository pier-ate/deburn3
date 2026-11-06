// Harness driver for src/fx/fx_001.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "fx/fxtypes.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A69B4 = 0.2f;    // 0x003A69B4
extern const float g_k3A7F34 = 10.0f;   // 0x003A7F34
extern const float g_k395D54 = 140.0f;  // 0x00395D54 (rdataconst.h)
#include "score/scoremessage.h"
#include "common/pin.h"
#include "debug/entitymgr.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"

static void (*volatile g_opaque)();
static volatile int g_sink;
void Func_17ACE0(void *effect);
void Func_17AF50(char *fx);             // 0x17AF50 (fx=EDI)

const int g_fxMsgTable[0x40] = { 1 };

// 0x17FF160 stand-in: a=EAX, b=ECX, result in XMM0.
// AngleBetween: the real header inline (core/anglebetween.h, an out-of-line COMDAT; esc229); its callee:
__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a) { return ClampF(b.Dot(a), -1.0f, 1.0f); }

CVec4 g_vecUp;
float g_worldTime;
SFxContactRec g_fxContactTable[256];    // 0x00731FC0; g_fxContacts (0x731FC4) is its +4 view (fx/fxtypes.h, esc564)
int g_fxContactCount;

char g_obj[0x400];
CFxSlot g_slot;
SFxObj g_fxobj;
CFlowCar *g_flowCars[64];
int g_numFlowCars;
CRaceState g_raceState;
CRacerSlotRec g_slotCars[8];
void *volatile harness_escape[] = { g_flowCars, &g_numFlowCars, &g_raceState, g_slotCars, &g_fxobj, &g_vecUp, g_fxContacts, &g_fxContactCount, &g_worldTime, &g_obj, &g_slot };

extern "C" __declspec(dllexport) void HarnessEntry(int v, const UTF16 **unit, const UTF16 *str, UTF16 *dst, const UTF16 *fmt)
{
    // 0x17AB1A / 0x17AB34: eax = car + 0x2480, edi = the value, kept across both calls
    CFxList *l = (CFxList *)g_obj;
    FxListAdd(l, v);
    g_opaque();
    FxListAdd(l + 1, v);
    g_slot.Expire();
    g_sink = (int)g_slot.NextEntry();
    SFxObj *o = &g_fxobj;
    o->FlushItems();
    FxContactsAddAll();
    g_sink = o->ClassifyAxes();
    o->UpdateBoost();
    o->UpdateTilt();
    FormatStrUnit(str, dst, fmt, unit);
    Func_17ACE0(g_obj);
    // 0x18C52B (vehiclemodel 0x18C510): mov byte ptr [edi+0x118],0; call 0x17AF50 (fx=EDI)
    char *fx = (char *)&g_fxobj;
    fx[0x118] = 0;
    Func_17AF50(fx);
    fx[0x11A] = 1;
}

// Round M8: 0x197803 (SetRaceResult, score.cpp): esi = effect, edi = result; 0x18C4F0 (vehiclemodel):
// eax = racer + 0x2480.
struct CModelFx;
struct CRaceResult;
void Func_17A8B0(CModelFx *obj);
void FxBeginResult(const CRaceResult *result, void *effect);
extern "C" __declspec(dllexport) void HarnessEntryM8(const CRaceResult *result, char *racer, int k)
{
    if (k)
        FxBeginResult(result, racer + 0x2480);
    g_opaque();
    Func_17A8B0((CModelFx *)(racer + 0x2480));
    g_opaque();
    g_sink = (int)racer;
}
