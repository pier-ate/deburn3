// Driver entry and stand-ins for CCrashObj::Init (0x11A020, p255_veh).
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
char g_64ACE8[0x10];                    // 0x0064ACE8 (the random generator state a, b)
float g_worldTime;                      // 0x0060EA20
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
