// esc333: callees of 0x61FC0 (OnRaceFinished) that were undefined under /FORCE:UNRESOLVED and so shared one address
// (tools/foldaudit.py FOLD/CALL/unres). Leaves get their real (MATCHing) bodies from src/profile/profile.cpp
// and src/camera/cartables.cpp; the three non-leaves are opaque.
#include "game/savegame.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "profile/records.h"
#include "core/maths.h"
#include "core/conv.h"
#include "common/pin.h"

static void (*volatile g_lpOp)();
static volatile int g_lpSink[4];
static volatile char g_lpByte;

// 0x1B6F0 (this=EAX, amount=ECX), a leaf.
struct SLpClampView { char pad[0x40]; int value; };
void IncreaseBurnoutPointTotal(SProfileRecord *record, int amount)
{
    SLpClampView *view = (SLpClampView *)record;
    view->value += amount;
    int v = view->value;
    v = Max(v, 0);
    v = Min(v, 1999999999);
    view->value = v;
}

// 0x1BC90 (record=ESI, mask=EDX), a leaf.
void MarkSignatureTakedowns(SProfileRecord *record, const unsigned *mask)
{
    for (int i = 0; i < 20; i++) {
        if (mask[0x2A] & (1 << i))
            record->signatureDone[i] = true;
    }
}

// 0x158A60 (cdecl), a leaf.
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

static inline int LpFindCarIdx(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}
struct SLpBestViewA { char pad[0x20C]; float best[kNumTrackVariants]; };
struct SLpBestViewB { char pad[0x2A0]; float best[kNumTrackVariants]; };

// 0x1BA00 / 0x1BAF0 (this=EDI, value=XMM0, ret 0x10): call FindTrackIndex only.
void SProfileRecord::UpdateLongestOncoming(float value, CgsID car, CgsID track)
{
    SLpBestViewA *view = (SLpBestViewA *)this;
    int t = FindTrackIndex(track);
    if (value > view->best[t]) {
        bool beaten = false;
        for (int i = 0; i < kNumTrackVariants; i++) {
            if (view->best[i] >= value) {
                beaten = true;
                break;
            }
        }
        if (!beaten) {
            int c = LpFindCarIdx(car);
            if (c != -1)
                oncomingCar = c;
        }
        view->best[t] = value;
    }
}
void SProfileRecord::UpdateLongestDrift(float value, CgsID car, CgsID track)
{
    SLpBestViewB *view = (SLpBestViewB *)this;
    int t = FindTrackIndex(track);
    if (value > view->best[t]) {
        bool beaten = false;
        for (int i = 0; i < kNumTrackVariants; i++) {
            if (view->best[i] >= value) {
                beaten = true;
                break;
            }
        }
        if (!beaten) {
            int c = LpFindCarIdx(car);
            if (c != -1)
                driftCar = c;
        }
        view->best[t] = value;
    }
}

// 0x1B820 (stdcall per src declaration), 0x1DFC0 (level=EBX, record=ESI), 0x1EE80 (stdcall): opaque.
void __stdcall IncreaseTakeDownTotal(int amount, SProfileRecord *record, CgsID car, CgsID track, bool flag)
{
    // esc356: game amount=ESI, record=EDI, car/track/flag on the stack (ret 0x14)
    CONV_STACK(car);
    CONV_STACK(track);
    CONV_STACK(flag);
    g_lpSink[0] = (int)car + (int)track + flag;
    g_lpOp();
    g_lpSink[0] += amount;
    g_lpSink[1] = (int)record;
    g_lpOp();
    g_lpSink[0] += amount + (int)record;
}
void SetChallengeMedalPending(int level, SProfileRecord *record)
{
    // esc356: game level=EBX, record=ESI. This esc77 recipe-5 loop puts both on the stack in our build (not the
    // game's registers), yet 0x61FC0 scores 185 with it vs 203 with the old EAX/ECX body; with record also used
    // inside the loop: level=EBX, record on the stack (212).
    // esc518: both parameters first used after a call (the real body calls FindEvent first), each stored
    // through record like the real body's byte fields
    g_lpOp();
    if (g_lpSink[3] == -1)
        return;
    ((char *)record)[0x10] = (char)level;
    if (level == 0)
        return;
    g_lpOp();
    int i = g_lpSink[3];
    if (level > ((char *)record)[i])
        ((char *)record)[i] = (char)level;
}
bool __stdcall SubmitRaceRecords(SRecords *records, int flags, bool twoPlayers)
{
    CONV_STACK(twoPlayers);           // esc356: game records=EAX, twoPlayers on the stack, ret 4
    // esc518: flags read only after a call (as the real body: ClearRecordPlayers first), so it arrives in
    // EBX like the game's `mov ebx,[ebp+0x1c]` call site (was EDX: flags used before the call)
    // esc607: records kept across the calls (game EDI), a second pointer live across a call (ESI) and flags
    // tested again at the end, so flags is homed in EBX and arrives there (was ECX copied to ESI)
    SRecords *r = records;
    g_lpOp();
    if (!flags)
        return false;
    int *p = (int *)r + g_lpSink[3];
    g_lpOp();
    g_lpSink[2] = (int)r + *p + twoPlayers;
    int *q = (int *)r + g_lpSink[3];    // records' register reused after its last use: records arrives in EAX
    g_lpOp();
    g_lpSink[1] = *q;
    if (flags & 0x30)                   // read only, never written: flags stays in EBX from the caller
        g_lpByte = (char)flags;
    return g_lpSink[3] != 0;
}
