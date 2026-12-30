// Stand-ins for CB3CrashCameraDirector::UpdateCrashMode 0x1659A0 (src/race/crashcamera.cpp, p474_mix): the progress timer,
// the world-stream section lookup, the shot-tree cast and the globals it reads (all owned by other TUs).
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/b3game.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/snapshotbuffer.h"
#include "game/eventrequest.h"
#include "app/appstate.h"
#include "app/racetask.h"
#include "camera/cameratuning.h"
#include "common/pin.h"
#include "common/conv.h"
#include "common/align.h"
#include "core/vec4.h"

static void (*volatile g_tmFp)();
static volatile int g_tmSink[4];
static volatile float g_tmF;

// 0x15D730 CFlowTimer::Progress: this=ECX, result in XMM0; a leaf. esc469: the real body (camera/blendcamera.cpp,
// switch on mode with the owner clock read inline); the old `(g_tmF - startTime) / duration` form took this in EAX.
float CFlowTimer::Progress()
{
    float t;
    switch (mode) {
    case 0:  t = *(float *)(owner + 0xC28); break;
    case 1:  t = *(float *)(owner + 0xC2C); break;
    case 2:  t = ownTime; break;
    }
    return (t - startTime) / duration;
}

// 0x1AD4A0 (stream, pos on the stack, ret 8; returns the section).
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    CONV_STACK(stream);
    CONV_STACK(pos);
    // esc370: read-only like the game's (no stores).
    if (!((const char *)stream)[0x44])
        return -1;
    int slot = ((const int *)stream)[0x4C / 4];
    const float *b = ((const float *const *)stream)[0x17C / 4 + slot];
    if (pos->x < b[0] && b[2] < pos->z)
        return slot;
    return -1;
}
// 0x1AFC90: this in EDI, three stack args, ret 0xC, an 8-aligned frame.
void CShotTree::Cast(const CVec4 *seg, bool (*cb)(CShotPick *, float *), float *range)
{
    CONV_STACK(seg); CONV_STACK(cb); CONV_STACK(range);
    ALIGN_NEED();
    // esc471: k keeps a second callee-saved value live so `this` lands in EDI like the game's (cameratuning's
    // stand-in form); with `this` alone it took ESI, which 0x1659A0 then could not give its own `this`.
    g_tmSink[2] = (int)seg;
    int k = g_tmSink[1];
    g_tmFp();
    range[1] = 1.0f;
    g_tmSink[3] = (int)this + (int)cb + k;
    g_tmFp();
    g_tmSink[2] = (int)this + k;
    g_tmFp();
    g_tmSink[1] = k;
}

CAppState g_app;                        // 0x004A4B90
void *volatile g_tmEscape[] = { &g_onlineStage, &g_session, &g_game.splitScreenStage, &g_app };
