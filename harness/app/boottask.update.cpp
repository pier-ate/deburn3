// Stand-ins for CBootTask::Update (0x12AC0, src/app/boottask.cpp): the out-of-line header-inline copies
// (Min, Max, QuatRight, QuatUp, Rotation, operator*, operator*=, GetQuat, Normalise: the game calls them out of
// line from Update), SpawnDebrisPiece, CPartDyn::Func_12F820 and the globals Update touches.
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#pragma inline_depth()
#include <xtl.h>
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "physics/partfx.h"
#include "traffic/carview.h"
#include "cg1/viewcamera.h"

CB3Game g_game;                        // 0x004A71A0
CB3FrontEnd g_frontEnd;                   // 0x004D4008
CVec4 g_bootAxisX = CVec4(_mm_set_ps(0, 0, 0, 1));      // 0x003F7F70
CVec4 g_bootAxisY = CVec4(_mm_set_ps(0, 0, 1, 0));      // 0x003F7F80
void *volatile harness_escape_update[] = { &g_game, &g_frontEnd, &g_bootAxisX, &g_bootAxisY };

static void (*volatile g_buOp)();
static volatile int g_buSink;
static volatile int g_buShift, g_buK;

// 0x12FA40: damage=EAX, c=ECX, eleven-dword stack tail, ret 0x2C.
void __stdcall SpawnDebrisPiece(CCarDamageView *damage, int c, void *block, CCarView *car, CCarDef *def,
                                CgsID owner, int two, int one, const CVec4 *pos, const CVec4 *dir,
                                float dist, bool one2)
{
    CONV_STACK(block); CONV_STACK(car); CONV_STACK(def); CONV_STACK(owner); CONV_STACK(two);
    CONV_STACK(one); CONV_STACK(pos); CONV_STACK(dir); CONV_STACK(dist); CONV_STACK(one2);
    ALIGN_NEED();
    // esc362: damage stored first and no volatile read-modify-write at entry (esc358): `g_buSink <<= c` first
    // took EAX as its scratch and pushed damage to the stack (ret 0x30).
    g_buSink = (int)damage;
    g_buShift = g_buK << c;
    g_buOp();
    g_buSink = (int)block + (int)car + (int)def + (int)owner + two + one + (int)pos + (int)dir + (int)dist + one2;
}

// 0x12F820: this=EDI; holds an aligned frame.
static volatile int g_buA, g_buB, g_buC;
void CPartDyn::Func_12F820()
{
    ALIGN_NEED();
    int n = g_buA;
    g_buOp();
    g_buA = (int)this;
    g_buB = n;
    g_buOp();
    g_buC = (int)this;
    g_buA = n;
    g_buB = n;
}
