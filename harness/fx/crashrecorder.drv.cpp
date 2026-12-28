#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
// Harness driver for src/fx/crashrecorder.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "fx/fxtypes.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A69B4 = 0.2f;    // 0x003A69B4
extern const float g_k3A7F34 = 10.0f;   // 0x003A7F34
extern const float g_k395D54 = 140.0f;  // 0x00395D54 (rdataconst.h)
#include "score/scoremessage.h"
#include "common/pin.h"
#include "world/entitymgr.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "score/combo.h"
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "camera/cartables.h"

static void (*volatile g_opaque)();
static volatile int g_sink;
void UpdateComboCollidingPairs(void *effect);
void UpdateCrashCombo(char *fx);             // 0x17AF50 (fx=EDI)

extern const int g_fxMsgTable[];

// 0x17FF160 stand-in: a=EAX, b=ECX, result in XMM0.
// AngleBetween: the real header inline (core/anglebetween.h, an out-of-line COMDAT; esc229); its callee:
__declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a) { return ClampF(b.Dot(a), -1.0f, 1.0f); }

#include "core/vec4init.h"
CVec4F g_vecUp(0.0f, 1.0f, 0.0f, 0.0f);

char g_obj[0x400];
CFxSlot g_slot;
SFxObj g_fxobj;
void *volatile harness_escape[] = { g_crashedTraffic, &g_numCrashedTraffic, &g_raceState, g_slotCars, &g_fxobj, &g_vecUp, g_fxContacts, &g_fxContactCount, &g_worldTime, &g_obj, &g_slot };

extern "C" __declspec(dllexport) void HarnessEntry(int v, const UTF16 **unit, const UTF16 *str, UTF16 *dst, const UTF16 *fmt)
{
    // 0x17AB1A / 0x17AB34: eax = car + 0x2480, edi = the value, kept across both calls
    CFxList *l = (CFxList *)g_obj;
    FxListAdd(l, v);
    g_opaque();
    FxListAdd(l + 1, v);
    g_slot.AddLandingRecord();
    g_sink = (int)g_slot.NextEntry();
    SFxObj *o = &g_fxobj;
    o->FlushItems();
    FxContactsAddAll();
    g_sink = o->ClassifyOrientation();
    o->UpdateAirTime();
    o->UpdateSlideState();
    FormatStrUnit(str, dst, fmt, unit);
    UpdateComboCollidingPairs(g_obj);
    // 0x18C52B (vehiclemodel 0x18C510): mov byte ptr [edi+0x118],0; call 0x17AF50 (fx=EDI)
    char *fx = (char *)&g_fxobj;
    fx[0x118] = 0;
    UpdateCrashCombo(fx);
    fx[0x11A] = 1;
}

// Round M8: 0x197803 (HandleCrashStart, score.cpp): esi = effect, edi = result; 0x18C4F0 (vehiclemodel):
// eax = racer + 0x2480.
struct SFxObj;
struct CRaceResult;
void ResetCrashCombo(SFxObj *obj);
void FxBeginResult(const CRaceResult *result, void *effect);
extern "C" __declspec(dllexport) void HarnessEntryM8(const CRaceResult *result, char *racer, int k)
{
    if (k)
        FxBeginResult(result, racer + 0x2480);
    g_opaque();
    ResetCrashCombo((SFxObj *)(racer + 0x2480));
    g_opaque();
    g_sink = (int)racer;
}

// ---- the driver of fxcrashend.cpp before the merge (tools/filemerge.py) ----
// 0x199E10 stand-in: this=ECX, event=EAX (the game tail-jumps to it with both set).
__declspec(noinline) void CScoreCombo::ScoreEvent(int event)
{
    g_sink = event;
    g_sink <<= (int)this;
    g_opaque();
}

void CalculateCrashDescription(char *fx);

char g_effectsManager[0x400];

// 0x17AFFD: mov ecx, edi; movss [edi+0x124], xmm0; call 0x17BBC0 (fx kept in EDI across it).
extern "C" __declspec(dllexport) void HarnessEntry_fxcrashend(char *fx)
{
    fx[0x11A] = 0;
    CalculateCrashDescription(fx);
    g_sink = fx[0x140];
}

// ---- the driver of score_003.cpp before the merge (tools/filemerge.py) ----
extern const int g_trafficNameText[NUM_TRAFFIC_IDS] = { 1943, 1944, 1945 };     // q7x: the table is cartables.cpp's
static void (*volatile g_lib)();
extern volatile int g_sink;

// 0x158AD0 (camera/cartables): cdecl.
// The real body: a pure search of the 40 traffic ids at 0x3A06F0 (LTCG sees it writes nothing).
extern const CgsID g_trafficModelIds[40] = { 1 };
int FindTrafficIndex(CgsID id)
{
    for (int i = 0; i < 40; i++)
        if (g_trafficModelIds[i] == id)
            return i;
    return -1;
}
// Not pinned: the CgsID (__int64) argument is on the stack anyway, and LTCG must see the body is pure.

// 0x17a738: mov ecx,[esi]; call
extern "C" __declspec(dllexport) void HarnessEntry_score_003(CCarEntity **car)
{
    g_sink = CarNameText(*car);
}

// 0x4ED79: `mov esi, [esp+0x10]; push edi; call` (dst = the end of a prefix).
extern "C" __declspec(dllexport) void HarnessText(const CScoreMessage *msg, UTF16 *dst)
{
    GetScoreMessageText(msg, dst);
    g_sink = *dst;
}
