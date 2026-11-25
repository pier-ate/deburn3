// PC port: high refresh rate presentation with interpolated frames (port/include/port/interp.h; docs/research/pc-port.md
// "High refresh rate").
//
// The split the game's own frame gives (CB3Game::Update 0x165F0, case 5): UpdatePreSimulation, the simulation steps
// (input poll, the task's Update: cars, camera, traffic, effects), FrameService (sound, the player flows' Tick),
// CFrameTimer::Update (how many steps the next frame takes), then RenderCurrent (the task's Render: the camera's
// RenderWare frame from its target's placement, the world, the cars, the HUD) and the frame's tail ending in the Swap
// (RwCameraSetup).
//
// So with a presentation rate above the simulation's, CFrameTimer::Update (the real member is defined here; the
// original is renamed in port/src/cg1/timer/timer.cpp) is where a race frame's extra frames are drawn:
//   - It takes the state the steps just produced (S_n: the camera target's placement and field of view, every race
//     car's placement matrix, every active traffic car's) and keeps the one before (S_n-1).
//   - Before the game's own render, it draws the period's presented frames through port/src/game/gameobj.cpp's
//     PortRenderOnlyFrame (the task's Render and the frame's tail, ending in a Swap), each with the live objects
//     set to S_n-1 + alpha (S_n - S_n-1) for the time it will be on screen and given S_n back right after it: one
//     simulation frame of latency, the usual price of interpolation.
//   - Then the render-side state that accumulates from render to render is put back (kPutBack), and the game draws
//     its own frame from S_n, exactly as with the option off, so its render and the next steps see what they
//     would have seen: the game's simulation never sees the extra frames. That frame is not presented and its draws
//     are dropped (device.cpp, draw.cpp: PortInterpHideTrueFrame), unless no extra frame fitted in the period.
//   - The extra Swaps are present only (device.cpp): no frame count, no vertical blank, so the game's clock, the
//     scripted input, the null audio output and the screenshots follow the simulation frames as before. During an
//     extra frame the frame time (g_raceFrameTime, which the render-side histories decay by) is 0 and the world
//     clock is interpolated too.
//   - Cuts (a camera change, a car placed somewhere else) are not interpolated: the frame shows S_n.
// Agent 32 added (XList, CaptureExtras): the race cars' and flow cars' wheels (spin past 180 degrees a step from the
// wheel's spin rate), body panels and damage skins, the flow cars (hit traffic), the traffic cars' wheel spin and
// steering angles, the detached parts in flight, the effects clock (debris / glass chunks), split screen's second
// camera. The point sparks and particle trails are drawn from the world clock, so they were smooth already.
// Not interpolated: the ribbons' newest segments (light streaks, spark streaks, scrapes, skids), the HUD (its own
// animation is per step), online races, the front end (pc-port.md "High refresh rate: the rest").
#include "core/matrix.h"
#include "cg1/frametimer.h"
#include "cg1/raceclock.h"
#include "cg1/viewcamera.h"
#include "game/raceobj.h"
#include "app/racetask.h"
#include "app/appstate.h"
#include "debug/entitymgr.h"

#include <port/interp.h>
#include <port/settings.h>
#include <port/window.h>

#include "../gfx/gfx.h"

#include <algorithm>
#include <chrono>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int PortFrameTimerUpdateXbox(CFrameTimer *timer, int minFrames, int maxFrames);   // port/src/cg1/timer/timer.cpp
void PortRenderOnlyFrame();                                                        // port/src/game/gameobj.cpp
bool PortVirtualClock();                                                           // port/xd3d/device.cpp
float PortDisplayRefreshHz();                                                      // port/platform/window.cpp

namespace {

// ---- the state that is interpolated ----
const int kMaxCars = 8;          // g_world's race cars (+0x12B79C of them at +0x12B7A8; 6 in a race)
const int kMaxTraffic = 256;     // the traffic system's driver records (+0x363AB of them, stride 0x180)
const int kWorldTraffic = 0x4DE0;   // g_world + 0x4DE0 = the traffic system (CB3TrafficSystem, RenderTraffic 0x1A4710)

struct Mat { CVec4 row[4]; };
struct CarState { char *car; Mat m; Mat alt; };          // car+0x10 placement, car+0x1930 (drawn while +0x19AB)
struct TrafficState { char *rec; Mat m; };               // rec+0x70 (rows 0x70 / 0x80 / 0x90, position 0xA0)
struct State {
    bool valid;
    CViewTarget *camTarget;
    CQuatPos camPlacement;
    float camFov;
    CViewTarget *cam2Target;     // split screen: the second view's camera (g_viewCamera2), else NULL
    CQuatPos cam2Placement;
    float cam2Fov;
    float worldTime;
    int numCars;
    CarState cars[kMaxCars];
    int numTraffic;
    TrafficState traffic[kMaxTraffic];
};
State s_prev, s_cur;

// ---- the other drawn state (agent 32): a list of items, each a matrix or a float at an address, paired between
// S_n-1 and S_n by address (and kind and guard: a guard that changes, e.g. a wheel coming off, is a cut) ----
enum XKind : unsigned char {
    X_RIGID,     // a placement matrix (world or car-relative): rotation by quaternion, row lengths and position linearly
    X_WHEEL,     // a race car's wheel matrix (car-relative): as X_RIGID, the spin about the axle taken from the wheel's
                 // spin rate when one step turns the wheel too far for the shorter way to be the right one
    X_LINEAR,    // a skin matrix (damage deformation): every element linearly
    X_FLOAT,     // a float: linearly while a step changes it by less than `aux`
    X_ANGLE,     // an angle in radians: linearly along the shorter way round
};
struct XItem {
    char *addr;
    unsigned guard;
    unsigned char kind;
    unsigned char tag;       // 1 = a flow car's placement, 2 = a detached part (the logs)
    float aux;              // X_FLOAT: the largest step interpolated; X_WHEEL: the spin rate (rad/s) at S_n
    float v[16];
};
struct XList {
    int n;
    bool full;
    int nFlow, nParts, nSkinned;     // flow cars, detached parts in flight, damage-skinned models (B3_INTERPDEBUG)
    XItem item[6144];
};
XList s_xa, s_xb, *s_xPrev = &s_xa, *s_xCur = &s_xb;
int s_xIndex[6144];              // s_xPrev's items sorted by address (Apply's lookup)
unsigned long s_xApplied;        // items written by the last Apply (B3_INTERPDEBUG)

void XAdd(XList &l, char *addr, XKind kind, unsigned guard, float aux = 0.0f, unsigned char tag = 0)
{
    if (l.n >= (int)(sizeof(l.item) / sizeof(l.item[0]))) {
        l.full = true;
        return;
    }
    XItem &it = l.item[l.n++];
    it.tag = tag;
    it.addr = addr;
    it.guard = guard;
    it.kind = kind;
    it.aux = aux;
    memcpy(it.v, addr, kind == X_FLOAT || kind == X_ANGLE ? 4 : sizeof(Mat));
}

// What DrawModelAtLod 0x303D0 draws of a model besides its placement P: the block B (= P + 0x80) holds the wheel
// matrices (B + i * 0x40, model+0xD of them; relative to P, in world space while the wheel's state B+0x4AC+i is 3:
// knocked off), the body panels (B + 0x180 + i * 0x40, model+0xC; world space from state B+0x4B2+i >= 3: detached),
// and, for damage-skinned models (B+0x101B), the body's eight skin matrices (B + 0x500) and each skinned panel's two
// (B + 0x900 + i * 0x80, while B+0x101C+i). The wheels' spin rate is B+0x4E8+i * 4 (the blur set picks: > 25, > 50).
void XAddModelBlock(XList &l, char *P, char *B, bool wheels)
{
    char *model = *(char **)(P + 0x40);
    if (!model)
        return;
    int nWheels = *(signed char *)(model + 0xD), nPanels = *(signed char *)(model + 0xC);
    if (nWheels > 6) nWheels = 6;
    if (nPanels > 6) nPanels = 6;
    if (wheels)
        for (int i = 0; i < nWheels; i++)
            XAdd(l, B + i * 0x40, X_WHEEL, *(unsigned char *)(B + 0x4AC + i) | (i << 16), *(float *)(B + 0x4E8 + i * 4));
    for (int i = 0; i < nPanels; i++)
        XAdd(l, B + 0x180 + i * 0x40, X_RIGID, *(unsigned char *)(B + 0x4B2 + i) | 0x100);
    if (*(char *)(B + 0x101B)) {
        l.nSkinned++;
        for (int k = 0; k < 8; k++)
            XAdd(l, B + 0x500 + k * 0x40, X_LINEAR, 0x200);
        for (int i = 0; i < nPanels; i++)
            if (*(char *)(B + 0x101C + i))
                for (int k = 0; k < 2; k++)
                    XAdd(l, B + 0x900 + i * 0x80 + k * 0x40, X_LINEAR, 0x300);
    }
}

void CaptureExtras(XList &l)
{
    l.n = 0;
    l.full = false;
    l.nFlow = l.nParts = l.nSkinned = 0;
    char *w = (char *)&g_world;
    // the race cars' wheels, panels and skins (their placements are in State)
    int n = *(int *)(w + 0x12B79C);
    if (n > kMaxCars) n = kMaxCars;
    for (int i = 0; i < n; i++)
        if (char *car = *(char **)(w + 0x12B7A8 + i * 4))
            XAddModelBlock(l, car + 0x10, car + 0x90, true);
    // the flow cars (g_flowCars 0x731E90, g_hudCarCount 0x731F9C: the traffic cars that were hit, now physics bodies;
    // RenderTraffic 0x1A4710 draws them from their draw view car+0x1360 and block car+0x13E0)
    int nf = *(int *)0x731F9C;
    if (nf > 64) nf = 64;
    for (int i = 0; i < nf; i++) {
        char *car = ((char **)0x731E90)[i];
        if (!car)
            continue;
        l.nFlow++;
        XAdd(l, car + 0x1360, X_RIGID, 0x400, 0.0f, 1);
        XAddModelBlock(l, car + 0x1360, car + 0x13E0, true);
    }
    // the traffic cars' wheels: RenderTraffic builds them per draw from the record's spin angle (rec+0x128) and
    // steering angle (rec+0x130)
    char *tw = w + kWorldTraffic;
    if (*(int *)tw) {
        char *rec = tw + 0x127D0;
        unsigned short word = 0;
        unsigned bits = *(unsigned *)(tw + 0x362E0);
        for (int base = 0; base < *(unsigned char *)(tw + 0x363AB); base += 0x20) {
            unsigned b = 1;
            int j = base >= 0xDE ? 0x1F : 0x20;
            do {
                if (bits & b) {
                    XAdd(l, rec + 0x128, X_ANGLE, 0x500);
                    XAdd(l, rec + 0x130, X_FLOAT, 0x501, 0.5f);
                }
                b <<= 1;
                rec += 0x180;
            } while (--j);
            word++;
            bits = *(unsigned *)(tw + 0x362E0 + word * 4);
        }
    }
    // the detached parts (wheels, panels, bumpers in flight: the car manager's part pool g_carMgr+0xD3380, 64 x 0x4E0,
    // in-use bits g_carMgr+0xE9C98; DrawModelAtLod draws the ones in state 2 at *(entry+0x204))
    char *mgr = (char *)0x64B310;
    unsigned __int64 used = *(unsigned __int64 *)(mgr + 0xE9C98);
    for (int i = 0; i < 64; i++) {
        if (!(used & (1ULL << i)))
            continue;
        char *e = mgr + 0xD3380 + i * 0x4E0;
        char *m = *(char **)(e + 0x204);
        if (m && *(unsigned char *)(e + 0x2BA) == 2 && ++l.nParts)
            XAdd(l, m, X_RIGID, (unsigned)(size_t)*(char **)(e + 0x2B0) ^ (unsigned)*(short *)(e + 0x2B8) ^ 0x600u,
                 0.0f, 2);
    }
    // the effects manager's clock (g_effectsManager+0x64578): the debris and glass chunks (the four shape-particle
    // pools, DrawShapePool 0x3C390) are drawn at their place at that time
    XAdd(l, (char *)0x5A9A00 + 0x64578, X_FLOAT, 0x700, 0.25f);
}

int XFind(const XList &l, const int *index, char *addr)
{
    int lo = 0, hi = l.n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        char *a = l.item[index[mid]].addr;
        if (a == addr)
            return index[mid];
        if (a < addr)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return -1;
}

void XSortPrev()
{
    for (int i = 0; i < s_xPrev->n; i++)
        s_xIndex[i] = i;
    const XList *p = s_xPrev;
    std::sort(s_xIndex, s_xIndex + p->n, [p](int a, int b) { return p->item[a].addr < p->item[b].addr; });
}

int s_lastFrameCount;           // g_frameCount at the last capture (the steps of a frame = its change)
bool s_frameActive;              // this race frame is interpolated (set by the timer hook, cleared after the Swap)
bool s_extra;                    // an extra frame is being drawn
bool s_applied;                  // the live objects hold interpolated values (S_n is in s_cur)
double s_simStart, s_simEnd;     // the present-clock times of this simulation frame and of the next
bool s_scheduled;
float s_frameDt;                 // g_raceFrameTime around an extra frame
unsigned long s_extraCount;      // extra frames drawn (the interp on / off log lines)
int s_extrasThisFrame;           // extra frames presented in this simulation period
double s_gridNext;               // real clock without VSync: the next present time on the rate's grid
double s_tRender, s_tApply, s_tCapture;   // B3_INTERPDEBUG: CPU seconds since the last report
unsigned long s_nTimed;

// $B3_INTERPLOG=<first>-<last>: a line per present of those simulation frames (alpha, camera, car 0)
unsigned long s_log0 = 1, s_log1 = 0;
// $B3_INTERPDIFF=<frame>: the dwords of the Xbox data range the extra frames of that simulation frame changed
unsigned long s_diffFrame;

void ParseEnv()
{
    static bool s_parsed;
    if (s_parsed)
        return;
    s_parsed = true;
    if (const char *e = getenv("B3_INTERPLOG"))
        sscanf(e, "%lu-%lu", &s_log0, &s_log1);
    if (const char *e = getenv("B3_INTERPDIFF"))
        s_diffFrame = strtoul(e, NULL, 10);
}

// $B3_STATELOG=<n>: every n steps of world time, a hash of the simulation's state as the steps left it (the world
// clock, the camera target's placement, every race car's and active traffic car's placement) and car 0's position:
// an interpolated run must print the same lines as one without (pc-port.md "High refresh rate", the off / on
// comparison).
void Capture(State &s);
void StateLog()
{
    static int s_every = -1;
    if (s_every < 0) {
        const char *e = getenv("B3_STATELOG");
        s_every = e ? atoi(e) : 0;
    }
    // keyed on the world clock (reset when a race starts; runs differ in how many frames the boot and the loads take,
    // so frame numbers do not line up): the first frame after each n / 60 s of world time
    static int s_slot = -1;
    if (s_every <= 0)
        return;
    int slot = (int)floorf(g_worldTime * 60.0f / s_every + 1e-4f);
    if (slot == s_slot)
        return;
    s_slot = slot;
    State *sp = (State *)calloc(1, sizeof(State));
    if (!sp)
        return;
    State &s = *sp;
    unsigned h = 2166136261u;
    auto mix = [&h](const void *p, size_t n) {
        for (size_t i = 0; i < n; i++)
            h = (h ^ ((const unsigned char *)p)[i]) * 16777619u;
    };
    bool cam = g_viewCamera.m_target != NULL;
    unsigned part[3] = {0, 0, 0};   // camera, race cars, traffic
    // (x, y, z only: the w lanes of positions and matrix rows hold whatever the SSE code left there)
    auto mixMat = [&mix](const Mat &m) {
        for (int r = 0; r < 4; r++)
            mix(&m.row[r], 12);
    };
    unsigned extra = 0;   // the extra items (agent 32): wheels, panels, skins, flow cars, traffic wheel angles, parts
    int nExtra = 0;
    if (cam) {
        Capture(s);
        mix(&s.camPlacement.rot, 16);
        mix(&s.camPlacement.pos, 12);
        if (s.cam2Target) {
            mix(&s.cam2Placement.rot, 16);
            mix(&s.cam2Placement.pos, 12);
        }
        part[0] = h;
        static XList s_xlog;
        CaptureExtras(s_xlog);
        nExtra = s_xlog.n;
        unsigned hx = 2166136261u;
        for (int i = 0; i < s_xlog.n; i++) {
            const XItem &it = s_xlog.item[i];
            int nf = it.kind == X_FLOAT || it.kind == X_ANGLE ? 1 : 16;
            for (int k = 0; k < nf; k++) {
                if (nf == 16 && (k & 3) == 3)
                    continue;   // (the w lanes, as below)
                unsigned u;
                memcpy(&u, &it.v[k], 4);
                hx = (hx ^ u) * 16777619u;
            }
        }
        extra = hx;
        for (int i = 0; i < s.numCars; i++)
            if (s.cars[i].car)
                mixMat(s.cars[i].m);
        part[1] = h;
        for (int i = 0; i < s.numTraffic; i++)
            mixMat(s.traffic[i].m);
        part[2] = h;
    }
    mix(&g_worldTime, 4);
    const CVec4 *p0 = cam && s.numCars && s.cars[0].car ? (const CVec4 *)(s.cars[0].car + 0x40) : NULL;
    fprintf(stderr, "deburn3: state frame %lu steps %d time %.5f hash %08X cars %d traffic %d parts %08X %08X %08X "
            "car0 %.4f %.4f %.4f extra %08X %d\n", (unsigned long)PortFrameNumber(), g_frameCount, (double)g_worldTime, h,
            s.numCars, s.numTraffic, part[0], part[1], part[2],
            p0 ? (double)p0->x : 0.0, p0 ? (double)p0->y : 0.0, p0 ? (double)p0->z : 0.0, extra, nExtra);
    static bool s_verbose = getenv("B3_STATELOG_V") != NULL;   // every car's position too
    if (s_verbose && cam)
        for (int i = 0; i < s.numCars; i++)
            if (s.cars[i].car)
                fprintf(stderr, "deburn3:   car %d %.4f %.4f %.4f\n", i, (double)s.cars[i].m.row[3].x,
                        (double)s.cars[i].m.row[3].y, (double)s.cars[i].m.row[3].z);
    free(sp);
}

char *World() { return (char *)&g_world; }

// The race tasks this file knows how to interpolate: the single-player stage (CB3OnePlayerStage, g_game+0x2D430:
// races, Crash mode, Road Rage, Time Attack and their replays) and the split-screen stage
// (CB3TwoPlayerSplitScreenStage, g_game+0x2D5F8: its Render 0x20B30 updates both view cameras, g_viewCamera and
// g_viewCamera2, from their targets)
bool SplitScreen() { return (char *)g_game.current == (char *)&g_game + 0x2D5F8; }
bool RaceEligible()
{
    // (CB3Game::loading is set while a race runs: EntityMgr_LoadStep's "loaded" result, despite the name)
    if (g_game.mode != 5 || g_game.feLocalPlayer != -1)
        return false;
    if (SplitScreen()) {
        static int s_split = getenv("B3_INTERPSPLIT") ? atoi(getenv("B3_INTERPSPLIT")) : 1;   // 0: as agent 28
        return s_split && g_viewCamera.m_target != NULL && g_viewCamera2.m_target != NULL;
    }
    if ((char *)g_game.current != (char *)&g_game + 0x2D430)
        return false;
    return g_viewCamera.m_target != NULL;
}

void Capture(State &s)
{
    s.valid = true;
    s.camTarget = g_viewCamera.m_target;
    s.camPlacement = s.camTarget->m_placement;
    s.camFov = s.camTarget->m_fov;
    s.cam2Target = SplitScreen() ? g_viewCamera2.m_target : NULL;
    if (s.cam2Target) {
        s.cam2Placement = s.cam2Target->m_placement;
        s.cam2Fov = s.cam2Target->m_fov;
    }
    s.worldTime = g_worldTime;
    char *w = World();
    int n = *(int *)(w + 0x12B79C);
    if (n < 0) n = 0;
    if (n > kMaxCars) n = kMaxCars;
    s.numCars = n;
    for (int i = 0; i < n; i++) {
        CarState &c = s.cars[i];
        c.car = *(char **)(w + 0x12B7A8 + i * 4);
        if (!c.car)
            continue;
        memcpy(&c.m, c.car + 0x10, sizeof(Mat));
        memcpy(&c.alt, c.car + 0x1930, sizeof(Mat));
    }
    // the active traffic drivers: the bitmap +0x362E0 over the records at +0x127D0 (TrafficUpdate 0x1A20F0's walk:
    // 32 records a word, 31 from record 0xDE)
    char *tw = w + kWorldTraffic;
    s.numTraffic = 0;
    if (!*(int *)tw)
        return;
    char *rec = tw + 0x127D0;
    unsigned short word = 0;
    unsigned bits = *(unsigned *)(tw + 0x362E0);
    for (int base = 0; base < *(unsigned char *)(tw + 0x363AB); base += 0x20) {
        unsigned b = 1;
        int j = base >= 0xDE ? 0x1F : 0x20;
        do {
            if ((bits & b) && s.numTraffic < kMaxTraffic) {
                TrafficState &t = s.traffic[s.numTraffic++];
                t.rec = rec;
                memcpy(&t.m, rec + 0x70, sizeof(Mat));
            }
            b <<= 1;
            rec += 0x180;
        } while (--j);
        word++;
        bits = *(unsigned *)(tw + 0x362E0 + word * 4);
    }
}

// ---- interpolation ----
float Lerp(float a, float b, float t) { return a + (b - a) * t; }
float Dist2(const CVec4 &a, const CVec4 &b)
{
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}
const float kCut2 = 25.0f * 25.0f;   // a placement more than 25 m from the last is a cut (the fastest car: ~1.5 m a step)

// unit quaternion of a rotation matrix's rows (rows normalised first; column convention used both ways)
void QuatOf(const Mat &m, float q[4], float len[3])
{
    float r[3][3];
    for (int i = 0; i < 3; i++) {
        const CVec4 &v = m.row[i];
        float l = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
        len[i] = l;
        float inv = l > 1e-6f ? 1.0f / l : 0.0f;
        r[i][0] = v.x * inv;
        r[i][1] = v.y * inv;
        r[i][2] = v.z * inv;
    }
    float tr = r[0][0] + r[1][1] + r[2][2];
    if (tr > 0.0f) {
        float s = sqrtf(tr + 1.0f) * 2.0f;
        q[3] = 0.25f * s;
        q[0] = (r[2][1] - r[1][2]) / s;
        q[1] = (r[0][2] - r[2][0]) / s;
        q[2] = (r[1][0] - r[0][1]) / s;
    } else if (r[0][0] > r[1][1] && r[0][0] > r[2][2]) {
        float s = sqrtf(1.0f + r[0][0] - r[1][1] - r[2][2]) * 2.0f;
        q[3] = (r[2][1] - r[1][2]) / s;
        q[0] = 0.25f * s;
        q[1] = (r[0][1] + r[1][0]) / s;
        q[2] = (r[0][2] + r[2][0]) / s;
    } else if (r[1][1] > r[2][2]) {
        float s = sqrtf(1.0f + r[1][1] - r[0][0] - r[2][2]) * 2.0f;
        q[3] = (r[0][2] - r[2][0]) / s;
        q[0] = (r[0][1] + r[1][0]) / s;
        q[1] = 0.25f * s;
        q[2] = (r[1][2] + r[2][1]) / s;
    } else {
        float s = sqrtf(1.0f + r[2][2] - r[0][0] - r[1][1]) * 2.0f;
        q[3] = (r[1][0] - r[0][1]) / s;
        q[0] = (r[0][2] + r[2][0]) / s;
        q[1] = (r[1][2] + r[2][1]) / s;
        q[2] = 0.25f * s;
    }
}

// normalised lerp of two unit quaternions along the shorter way (the steps are small: nlerp is slerp to ~0.1%)
void Nlerp(const float a[4], const float b[4], float t, float out[4])
{
    float dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    float sb = dot < 0.0f ? -t : t;
    float sa = 1.0f - t, len = 0.0f;
    for (int i = 0; i < 4; i++) {
        out[i] = a[i] * sa + b[i] * sb;
        len += out[i] * out[i];
    }
    len = len > 1e-12f ? 1.0f / sqrtf(len) : 0.0f;
    for (int i = 0; i < 4; i++)
        out[i] *= len;
}

// a matrix between two placements: rotation by quaternion, row lengths and position linearly; the rows' w kept
void LerpMat(const Mat &a, const Mat &b, float t, Mat &out)
{
    float qa[4], qb[4], q[4], la[3], lb[3];
    QuatOf(a, qa, la);
    QuatOf(b, qb, lb);
    Nlerp(qa, qb, t, q);
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float r[3][3] = {
        {1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y - z * w), 2.0f * (x * z + y * w)},
        {2.0f * (x * y + z * w), 1.0f - 2.0f * (x * x + z * z), 2.0f * (y * z - x * w)},
        {2.0f * (x * z - y * w), 2.0f * (y * z + x * w), 1.0f - 2.0f * (x * x + y * y)},
    };
    for (int i = 0; i < 3; i++) {
        float l = Lerp(la[i], lb[i], t);
        out.row[i].x = r[i][0] * l;
        out.row[i].y = r[i][1] * l;
        out.row[i].z = r[i][2] * l;
        out.row[i].w = b.row[i].w;
    }
    out.row[3].x = Lerp(a.row[3].x, b.row[3].x, t);
    out.row[3].y = Lerp(a.row[3].y, b.row[3].y, t);
    out.row[3].z = Lerp(a.row[3].z, b.row[3].z, t);
    out.row[3].w = b.row[3].w;
}

// a matrix of S_n-1 and S_n, or S_n itself on a cut; true if it differs from S_n
bool MatBetween(const Mat &a, const Mat &b, float t, Mat &out)
{
    if (t >= 1.0f || Dist2(a.row[3], b.row[3]) > kCut2 || !memcmp(&a, &b, sizeof(Mat)))
        return false;
    LerpMat(a, b, t, out);
    return true;
}

const CarState *FindCar(const State &s, char *car)
{
    for (int i = 0; i < s.numCars; i++)
        if (s.cars[i].car == car)
            return &s.cars[i];
    return NULL;
}

void ApplyCamera(CViewTarget *pt, const CQuatPos &pp, float pf, CViewTarget *tg, const CQuatPos &cp, float cf, float t)
{
    if (pt != tg || !tg || Dist2(pp.pos, cp.pos) >= kCut2)
        return;
    const float *qa = &pp.rot.x, *qb = &cp.rot.x;
    float dot = qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3];
    if (fabsf(dot) <= 0.866f)   // under 60 degrees a step; more is a cut
        return;
    float q[4];
    Nlerp(qa, qb, t, q);
    tg->m_placement.rot.x = q[0];
    tg->m_placement.rot.y = q[1];
    tg->m_placement.rot.z = q[2];
    tg->m_placement.rot.w = q[3];
    tg->m_placement.pos.x = Lerp(pp.pos.x, cp.pos.x, t);
    tg->m_placement.pos.y = Lerp(pp.pos.y, cp.pos.y, t);
    tg->m_placement.pos.z = Lerp(pp.pos.z, cp.pos.z, t);
    tg->m_fov = Lerp(pf, cf, t);
}

// The rotation from a to b in a's own frame (rows normalised; b = d * a): its angle and unit axis
void RelRotation(const Mat &a, const Mat &b, float &angle, float axis[3])
{
    float ra[3][3], rb[3][3], d[3][3];
    for (int i = 0; i < 3; i++) {
        const CVec4 &va = a.row[i], &vb = b.row[i];
        float la = sqrtf(va.x * va.x + va.y * va.y + va.z * va.z), lb = sqrtf(vb.x * vb.x + vb.y * vb.y + vb.z * vb.z);
        la = la > 1e-6f ? 1.0f / la : 0.0f;
        lb = lb > 1e-6f ? 1.0f / lb : 0.0f;
        ra[i][0] = va.x * la; ra[i][1] = va.y * la; ra[i][2] = va.z * la;
        rb[i][0] = vb.x * lb; rb[i][1] = vb.y * lb; rb[i][2] = vb.z * lb;
    }
    for (int i = 0; i < 3; i++)          // d = b * a^T
        for (int j = 0; j < 3; j++)
            d[i][j] = rb[i][0] * ra[j][0] + rb[i][1] * ra[j][1] + rb[i][2] * ra[j][2];
    float c = (d[0][0] + d[1][1] + d[2][2] - 1.0f) * 0.5f;
    c = c > 1.0f ? 1.0f : c < -1.0f ? -1.0f : c;
    angle = acosf(c);
    float x = d[1][2] - d[2][1], y = d[2][0] - d[0][2], z = d[0][1] - d[1][0];
    float l = sqrtf(x * x + y * y + z * z);
    l = l > 1e-9f ? 1.0f / l : 0.0f;
    axis[0] = x * l; axis[1] = y * l; axis[2] = z * l;
}

// A wheel step that turns more than ~135 degrees: the shorter way is no longer the wheel's way. The turn the spin
// rate predicts for the period picks the full turns to add (about the local x axis, the axle: RenderTraffic's spin
// is a rotation about g_axisX too); pc-port.md "High refresh rate: the rest".
const float kPi = 3.14159265f;
// The spin rate (rad/s) turns the even wheels (left) about +x in RelRotation's convention, the odd ones (right,
// mirrored) about -x: B3_INTERPWHEEL logs at 112 mph, turn 174.65 deg about +x for wheel 0 and 174.61 about -x for
// wheel 1 at a spin of 182.9 rad/s x 1/60 s = 174.6 deg (RenderTraffic's spinA / spinB = -angle likewise).
double s_stepTime = 1.0 / 60.0;  // the game time S_n-1 to S_n stands for (its steps of 1/60 s)

void ApplyWheel(const XItem &p, const XItem &c, int wheel, float t, Mat &out)
{
    const Mat &a = *(const Mat *)p.v, &b = *(const Mat *)c.v;
    LerpMat(a, b, t, out);
    float sign = (wheel & 1) ? -1.0f : 1.0f;
    float expect = sign * 0.5f * (p.aux + c.aux) * (float)s_stepTime;   // signed turn about +x
    // a rate that did not change over the step is not the wheel's (the crash physics leaves it as it was when the car
    // left the road: 122.457 rad/s for 30 steps while the wheel turned 6-20 degrees a step)
    if (fabsf(expect) < 0.75f * kPi || p.aux == c.aux)
        return;
    float angle, axis[3];
    RelRotation(a, b, angle, axis);
    if (fabsf(axis[0]) < 0.9f)
        return;                      // not a spin about the axle
    float shortest = axis[0] > 0.0f ? angle : -angle;
    float k = floorf((expect - shortest) / (2.0f * kPi) + 0.5f);
    float extra = k * 2.0f * kPi * t;
    if (extra == 0.0f)
        return;
    float cs = cosf(extra), sn = sinf(extra);
    CVec4 r1 = out.row[1], r2 = out.row[2];
    out.row[1].x = cs * r1.x + sn * r2.x; out.row[1].y = cs * r1.y + sn * r2.y; out.row[1].z = cs * r1.z + sn * r2.z;
    out.row[2].x = cs * r2.x - sn * r1.x; out.row[2].y = cs * r2.y - sn * r1.y; out.row[2].z = cs * r2.z - sn * r1.z;
}

void ApplyExtras(float t)
{
    const XList &cur = *s_xCur, &prev = *s_xPrev;
    s_xApplied = 0;
    static bool s_off = getenv("B3_INTERPX") && atoi(getenv("B3_INTERPX")) == 0;   // a test aid: agent 28's set only
    if (s_off)
        return;
    for (int i = 0; i < cur.n; i++) {
        const XItem &c = cur.item[i];
        int j = XFind(prev, s_xIndex, c.addr);
        if (j < 0)
            continue;
        const XItem &p = prev.item[j];
        if (p.kind != c.kind || p.guard != c.guard)
            continue;
        switch (c.kind) {
        case X_RIGID: {
            Mat m;
            if (!MatBetween(*(const Mat *)p.v, *(const Mat *)c.v, t, m))
                continue;
            memcpy(c.addr, &m, sizeof(Mat));
            break;
        }
        case X_WHEEL: {
            const Mat &a = *(const Mat *)p.v, &b = *(const Mat *)c.v;
            if (Dist2(a.row[3], b.row[3]) > kCut2 || !memcmp(&a, &b, sizeof(Mat)))
                continue;
            Mat m;
            ApplyWheel(p, c, (int)(c.guard >> 16) & 7, t, m);
            memcpy(c.addr, &m, sizeof(Mat));
            break;
        }
        case X_LINEAR: {
            if (!memcmp(p.v, c.v, sizeof(Mat)))
                continue;
            float m[16];
            for (int k = 0; k < 16; k++)
                m[k] = Lerp(p.v[k], c.v[k], t);
            memcpy(c.addr, m, sizeof(m));
            break;
        }
        case X_FLOAT: {
            float d = c.v[0] - p.v[0];
            if (d == 0.0f || !(fabsf(d) < c.aux))
                continue;
            float v = p.v[0] + d * t;
            memcpy(c.addr, &v, 4);
            break;
        }
        case X_ANGLE: {
            float d = c.v[0] - p.v[0];
            if (d == 0.0f || !(fabsf(d) < 1000.0f))
                continue;
            d = fmodf(d, 2.0f * kPi);
            if (d > kPi) d -= 2.0f * kPi;
            if (d < -kPi) d += 2.0f * kPi;
            float v = c.v[0] - d * (1.0f - t);
            memcpy(c.addr, &v, 4);
            break;
        }
        }
        s_xApplied++;
    }
}

void RestoreExtras()
{
    const XList &cur = *s_xCur;
    for (int i = 0; i < cur.n; i++) {
        const XItem &c = cur.item[i];
        memcpy(c.addr, c.v, c.kind == X_FLOAT || c.kind == X_ANGLE ? 4 : sizeof(Mat));
    }
}

// $B3_INTERPWHEEL=1 (with B3_INTERPLOG's frames): car 0's wheels, the turn between S_n-1 and S_n and the spin rate
void WheelLog()
{
    static bool s_on = getenv("B3_INTERPWHEEL") != NULL;
    unsigned long f = PortFrameNumber();
    if (!s_on || f < s_log0 || f > s_log1 || !s_cur.numCars || !s_cur.cars[0].car)
        return;
    char *B = s_cur.cars[0].car + 0x90;
    for (int i = 0; i < s_xCur->n; i++) {
        const XItem &c = s_xCur->item[i];
        if (c.kind != X_WHEEL || c.addr < B || c.addr >= B + 0x180)
            continue;
        int j = XFind(*s_xPrev, s_xIndex, c.addr);
        if (j < 0)
            continue;
        const XItem &p = s_xPrev->item[j];
        float angle, axis[3], mid, maxis[3];
        RelRotation(*(const Mat *)p.v, *(const Mat *)c.v, angle, axis);
        Mat m;   // the picture at alpha 0.5: half the turn, the spin's way
        ApplyWheel(p, c, (int)(c.guard >> 16) & 7, 0.5f, m);
        RelRotation(*(const Mat *)p.v, m, mid, maxis);
        fprintf(stderr, "deburn3: wheel frame %lu wheel %d turn %.2f deg axis %.3f %.3f %.3f spin %.3f rad/s x step "
                "%.2f deg; at alpha 0.5 %.2f deg about %.3f\n", f, (int)((c.addr - B) / 0x40), angle * 57.29578f,
                axis[0], axis[1], axis[2], c.aux, c.aux * s_stepTime * 57.29578, mid * 57.29578f, maxis[0]);
    }
}

// The traffic lists are in record order in both states: a merge walk pairs them.
void Apply(float t)
{
    if (!s_prev.valid || !s_cur.valid)
        return;
    s_applied = true;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    // the world clock (render-side animations: texture scrolls, flashes)
    if (s_cur.worldTime >= s_prev.worldTime && s_cur.worldTime - s_prev.worldTime < 0.1f)
        g_worldTime = Lerp(s_prev.worldTime, s_cur.worldTime, t);
    // the camera(s): the target's placement (quaternion and position) and field of view
    ApplyCamera(s_prev.camTarget, s_prev.camPlacement, s_prev.camFov, s_cur.camTarget, s_cur.camPlacement,
                s_cur.camFov, t);
    if (s_cur.cam2Target)
        ApplyCamera(s_prev.cam2Target, s_prev.cam2Placement, s_prev.cam2Fov, s_cur.cam2Target, s_cur.cam2Placement,
                    s_cur.cam2Fov, t);
    ApplyExtras(t);
    for (int i = 0; i < s_cur.numCars; i++) {
        const CarState &c = s_cur.cars[i];
        const CarState *p = c.car ? FindCar(s_prev, c.car) : NULL;
        if (!p)
            continue;
        Mat m;
        if (MatBetween(p->m, c.m, t, m))
            memcpy(c.car + 0x10, &m, sizeof(Mat));
        if (MatBetween(p->alt, c.alt, t, m))
            memcpy(c.car + 0x1930, &m, sizeof(Mat));
    }
    int j = 0;
    for (int i = 0; i < s_cur.numTraffic; i++) {
        const TrafficState &c = s_cur.traffic[i];
        while (j < s_prev.numTraffic && s_prev.traffic[j].rec < c.rec)
            j++;
        if (j >= s_prev.numTraffic)
            break;
        if (s_prev.traffic[j].rec != c.rec)
            continue;
        Mat m;
        if (MatBetween(s_prev.traffic[j].m, c.m, t, m))
            memcpy(c.rec + 0x70, &m, sizeof(Mat));
    }
}

// S_n back into the live objects
void Restore()
{
    if (!s_applied)
        return;
    s_applied = false;
    g_worldTime = s_cur.worldTime;
    if (CViewTarget *tg = s_cur.camTarget) {
        tg->m_placement = s_cur.camPlacement;
        tg->m_fov = s_cur.camFov;
    }
    if (CViewTarget *tg = s_cur.cam2Target) {
        tg->m_placement = s_cur.cam2Placement;
        tg->m_fov = s_cur.cam2Fov;
    }
    RestoreExtras();
    for (int i = 0; i < s_cur.numCars; i++) {
        const CarState &c = s_cur.cars[i];
        if (!c.car)
            continue;
        memcpy(c.car + 0x10, &c.m, sizeof(Mat));
        memcpy(c.car + 0x1930, &c.alt, sizeof(Mat));
    }
    for (int i = 0; i < s_cur.numTraffic; i++)
        memcpy(s_cur.traffic[i].rec + 0x70, &s_cur.traffic[i].m, sizeof(Mat));
}

// The time this frame's steps stand for: a step per vertical blank at the console's rate (59.94 Hz, or the frame
// limiter's): one, two in the 30 Hz mode, more when the game's timer catches up with a late host
double SimPeriod(int steps)
{
    double hz = PortSettingsGet().fps;
    if (hz <= 0.0 || PortVirtualClock())
        hz = 59.94;
    return (steps > 0 ? steps : (int)PortBlanksPerSwap()) / hz;
}

float AlphaAt(double now)
{
    double span = s_simEnd - s_simStart;
    double a = span > 0.0 ? (now - s_simStart) / span : 1.0;
    return a < 0.0 ? 0.0f : a > 1.0 ? 1.0f : (float)a;
}

void LogPresent(float alpha, bool extra)
{
    unsigned long f = PortFrameNumber();
    if (f < s_log0 || f > s_log1)
        return;
    const CQuatPos &cp = g_viewCamera.m_target ? g_viewCamera.m_target->m_placement : s_cur.camPlacement;
    const char *car0 = s_cur.numCars ? s_cur.cars[0].car : NULL;
    const CVec4 *cpos = car0 ? (const CVec4 *)(car0 + 0x40) : NULL;
    fprintf(stderr, "deburn3: interp frame %lu present %lu %s alpha %.4f t %.5f cam %.4f %.4f %.4f car0 %.4f %.4f %.4f\n",
            f, (unsigned long)PortPresentNumber(), extra ? "extra" : s_extrasThisFrame ? "game (not presented)" : "game",
            alpha, (double)g_worldTime,
            (double)cp.pos.x, (double)cp.pos.y, (double)cp.pos.z, cpos ? (double)cpos->x : 0.0,
            cpos ? (double)cpos->y : 0.0, cpos ? (double)cpos->z : 0.0);
    // the first flow car and detached part of the list as drawn, car 0's wheel 0 (its row 1), the effects clock
    const XItem *flow = NULL, *part = NULL;
    for (int i = 0; i < s_xCur->n && (!flow || !part); i++) {
        const XItem &it = s_xCur->item[i];
        if (it.tag == 1 && !flow)
            flow = &it;
        if (it.tag == 2 && !part)
            part = &it;
    }
    const float *fp = flow ? (const float *)(flow->addr + 0x30) : NULL, *pp = part ? (const float *)(part->addr + 0x30) : NULL;
    const float *w0 = car0 ? (const float *)(car0 + 0x90 + 0x10) : NULL;
    fprintf(stderr, "deburn3: interp frame %lu present %lu x flow %.4f %.4f %.4f part %.4f %.4f %.4f wheel0 %.4f %.4f "
            "%.4f fxclock %.5f\n", f, (unsigned long)PortPresentNumber(), fp ? fp[0] : 0.0f, fp ? fp[1] : 0.0f,
            fp ? fp[2] : 0.0f, pp ? pp[0] : 0.0f, pp ? pp[1] : 0.0f, pp ? pp[2] : 0.0f, w0 ? w0[0] : 0.0f,
            w0 ? w0[1] : 0.0f, w0 ? w0[2] : 0.0f, *(const float *)(0x5A9A00 + 0x64578));
}

// $B3_INTERPDIFF: the dwords of [lo, hi) that differ from `before` (a copy of that range), in runs
void DiffReport(const unsigned *before, size_t kDataLo, size_t kDataHi)
{
    const unsigned *now = (const unsigned *)kDataLo;
    size_t n = (kDataHi - kDataLo) / 4, runs = 0, words = 0;
    for (size_t i = 0; i < n;) {
        if (before[i] == now[i]) {
            i++;
            continue;
        }
        size_t j = i, last = i;
        while (j < n && j - last < 8) {   // runs joined over gaps of up to 7 dwords
            if (before[j] != now[j]) {
                last = j;
                words++;
            }
            j++;
        }
        fprintf(stderr, "deburn3: interp diff 0x%08X..0x%08X (%u bytes)\n", (unsigned)(kDataLo + i * 4),
                (unsigned)(kDataLo + last * 4 + 4), (unsigned)((last - i + 1) * 4));
        runs++;
        i = last + 1;
    }
    fprintf(stderr, "deburn3: interp diff: %u dwords changed in %u runs by the extra frames of frame %lu\n",
            (unsigned)words, (unsigned)runs, (unsigned long)PortFrameNumber());
}

// What the extra frames' renders change in the game's data and is put back after them (pc-port.md "High refresh
// rate": B3_INTERPDIFF=1 listed every changed dword of .data / .bss over a race start). Only render-side state that
// accumulates from one render to the next, so that the game's own render continues from what it left last frame:
// the EA Trax panel's clock, the sun flare's fades, the particle list, the HUD's boost pips and icon flags, the
// boost blur view, the texture animation ticks, the flare quad / sun / projection, the spark trails' camera history
// and stamps, the light volume, the effects manager (timer, spark / streak / trail pools), the name tags' range.
// Not put back:
//   - what every render recomputes from the state it draws (the views and the camera blocks, the cars' and traffic
//     cars' light samples and world sections, the world streams' visibility): the game's own render writes them
//     again from S_n;
//   - the render APIs' caches (RenderWare's render-state copy 0x41AA70, the 2D batch state, g_rsDefault93, the
//     model blur state, the vertex scratch buffers), which must stay coherent with the port's D3D state;
//   - anything another thread writes: the game's DVD I/O thread (DvdIoThread, src/cg1/fs/filedevice.cpp) completes
//     reads into g_dvdDevice 0x3F9040, the music player and the world streams while the extra frames draw. Putting
//     the whole range back reverted those and broke the music stream (a crash in the WMA decoder within 600 frames).
const size_t kSnapLo = 0x3B2360, kSnapHi = 0x759000;
const struct { size_t lo, hi; } kPutBack[] = {
    {0x45BB00, 0x45BB20},   // g_eaTraxDisplay: its clock and slide
    {0x45D120, 0x45D1A0},   // the sun flare's width / size / behind / aspect / fov, g_trailsPassB
    {0x45D4C0, 0x45ED80},   // g_fxListParticles (SFxParticle[], 0x30 each)
    {0x4631D0, 0x463600},   // g_boostPipTex: the HUD's boost pips
    {0x466E70, 0x466F40},   // g_feIconFlags
    {0x4D6340, 0x4D63D0},   // g_boostEffectView (g_graphicsManager+0x1D0)
    {0x4D63E0, 0x4D6470},   // g_boostEffectView2 (split screen's second view)
    {0x4D6850, 0x4D69C0},   // g_texAnimTick ..
    {0x4D9190, 0x4D9410},   // g_flareQuad, g_flareSunA / B, g_flareProjX
    {0x5492B0, 0x549DF0},   // g_trailCamHist (both views: split screen's second at 0x549850), g_fxStamps
    {0x549E50, 0x549F30},   // g_lightVolume
    {0x5A9A00, 0x60E000},   // g_effectsManager (timer, pools)
    {0x60E680, 0x60E6B0},   // g_tagRangeB
    {0x7547A0, 0x7547A4},   // g_compositeParity (flips per render in split screen)
};
unsigned *s_snap;
size_t s_restored;               // dwords put back after the last frame's extra frames

void Snapshot()
{
    if (!s_snap)
        s_snap = (unsigned *)malloc(kSnapHi - kSnapLo);
    if (!s_snap)
        return;
    if (s_diffFrame) {   // the whole range, for the B3_INTERPDIFF report
        memcpy(s_snap, (const void *)kSnapLo, kSnapHi - kSnapLo);
        return;
    }
    for (const auto &r : kPutBack)
        memcpy(s_snap + (r.lo - kSnapLo) / 4, (const void *)r.lo, r.hi - r.lo);
}

void PutBack()
{
    if (!s_snap)
        return;
    if (s_diffFrame && (PortFrameNumber() == s_diffFrame || s_diffFrame == 1))   // 1: every frame
        DiffReport(s_snap, kSnapLo, kSnapHi);
    s_restored = 0;
    for (const auto &r : kPutBack) {
        unsigned *now = (unsigned *)r.lo;
        const unsigned *was = s_snap + (r.lo - kSnapLo) / 4;
        for (size_t i = 0, n = (r.hi - r.lo) / 4; i < n; i++)
            if (now[i] != was[i]) {
                now[i] = was[i];
                s_restored++;
            }
    }
}

// The frames presented for this simulation period [start, end), drawn before the game's own frame. Each shows the
// state of the time it will be on screen, one period late: S_n-1 + alpha (S_n - S_n-1), alpha = (t - start) / period,
// so the picture moves at a constant rate through the period boundaries. The game's own frame (S_n exactly, the
// state the option-off game draws) is then drawn but not presented (device.cpp), unless no extra frame fitted in the
// period (a host too slow for the rate): then it is presented as the period's one frame.
//   virtual clock: present p is on screen from p / rate: one at each such time in the period;
//   real clock, VSync: a present appears at the next refresh: t = now + 1 / rate while that is in the period;
//   real clock, no VSync: the rate's grid from the period's start (waits for each time).
void DrawExtras()
{
    s_extrasThisFrame = 0;
    double rate = PortInterpRateHz();
    if (rate <= 0.0)
        return;
    double slot = 1.0 / rate;
    bool virt = PortVirtualClock(), vsync = PortSettingsGet().vsync;
    bool snapped = false;
    for (int k = 0; k < 64; k++) {
        double t;
        if (virt) {
            t = PortPresentClock();
            if (t >= s_simEnd - 1e-9)
                break;
        } else if (vsync) {
            t = PortPresentClock() + slot;
            if (t >= s_simEnd)
                break;
        } else {
            // the rate's grid runs on across periods (restarted after a stall)
            if (s_gridNext < s_simStart - slot || s_gridNext > s_simEnd + slot)
                s_gridNext = s_simStart;
            t = s_gridNext;
            if (t >= s_simEnd - 0.1 * slot)
                break;
            PortPresentWaitUntil(t);
            s_gridNext += slot;
        }
        s_extrasThisFrame++;
        if (!snapped) {
            Snapshot();
            snapped = true;
        }
        float alpha = AlphaAt(t);
        auto a0 = std::chrono::steady_clock::now();
        Apply(alpha);
        auto a1 = std::chrono::steady_clock::now();
        s_frameDt = g_game.frameDt;
        g_game.frameDt = 0.0f;   // the render-side histories (spark trails) decay by the frame time once a frame
        s_extra = true;
        s_extraCount++;
        LogPresent(alpha, true);
        static int s_noRender = getenv("B3_INTERPNORENDER") ? atoi(getenv("B3_INTERPNORENDER")) : -1;
        if (s_noRender >= 0)
            Sleep(s_noRender);   // a test aid: the extra frame's time without its render
        else
            PortRenderOnlyFrame();
        auto a2 = std::chrono::steady_clock::now();
        s_extra = false;
        g_game.frameDt = s_frameDt;
        Restore();
        auto a3 = std::chrono::steady_clock::now();
        s_tApply += std::chrono::duration<double>(a1 - a0).count() + std::chrono::duration<double>(a3 - a2).count();
        s_tRender += std::chrono::duration<double>(a2 - a1).count();
        s_nTimed++;
    }
    static bool s_noPutBack = getenv("B3_INTERPNOPUTBACK") != NULL;   // a test aid
    if (snapped && !s_noPutBack)
        PutBack();
    static bool s_debug = getenv("B3_INTERPDEBUG") != NULL;
    if (s_debug && PortFrameNumber() % 300 == 0) {
        fprintf(stderr, "deburn3: interp frame %lu: %u dwords of game data put back after the extra frames; %d items "
                "(%lu interpolated)%s\n", (unsigned long)PortFrameNumber(), (unsigned)s_restored, s_xCur->n,
                s_xApplied, s_xCur->full ? " LIST FULL" : "");
        // CPU per extra frame since the last line: the render (RenderCurrent + the tail, the D3D translation, the
        // backend), the interpolation itself (Apply + Restore), and the per simulation frame capture
        if (s_nTimed)
            fprintf(stderr, "deburn3: interp cost: %lu extra frames, render %.3f ms, apply+restore %.1f us each; capture "
                    "%.1f us per simulation frame\n", s_nTimed, s_tRender * 1e3 / s_nTimed, s_tApply * 1e6 / s_nTimed,
                    s_tCapture * 1e6 / 300.0);
        s_nTimed = 0;
        s_tRender = s_tApply = s_tCapture = 0.0;
    }
}

}  // namespace

double PortInterpRateHz()
{
    float r = PortSettingsGet().frameRate;
    if (r == 0.0f)
        return 0.0;
    if (r < 0.0f) {   // the display's refresh rate (headless and virtual-clock runs: 144)
        float d = PortVirtualClock() ? 0.0f : PortDisplayRefreshHz();
        r = d > 0.0f ? d : 144.0f;
    }
    return r > 61.0f ? r : 0.0;   // not above the simulation's rate: nothing to interpolate
}

bool PortKeep60Hz() { return PortSettingsGet().crash60; }

// port/src/frontend/widgets/C_vt_003AB5C0.cpp: the 30 Hz mode's flag as that widget's frame-time doubling sees it
bool PortWidget30Hz() { return g_race2E1EE && !PortKeep60Hz(); }

bool PortInterpPacing() { return s_frameActive; }
bool PortInterpExtraFrame() { return s_extra; }

// The real CFrameTimer::Update (the original is CFrameTimer::Update_Xbox, port/src/cg1/timer/timer.cpp).
int CFrameTimer::Update(int minFrames, int maxFrames)
{
    CFrameTimer *gameTimer = (CFrameTimer *)((char *)&g_game + 0x2E198);
    if (this != gameTimer)
        return PortFrameTimerUpdateXbox(this, minFrames, maxFrames);
    // the 30 Hz mode kept at 60 Hz: the next frame takes one step (the mode's (2, 8) is the same timer at half rate)
    if (PortKeep60Hz() && minFrames == 2 && maxFrames == 8) {
        minFrames = 1;
        maxFrames = 4;
    }
    int frames = PortFrameTimerUpdateXbox(this, minFrames, maxFrames);
    // CB3Game::Update case 5: the steps of this frame are done, its render follows
    ParseEnv();
    StateLog();
    bool on = PortInterpRateHz() > 0.0 && RaceEligible();
    static bool s_debug = getenv("B3_INTERPDEBUG") != NULL;
    if (s_debug && PortFrameNumber() % 300 == 0)
        fprintf(stderr, "deburn3: interp check frame %lu rate %.1f mode %d state %d loading %d local %d current +0x%X "
                "target %p\n", (unsigned long)PortFrameNumber(), PortInterpRateHz(), g_game.mode, g_game.state,
                (int)g_game.loading, g_game.feLocalPlayer, (unsigned)((char *)g_game.current - (char *)&g_game),
                (void *)g_viewCamera.m_target);
    static bool s_wasOn;
    if (on != s_wasOn) {
        s_wasOn = on;
        fprintf(stderr, "deburn3: interp %s at frame %lu (%.1f Hz; %lu extra frames so far)\n", on ? "on" : "off",
                (unsigned long)PortFrameNumber(), PortInterpRateHz(), (unsigned long)s_extraCount);
    }
    if (!on) {
        s_prev.valid = s_cur.valid = false;
        s_xPrev->n = s_xCur->n = 0;
        s_scheduled = false;
        s_frameActive = false;
        return frames;
    }
    int steps = g_frameCount - s_lastFrameCount;
    s_lastFrameCount = g_frameCount;
    auto c0 = std::chrono::steady_clock::now();
    if (steps != 0 && s_cur.valid) {
        s_prev = s_cur;
        Capture(s_cur);
        std::swap(s_xPrev, s_xCur);
        CaptureExtras(*s_xCur);
    } else {
        Capture(s_cur);      // paused or the first frame: no motion
        s_prev = s_cur;
        CaptureExtras(*s_xCur);
        s_xPrev->n = 0;
    }
    XSortPrev();
    s_stepTime = (steps > 0 ? steps : 1) / 60.0;
    if (s_debug) {
        static int s_last = -1;
        int key = s_xCur->nFlow | s_xCur->nParts << 8 | s_xCur->nSkinned << 16;
        if (key != s_last) {
            s_last = key;
            fprintf(stderr, "deburn3: interp frame %lu (t %.3f): %d flow cars, %d detached parts in flight, %d skinned "
                    "models, %d items\n", (unsigned long)PortFrameNumber(), (double)g_worldTime, s_xCur->nFlow,
                    s_xCur->nParts, s_xCur->nSkinned, s_xCur->n);
        }
    }
    s_tCapture += std::chrono::duration<double>(std::chrono::steady_clock::now() - c0).count();
    WheelLog();
    double now = PortPresentClock(), period = SimPeriod(steps);
    if (!s_scheduled || now > s_simEnd + period || now < s_simEnd - period)
        s_simStart = now;    // the first interpolated frame, or late by more than a frame: a new schedule
    else
        s_simStart = s_simEnd;
    s_simEnd = s_simStart + period;
    s_scheduled = true;
    s_frameActive = true;
    DrawExtras();
    return frames;
}

// After the game's own Swap (RwCameraSetup, port/rw/bacamera.cpp): the race frame is over.
void PortInterpAfterShow(int camera, int dev, int flags)
{
    (void)camera; (void)dev; (void)flags;
    if (!s_frameActive)
        return;
    LogPresent(1.0f, false);
    s_frameActive = false;
}

// device.cpp: when the game's own frame of an interpolated race frame is done (without VSync, the real clock: the
// end of its simulation period, so the next steps start on time; 0 = at once)
double PortInterpTrueFrameAt()
{
    if (!s_frameActive || PortVirtualClock() || PortSettingsGet().vsync)
        return 0.0;
    return s_simEnd;
}

// device.cpp: the game's own frame of an interpolated race frame is drawn but not presented (its period's extra
// frames were)
bool PortInterpHideTrueFrame() { return s_frameActive && s_extrasThisFrame > 0 && !s_extra; }
