// Stand-ins for CEnvSlot::Update (0x17C170, src/fx/C_vt_003B122C.cpp): the out-of-line header-inline copies
// (Max, TransformPoint), the sound/boost/record callees and the globals it reads.
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#pragma inline_depth()
#include "fx/fxtypes.h"
#include "net/netsession_min.h"
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"
#include "audio/sfxplayer.h"
#include "score/boostbar.h"
#include "cg1/math_001.h"
#include "render/water.h"
#include "debug/entitymgr.h"
#include "game/eventrequest.h"
#include "gamemodes/modes007.h"
#include "audio/sound3d.h"
#include "world/worldenv.h"

#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=?g_netStorage@@3PADA")

CSfxPlayer g_sfx;                       // 0x00411560
char g_64ACE8[0x40];                    // 0x0064ACE8
bool g_fe_5A3759;                       // 0x005A3759
float g_worldTime;                      // 0x0060EA20
CRaceSetup g_crashSetup2P;              // 0x004D4798
CEnvSlot g_envSlot;
void *volatile harness_escape_envslot[] = { &g_sfx, g_64ACE8, &g_fe_5A3759, &g_worldTime, &g_crashSetup2P, &g_envSlot };

static void (*volatile g_esOp)();
static volatile int g_esSink;
static CFxRecord g_esRec;

// 0x17A530 CBoostBar::Add: this=ESI, amount on the stack, ret 4.
void CBoostBar::Add(float amount)
{
    CONV_STACK(amount);
    g_esSink = (int)amount;
    g_esOp();
    g_esSink = (int)this;
    g_esSink = (int)this + 4;
}
// 0x17ADD0 CFxSlot::NewRecord: this=ECX, returns the record in EAX.
CFxRecord *CFxSlot::NewRecord()
{
    g_esSink <<= (int)this;
    g_esOp();
    return &g_esRec;
}
// 0x141750 / 0x1417B0 / 0x141840: this=EAX. 0x1417E0 / 0x141810: this=ESI.
void CSfxPlayer::PlayMulti() { g_esSink = (int)this; g_esOp(); }
void CSfxPlayer::PlaySteal() { g_esSink = (int)this + 1; g_esOp(); }
void CSfxPlayer::PlayCBreak() { g_esSink = (int)this + 2; g_esOp(); }
void CSfxPlayer::PlayCashBonus() { g_esOp(); g_esSink = (int)this; g_esSink = (int)this + 3; }
void CSfxPlayer::PlayHBreak() { g_esOp(); g_esSink = (int)this + 1; g_esSink = (int)this + 5; }
// 0x10DCA0: zeroA=ESI, zeroB=EDI, three stack arguments, ret 0xC.
void __stdcall Func_10DCA0(void *table, CSlotCar *car, int slot, int zeroB, int zeroA)
{
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_esOp();
    g_esSink = zeroA + 1;
    g_esSink = zeroB + 2;
    g_esSink = zeroA + (int)table;
    g_esSink = zeroB + (int)car + slot;
}
// 0x40AE0 NormaliseLook (ret 4, aligned frame).
static void *volatile g_esNorm;
void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); ALIGN_NEED(); g_esNorm = m; g_esOp(); }
// 0x1B1F90: sphere=EAX, box=ECX.
int SphereBoxClass(const CAabb *box, const CVec4 *sphere)
{
    g_esSink = (int)sphere;
    g_esSink <<= (int)box;
    g_esOp();
    return g_esSink;
}
