// Harness driver for src/camera/players.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "camera/players.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "audio/soundmgr.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "core/conv.h"
#include "common/align.h"
#include "common/leafclob.h"
#include "camera/C_vt_003A93BC.h"
#include "render/water.h"

static void (*volatile g_fp)();
static void *volatile g_escape;
volatile int g_sink;

CB3Game g_game;
CRaceState g_raceState;
CRacerSlotRec g_slotCars[2];
signed char g_onlineActivePlayer;

void C_vt_003A9514::V00() {}
void C_vt_003A9514::V01() {}
void C_vt_003A9514::V03() {}
COnlinePlayerInput g_onlinePlayers[2];
float g_audioTime;
// 0xFF270 Orthonormalise (matrix=ESI; both uses after opaque calls). esc416: net/orthonormalise_real.h here
// changed no score (0x15C130 992): kept opaque.
void Orthonormalise(CMatrix *m)
{
    g_fp();
    m->row[0].x = 1.0f;
    g_fp();
    m->row[1].y = 1.0f;
}
// 0xBFBE0: from in EAX, to in ECX, the return slot and up on the stack (caller-pop); keeps EDX.
// esc300: the real body (MATCH in src/frontend/widgets/carstats.cpp; keep in step), was an opaque
// g_fp/g_escape stand-in.
#include "core/basis.h"
// 0xBFB50: dir=EAX, up=ECX, return slot in EBX (stand-in as in C_vt_003A93BC.drv.cpp).
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix m;
    ALIGN_NEED();
    m.row[0].x = dir.x;
    m.row[1].x = up.x;
    g_fp();
    return m;
}
CMatrix CamLookAt(const CMatrix *from, const CVec4 *to, const CVec4 *up)
{
    CVec4 pos;
    pos.v = from->row[3].v;
    CVec4 dir;
    dir.v = _mm_sub_ps(to->v, pos.v);
    dir.Normalise();
    CMatrix m = LookBasisCall(dir, *up);
    m.row[3].v = pos.v;
    return m;
}
// 0x40AE0 (ret 4).
#include "render/normaliselook_real.h"     // esc186: the real leaf body (was g_fp); esc265, from ddc
CVec4 g_camUp;
// 0x11B10 GetQuat plain copy (stand-in): matrix=EAX, quat=ECX.
void GetQuatPlain(const CMatrix *m, CVec4 *q)
{
    // esc362: a leaf as the game's (0x11B10 calls nothing); the g_fp() form kept q in ESI (game ECX).
    float t = m->row[0].x + m->row[1].y + m->row[2].z;
    if (t > 0.0f) {
        q->x = m->row[1].z - m->row[2].y;
        q->w = t;
    } else {
        q->x = m->row[0].x;
        q->w = 1.0f;
    }
    q->y = m->row[2].x;
    q->z = m->row[0].y;
    CLOB_XMM2();            // the game's set is XMM0-3 + EAX/EDX (tools/xmmclobber.py)
    CLOB_XMM3();
}

CMatrix g_m[4];
CVec4   g_v[4];
#pragma inline_depth(0)

C_vt_003A9514 g_cam;    // keeps the vtable (and Begin) alive

// An aligned-frame caller (a CVec4 local): puts the virtual Begin in alignment mode like the game's callers.
static void *volatile g_vsink;
static __declspec(noinline) void CallBegin(C_vt_003A9514 *p, CCamOut *out)
{
    CVec4 v = g_v[0];
    g_vsink = &v;
    g_cam.Begin(out);   // direct: alignment mode propagates from this aligned caller (p unused)
}

static __declspec(noinline) void CallCopies(int a, int b)
{
    g_m[0] = g_m[a] * g_m[1];
    g_m[a].GetQuat(g_v[b]);
}

extern "C" __declspec(dllexport) void HarnessEntry(int a, int b, CCamOut *out)
{
    g_cam.Init(a, b);                    // 0x1676DF: this=EAX, a=ECX, arg pushed
    g_cam.V04(out, 0.0f);                // Retarget's one game call site is in V04 (0x15C17F; esc265, from ddc)
    CallBegin(&g_cam, out);
    // Other callers of the out-of-line header copies (core/vec4 driver): GetQuat matrix=EAX, quat=ECX.
    CallCopies(a, b);
}
