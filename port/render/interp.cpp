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
// Not interpolated: particles, sparks, smoke, skid marks, debris and crash parts in world space (they keep the
// simulation's 60 Hz), the wheels' spin, the HUD (its own animation is per step), split screen and online races.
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
    float worldTime;
    int numCars;
    CarState cars[kMaxCars];
    int numTraffic;
    TrafficState traffic[kMaxTraffic];
};
State s_prev, s_cur;
int s_lastFrameCount;            // g_frameCount at the last capture (the steps of a frame = its change)
bool s_frameActive;              // this race frame is interpolated (set by the timer hook, cleared after the Swap)
bool s_extra;                    // an extra frame is being drawn
bool s_applied;                  // the live objects hold interpolated values (S_n is in s_cur)
double s_simStart, s_simEnd;     // the present-clock times of this simulation frame and of the next
bool s_scheduled;
float s_frameDt;                 // g_raceFrameTime around an extra frame
unsigned long s_extraCount;      // extra frames drawn (the interp on / off log lines)
int s_extrasThisFrame;           // extra frames presented in this simulation period
double s_gridNext;               // real clock without VSync: the next present time on the rate's grid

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
    if (cam) {
        Capture(s);
        mix(&s.camPlacement.rot, 16);
        mix(&s.camPlacement.pos, 12);
        part[0] = h;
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
            "car0 %.4f %.4f %.4f\n", (unsigned long)PortFrameNumber(), g_frameCount, (double)g_worldTime, h, s.numCars,
            s.numTraffic, part[0], part[1], part[2],
            p0 ? (double)p0->x : 0.0, p0 ? (double)p0->y : 0.0, p0 ? (double)p0->z : 0.0);
    static bool s_verbose = getenv("B3_STATELOG_V") != NULL;   // every car's position too
    if (s_verbose && cam)
        for (int i = 0; i < s.numCars; i++)
            if (s.cars[i].car)
                fprintf(stderr, "deburn3:   car %d %.4f %.4f %.4f\n", i, (double)s.cars[i].m.row[3].x,
                        (double)s.cars[i].m.row[3].y, (double)s.cars[i].m.row[3].z);
    free(sp);
}

char *World() { return (char *)&g_world; }

// The race task this file knows how to interpolate: the single-player stage (CB3OnePlayerStage, g_game+0x2D430:
// races, Crash mode, Road Rage, Time Attack and their replays)
bool RaceEligible()
{
    // (CB3Game::loading is set while a race runs: EntityMgr_LoadStep's "loaded" result, despite the name)
    if (g_game.mode != 5 || g_game.feLocalPlayer != -1)
        return false;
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
    // the camera: its target's placement (quaternion and position) and field of view
    if (s_prev.camTarget == s_cur.camTarget && Dist2(s_prev.camPlacement.pos, s_cur.camPlacement.pos) < kCut2) {
        const float *qa = &s_prev.camPlacement.rot.x, *qb = &s_cur.camPlacement.rot.x;
        float dot = qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3];
        if (fabsf(dot) > 0.866f) {   // under 60 degrees a step; more is a cut
            CViewTarget *tg = s_cur.camTarget;
            float q[4];
            Nlerp(qa, qb, t, q);
            tg->m_placement.rot.x = q[0];
            tg->m_placement.rot.y = q[1];
            tg->m_placement.rot.z = q[2];
            tg->m_placement.rot.w = q[3];
            tg->m_placement.pos.x = Lerp(s_prev.camPlacement.pos.x, s_cur.camPlacement.pos.x, t);
            tg->m_placement.pos.y = Lerp(s_prev.camPlacement.pos.y, s_cur.camPlacement.pos.y, t);
            tg->m_placement.pos.z = Lerp(s_prev.camPlacement.pos.z, s_cur.camPlacement.pos.z, t);
            tg->m_fov = Lerp(s_prev.camFov, s_cur.camFov, t);
        }
    }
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
    {0x4D6850, 0x4D69C0},   // g_texAnimTick ..
    {0x4D9190, 0x4D9410},   // g_flareQuad, g_flareSunA / B, g_flareProjX
    {0x5492B0, 0x549850},   // g_trailCamHist, g_fxStamps
    {0x549E50, 0x549F30},   // g_lightVolume
    {0x5A9A00, 0x60E000},   // g_effectsManager (timer, pools)
    {0x60E680, 0x60E6B0},   // g_tagRangeB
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
        Apply(alpha);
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
        s_extra = false;
        g_game.frameDt = s_frameDt;
        Restore();
    }
    static bool s_noPutBack = getenv("B3_INTERPNOPUTBACK") != NULL;   // a test aid
    if (snapped && !s_noPutBack)
        PutBack();
    static bool s_debug = getenv("B3_INTERPDEBUG") != NULL;
    if (s_debug && PortFrameNumber() % 300 == 0)
        fprintf(stderr, "deburn3: interp frame %lu: %u dwords of game data put back after the extra frames\n",
                (unsigned long)PortFrameNumber(), (unsigned)s_restored);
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
        s_scheduled = false;
        s_frameActive = false;
        return frames;
    }
    int steps = g_frameCount - s_lastFrameCount;
    s_lastFrameCount = g_frameCount;
    if (steps != 0 && s_cur.valid) {
        s_prev = s_cur;
        Capture(s_cur);
    } else {
        Capture(s_cur);      // paused or the first frame: no motion
        s_prev = s_cur;
    }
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
