// Driver entry and stand-ins for CCrashObj::Init (0x11A020, p255_veh).
#define OWN_g_envSlotValue            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_modeA
#define OWN_g_modeB
#include "core/inobject.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "vehicle/surfaces.h"
class CVtCar;
#include "../../src/assets/assets_002.cpp"      // CHull::MakeBox 0x156510 (matching) as the real callee

static int g_ci;
static void (*volatile g_cifp)();
static void __fastcall CiFSink(int x, int y) { g_ci += x ^ y; }
static void (__fastcall *volatile g_cifsink)(int, int) = CiFSink;

CHullVec g_axisNegY;                    // 0x00413110 (needed by MakeBox)
#define g_64ACE8 IN_OBJECT(g_world, 0x3c2e8, char (*)[0x10])  // 0x0064ACE8 (the random generator state a, b)
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20
float g_breakerRandScale;               // 0x0054F46C
void *volatile harness_escape_crashobj[] = { g_64ACE8, &g_worldTime, &g_breakerRandScale };

// 0x10A440 (m=EAX, car=EDX; src/vehicle/C_vt_003B1108.cpp).
// esc609: the game body (src/vehicle/C_vt_003B1108.cpp, by offsets; the sink form came out regs[eax] only).
void __stdcall NormaliseLook(struct CMatrix *m);   // 0x40AE0 (ret 4)
void SetCarMatrix(CVtCar *car, const CMatrix *m)
{
    **(CMatrix **)((char *)car + 0x204) = *m;
    *(CMatrix *)((char *)car + 0x70) = *m;
    NormaliseLook((CMatrix *)((char *)car + 0x70));
}

// 0x114730 calls it with this=EAX, model=EDI, vec=EBX, cue on the stack.
CCrashObj *volatile g_crashObj;
const CMatrix *volatile g_crashModel;
const float *volatile g_crashVec;
unsigned *volatile g_crashCue;
extern "C" __declspec(dllexport) void HarnessEntry50()
{
    g_crashObj->Init(g_crashModel, g_crashVec, g_crashCue);
}
