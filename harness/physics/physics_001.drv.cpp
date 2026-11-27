// Harness driver for src/physics/physics_001.cpp.
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "traffic/carview.h"
#include "core/conv.h"
#include "core/rdataconst.h"
extern const float g_k3A5600 = 0.8f;
extern const float g_k3A69B4 = 0.2f;
extern const float g_k3A69C0 = 0.9f;
extern const float g_k3A69C4 = 0.1f;

CgsID g_trafficCarIds[254];             // 0x00647B70
CgsID CarOwnerId(const CCarEntity *car);
volatile CgsID g_sink;

static void (*volatile g_fp)();
static int g_sinkI;
static CCarDamageView *volatile g_sinkP;
static CVec4 g_pieceVec[2];
const CVec4 *g_piecePos;
// 0x12FA40: damage=EAX, c=ECX, eleven-dword stack tail, ret 0x2C.
void __stdcall SpawnDebrisPiece(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2)
{
    CONV_STACK(block); CONV_STACK(car); CONV_STACK(def); CONV_STACK(owner); CONV_STACK(two);
    CONV_STACK(one); CONV_STACK(dist); CONV_STACK(one2);
    // esc52: hand pos/dir to an opaque reader like 0x12FA40's callees; CONV_STACK on a pointer param
    // escapes the caller's locals and stops it sharing its return-value slot with d (frame 0x4C, game 0x3C).
    g_sinkP = damage;
    g_sinkI <<= c;
    g_fp();
    // esc559: as in 0x12FA40, pos ESCAPES (the game passes it to TransformPoint 0x13CA0, whose inline asm
    // names p) while dir is only read (movaps [dir]). An escaped pos may not share its slot with the
    // caller's first return temp, which then goes to d's slot as in the game (0x1270D0 1 -> MATCH).
    g_piecePos = pos;
    g_pieceVec[1] = *dir;
}

// 0x120859 / 0x127180: this=ESI, a=EAX, dir and dist on the stack; the callers realign the stack.
static __declspec(noinline) void CallPiece(CCarView *car, const CVec3 *a, const CVec3 *dir, float dist)
{
    CVec4 v;
    v.x = dist;
    g_sink = (int)&v;
    car->Func_1270D0(*a, dir, dist);
}

// 0x127137: mov ecx,esi; call (result tested as a 64-bit value)
extern "C" __declspec(dllexport) void HarnessEntry(CCarEntity *car, const CVec3 *a, const CVec3 *dir, float dist)
{
    CallPiece((CCarView *)car, a, dir, dist);
    CgsID id = CarOwnerId(car);
    if (id != 0)
        g_sink = id;
}


// 0x115265 / 0x11566b: this=EAX
extern "C" __declspec(dllexport) void HarnessEntry2(CCarView *car)
{
    car->Func_127180();
}
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
