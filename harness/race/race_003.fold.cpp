// esc335: callees the race_003 harness left to /FORCE:UNRESOLVED (foldaudit FOLD/CALL unres row of 0x1674B0).
// C_vt_003A9514::Init 0x15BFF0 (two register params + one on the stack, ret 4; calls strcpy-like code: opaque),
// AcquireSlot 0x160690 (a leaf scan of two slots, id on the stack, caller-pop: stays a leaf). Distinct sinks.
#include "camera/cameratuning.h"
#include "camera/players.h"

static void (*volatile g_r3fp)();
static volatile int g_r3sink[4];
CReplaySlot *volatile g_r3slots[2];
void C_vt_003A9514::Init(int player, int arg)
{
    g_r3sink[0] = (int)this + player;
    g_r3fp();
    g_r3sink[1] = arg + player;
}
CReplaySlot *AcquireSlot(unsigned __int64 id)
{
    if ((unsigned)id == (unsigned)g_r3sink[2])
        return g_r3slots[0];
    if ((unsigned)(id >> 32) == (unsigned)g_r3sink[3])
        return g_r3slots[1];
    return 0;
}
