// esc335: callees the race/playerflow harness left to /FORCE:UNRESOLVED (foldaudit FOLD/CALL unres row of 0x1674B0).
// CB3BehaviourFlyAround::Init 0x15BFF0 (two register params + one on the stack, ret 4; calls strcpy-like code: opaque),
// AcquireSlot 0x160690 (a leaf scan of two slots, id on the stack, caller-pop: stays a leaf). Distinct sinks.
#include "camera/cameratuning.h"
#include "camera/flyaroundcamera.h"
#include "common/leafclob.h"

static void (*volatile g_r3fp)();
static volatile int g_r3sink[4];
CCarCameraTuning *volatile g_r3slots[2];
void CB3BehaviourFlyAround::Init(int player, int arg)
{
    g_r3sink[0] = (int)this + player;
    g_r3fp();
    g_r3sink[1] = arg + player;
}
CCarCameraTuning *AcquireSlot(unsigned __int64 id)
{
    // esc372: the game's AcquireSlot writes the slot it takes (+0xA0/+0xA4) and calls 0x160840, so it is not
    // read-only (tools/rocallee.py WRITES-READONLY!): one store (0x1674B0 494 -> 493)
    g_r3sink[1] = (int)id;
    // esc416: the game's set is ALL (it calls 0x160840); without a clobber 0x1674B0 kept ECX across the call
    // (xmmclobber --gp FEWER-live ecx).
    CLOB_ECX(); CLOB_EDX();
    if ((unsigned)id == (unsigned)g_r3sink[2])
        return g_r3slots[0];
    if ((unsigned)(id >> 32) == (unsigned)g_r3sink[3])
        return g_r3slots[1];
    return 0;
}
