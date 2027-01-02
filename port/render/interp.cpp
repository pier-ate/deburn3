// PC port: high refresh rate presentation with interpolated frames (port/include/port/interp.h; docs/research/pc-port.md
// "High refresh rate").
//
// The split the game's own frame gives (CB3Game::Update 0x165F0, case 5): UpdatePreSimulation, the simulation steps
// (input poll, the task's Update: cars, camera, traffic, effects), FrameService (sound, the player flows' Tick),
// CFrameTimer::Update (how many steps the next frame takes), then RenderCurrent (the task's Render: the camera's
// RenderWare frame from its target's placement, the world, the cars, the HUD) and the frame's tail ending in the Swap
// (PortShowRaster).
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
// Agent 34 added the 2D: the HUD's and the front end's sprite-view nodes (frames and sprites: pos, size, colour;
// CaptureUi), the widget objects' animated floats (kRanges: timers, fades, slides, read at draw time), the game clock
// g_timeNow, and the front end itself (FrontEndEligible: the menus run as a task in case 5 too, so this hook sits
// between their steps and their render; the car-pick screens' orbiting lobby camera, CViewCamera::Update rebuilt per
// extra frame) (pc-port.md "The HUD and the front end at the display rate").
// Not interpolated: the ribbons' newest segments (light streaks, spark streaks, scrapes, skids), online races, the
// in-race pause menu, loading screens and the movies' own frames (pc-port.md "High refresh rate: the rest" and
// agent 34's section).
#include "core/matrix.h"
#include "cg1/frametimer.h"
#include "cg1/raceclock.h"
#include "cg1/viewcamera.h"
#include "game/b3game.h"
#include "app/racetask.h"
#include "app/appstate.h"
#include "world/entitymgr.h"
#include "fx/screenflash.h"
#include "frontend/carousel.h"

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
extern "C" unsigned long D3D__RenderState[];                                       // port/include/xbox/xd3d8.h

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
    // agent 34: the 2D library's scene (the race HUD, the front end's widgets): each node's own rectangle and colour
    X_UIFRAME,   // a CGt2dFrame (pos, size, colour: 8 floats), the parents of sprites (widget roots, slide-ins)
    X_UISPRITE,  // a sprite node of a pool record (pos, size, colour + its 6 dwords of draw data at +0x20, kept S_n)
    X_RANGE,     // a float of a widget object (kRanges) that a step changed: v[1] = S_n-1, v[0] = S_n, v[2] as written
};
// The bytes an item holds (and Restore writes back). v[14], v[15] of the UI kinds: the parent frame's saved size at
// the capture (resolved units per node unit: the jump test).
size_t KindBytes(unsigned char kind)
{
    switch (kind) {
    case X_FLOAT: case X_ANGLE: case X_RANGE: return 4;
    case X_UIFRAME: return 32;
    case X_UISPRITE: return 56;
    default: return 64;
    }
}
struct XItem {
    char *addr;
    char *key;               // what pairs it with S_n-1's item: its address, or for a carousel's sprite its row (KeyCarousel)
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
    int nUi;                         // 2D sprite nodes (agent 34)
    int nRange;                      // widget floats a step changed (agent 34)
    XItem item[6144];
};
XList s_xa, s_xb, *s_xPrev = &s_xa, *s_xCur = &s_xb;
int s_xIndex[6144];              // s_xPrev's items sorted by key (Apply's lookup)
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
    it.key = addr;
    it.guard = guard;
    it.kind = kind;
    it.aux = aux;
    memcpy(it.v, addr, KindBytes(kind));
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

// ---- the 2D scene (agent 34; pc-port.md "The HUD and the front end at the display rate") ----
// A sprite view (CSpriteView, cg1/spriteview.h: root frame +0x14, pool records +0x2C, their count +0x30) draws a
// tree of frames (CGt2dFrame, cg1/fenode.h: pos, size, colour, then the saved = resolved copy SaveRect / Sync
// 0x1C17A0 / 0x1C1670 write every render, kids +0x40, parent +0x48) and, per pool record, a list of sprite nodes
// (Draw2DPool 0x1C6500: node payload pos +0x00, size +0x08, colour +0x10, draw data +0x20..+0x37, parent frame
// +0x38, draw callback +0x3C), resolved against their parent's saved rectangle at draw time. The widgets' per-step
// code writes the nodes' own values (slide-ins and fades through their root frame, pop-ups, bars, text placement),
// so those 8 floats of each node are interpolated like the 3D placements; the draw data (text pointer, uvs,
// texture, packed colours) stays S_n. A node is paired by address and a guard: its parent and, for a sprite, its
// draw callback and, for a text sprite (SetText 0xF68E0: FeTextDrawA / B), the string pointer, its width and flags:
// a re-laid-out text is a cut, so a text never shows S_n's string at a place between two layouts.
} // namespace
// outside the anonymous namespace: the real functions (textsprites.cpp), not trap stubs of an anonymous copy
struct CFeSprite;
void FeTextDrawA(CFeSprite *spr, void *ctx);            // 0xF7C20 (src/frontend/render/textsprites.cpp)
void FeTextDrawB(CFeSprite *spr, void *ctx);            // 0xF6DC0
namespace {

struct UiFrame {             // CGt2dFrame (cg1/fenode.h), as raw data
    float pos[2], size[2], colour[4];
    float savedPos[2], savedSize[2], savedColour[4];
    void *kidsHeap;          // +0x40
    struct UiBlock *kids;    // +0x44 first child block
    UiFrame *parent;         // +0x48
};
struct UiBlock { UiBlock *next, *prev; };      // CFeBlock: the 8-byte link in front of a node's payload
struct UiPoolRec { unsigned mode; void *heap; UiBlock *used; int m_0C; };   // CFeHeapLayer
struct UiView { char pad[0x14]; UiFrame *root; char pad18[0x2C - 0x18]; UiPoolRec *pools; int numPools; };

const int kUiMaxNodes = 2048;   // per view (the HUD's views hold a few hundred, the front end up to ~1000)

bool UiPlausible(const void *p)
{
    // a node pointer (the views walked are the ones the frame draws, whose lists the game's own render walks)
    size_t a = (size_t)p;
    return a >= 0x10000 && !(a & 3);
}

void XAddUiFrame(XList &l, UiFrame *f, int depth, int &budget, float cut2)
{
    if (!UiPlausible(f) || depth > 24 || --budget < 0)
        return;
    XAdd(l, (char *)f, X_UIFRAME, (unsigned)(size_t)f->parent ^ 0x800u, cut2);
    XItem &it = l.item[l.n - 1];
    it.v[14] = f->parent ? f->parent->savedSize[0] : 1.0f;
    it.v[15] = f->parent ? f->parent->savedSize[1] : 1.0f;
    it.tag = 3;
    for (UiBlock *k = f->kids; k && UiPlausible(k) && budget > 0; k = k->next)
        XAddUiFrame(l, (UiFrame *)(k + 1), depth + 1, budget, cut2);
}

void XAddUiView(XList &l, UiView *v, int poolCount)
{
    if (!UiPlausible(v) || !UiPlausible(v->root) || !UiPlausible(v->pools))
        return;
    static bool s_debug = getenv("B3_INTERPDEBUG") != NULL;
    static int s_told;
    if (s_debug && s_told < 40 && PortFrameNumber() % 600 == 0) {
        s_told++;
        int used = 0, inDrawn = 0;
        for (int i = 0; i < v->numPools && i < 256; i++)
            for (UiBlock *b = v->pools[i].used; b && used < 100000; b = b->next) {
                used++;
                if (i < poolCount)
                    inDrawn++;
            }
        fprintf(stderr, "deburn3: interp 2D view %p: root pos %.4f %.4f size %.6f %.6f saved size %.6f %.6f, %d pools "
                "(%d drawn), %d sprite nodes (%d in the drawn pools)\n", (void *)v, v->root->pos[0], v->root->pos[1],
                v->root->size[0], v->root->size[1], v->root->savedSize[0], v->root->savedSize[1], v->numPools,
                poolCount, used, inDrawn);
    }
    // the cut distance: a quarter of the 640-pixel layout in resolved units (the front end's root scales by 1 x 0.93:
    // its nodes are placed in pixels)
    float cut2 = 160.0f * 160.0f;
    int budget = kUiMaxNodes;
    XAddUiFrame(l, v->root, 0, budget, cut2);
    int n = poolCount < v->numPools ? poolCount : v->numPools;
    if (n > 64) n = 64;
    for (int i = 0; i < n; i++) {
        int guardCount = 0;
        for (UiBlock *b = v->pools[i].used; b && UiPlausible(b) && ++guardCount < kUiMaxNodes; b = b->next) {
            char *s = (char *)(b + 1);
            UiFrame *parent = *(UiFrame **)(s + 0x38);
            void *draw = *(void **)(s + 0x3C);
            unsigned guard = (unsigned)(size_t)parent * 31u ^ (unsigned)(size_t)draw ^ 0x900u;
            if (draw == (void *)FeTextDrawA || draw == (void *)FeTextDrawB)   // the string, its width, its flags
                guard ^= (*(unsigned *)(s + 0x20) * 2654435761u) ^ (*(unsigned *)(s + 0x24) * 40503u) ^
                         ((unsigned)*(unsigned char *)(s + 0x33) << 24);
            XAdd(l, s, X_UISPRITE, guard, cut2);
            XItem &it = l.item[l.n - 1];
            bool pp = UiPlausible(parent);
            it.v[14] = pp ? parent->savedSize[0] : 1.0f;
            it.v[15] = pp ? parent->savedSize[1] : 1.0f;
            it.tag = 4;
            l.nUi++;
        }
    }
}

// The carousel of SELECT CAR and the rewards (g_carousel 0x5560F0) frees and makes the sprites of its four rows in every
// step of a slide, and the heap's free list hands the blocks out last in, first out: a block holds another row's picture
// in each step. Paired by address, two rows were drawn on top of each other halfway between their places. So
// they are paired by what they show: the class, the entry and whether it is the picture or the "?" of a locked car.
void KeyCarousel(XList &l)
{
    const CB3CarouselComponent &c = *(const CB3CarouselComponent *)0x5560F0;
    if (!c.m_active)
        return;
    // the entries as LayoutVisibleEntries 0xBCBA0 gave them to the rows; a step back begins one entry higher from its
    // first layout on, which comes after the clock has moved
    int entry = c.m_prevPos - 1;
    if (c.m_state == CB3CarouselComponent::STATE_STEP_BACK && c.m_stateTime > 0.0f)
        entry--;
    for (int k = 0, row = 0; k < 4; k++, entry++) {
        if (entry < 0 || entry >= c.m_count)
            continue;
        const char *picture = (const char *)c.m_pictures[row], *lock = (const char *)c.m_locks[row];
        row++;
        size_t key = 0x1000 | (c.m_kind & 7) << 9 | (c.m_prevPage & 7) << 6 | (entry & 31) << 1;   // below every address
        for (int i = 0; i < l.n; i++) {
            XItem &it = l.item[i];
            if (it.kind != X_UISPRITE)
                continue;
            if (it.addr == picture)
                it.key = (char *)key;
            else if (it.addr == lock)
                it.key = (char *)(key | 1);
        }
    }
}

// Which sprite views the frame draws: the race HUD's player views (CB3HUDManager::Render 0x536C0, g_hudManager
// 0x54F900: players[i].view at +0x14 + i * 0x70, numViews +0x170) and the front end's sprites (the Update tail:
// g_frontEndShared.m_texDict 0x557A20, g_frontEndShared.m_viewCamera pool records, while g_frontEndShared.m_screen 0x557A70 or g_padPromptActive).
void CaptureUi(XList &l, bool race)
{
    static int s_ui = getenv("B3_INTERPUI") ? atoi(getenv("B3_INTERPUI")) : 1;   // 0: no 2D interpolation
    if (!s_ui)
        return;
    if (race) {
        char *hm = (char *)0x54F900;
        int views = *(int *)(hm + 0x170);
        for (int i = 0; i < views && i < 2; i++)
            XAddUiView(l, (UiView *)(hm + i * 0x70 + 0x14), *(int *)(hm + i * 0x70 + 0x44));
    }
    XAddUiView(l, (UiView *)0x557A20, *(int *)0x557A50);
    KeyCarousel(l);
    // $B3_INTERPUIDUMP=<frame>: every 2D node captured at that frame (a test aid)
    static unsigned long s_dump = getenv("B3_INTERPUIDUMP") ? strtoul(getenv("B3_INTERPUIDUMP"), NULL, 10) : 0;
    if (s_dump && PortFrameNumber() == s_dump)
        for (int i = 0; i < l.n; i++) {
            const XItem &it = l.item[i];
            if (it.kind != X_UIFRAME && it.kind != X_UISPRITE)
                continue;
            const char *a = it.addr;
            fprintf(stderr, "deburn3: interp ui item %s %p pos %g %g size %g %g colour %g %g %g %g scale %g %g%s\n",
                    it.kind == X_UIFRAME ? "frame " : "sprite", (const void *)a, it.v[0], it.v[1], it.v[2], it.v[3],
                    it.v[4], it.v[5], it.v[6], it.v[7], it.v[14], it.v[15],
                    it.kind == X_UISPRITE ? "" : "");
            if (it.kind == X_UISPRITE)
                fprintf(stderr, "deburn3:   data %08X %08X %08X %08X %08X %08X parent %p draw %p\n",
                        ((const unsigned *)a)[8], ((const unsigned *)a)[9], ((const unsigned *)a)[10],
                        ((const unsigned *)a)[11], ((const unsigned *)a)[12], ((const unsigned *)a)[13],
                        *(void *const *)(a + 0x38), *(void *const *)(a + 0x3C));
        }
}

void CaptureExtras(XList &l, bool frontEnd = false)
{
    l.n = 0;
    l.full = false;
    l.nFlow = l.nParts = l.nSkinned = l.nUi = l.nRange = 0;
    // the game clock g_timeNow 0x4AE200 (agent 34): the EA Trax panel's slide (CB3EATraxDisplay::Update 0x2EA40, run
    // by its Render: dt = now - its last time) and the menus' draw-time blinks read it
    static int s_clock = getenv("B3_INTERPCLOCK") ? atoi(getenv("B3_INTERPCLOCK")) : 1;   // 0: off (a test aid)
    if (s_clock)
        XAdd(l, (char *)0x4AE200, X_FLOAT, 0x710, 0.25f);
    if (frontEnd) {
        // the front end: the lobby / car-select scene's cars are in State; the effects clock; the 2D
        XAdd(l, (char *)0x5A9A00 + 0x64578, X_FLOAT, 0x700, 0.25f);
        CaptureUi(l, false);
        return;
    }
    CaptureUi(l, true);
    char *w = (char *)&g_world;
    // the race cars' wheels, panels and skins (their placements are in State)
    int n = *(int *)(w + 0x12B79C);
    if (n > kMaxCars) n = kMaxCars;
    for (int i = 0; i < n; i++)
        if (char *car = *(char **)(w + 0x12B7A8 + i * 4))
            XAddModelBlock(l, car + 0x10, car + 0x90, true);
    // the flow cars (g_crashedTraffic 0x731E90, g_numCrashedTraffic 0x731F9C: the traffic cars that were hit, now physics bodies;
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

// ---- the widgets' own state (agent 34) ----
// Much of what the HUD and the menus animate is not in the 2D nodes but in the widget objects, read by their draw
// callbacks at draw time: timers and phases (the menus' bouncing arrows, the screens' fade alpha CFrontEndShared+0x1E0,
// list scrolls, the car-show phase), bar values, pop-up clocks. The widgets are static objects in three ranges of
// .data / .bss; a step's change of a float there is interpolated like the rest (the floats only: a dword is taken as
// a float when both values are normal floats of magnitude 1e-6..1e6 or zero; pointers, small integers, bytes,
// packed colours and strings fail that), and only the dwords this wrote are put back (a value another writer
// changed meanwhile is left alone).
const struct { size_t lo, hi; } kRanges[] = {
    {0x3FD460, 0x3FFA60},   // the HUD widgets (g_boostBarWidgets 0x3FD550, g_timeWidget, g_crashBreaker0,
                            // g_primaryMessage0, g_crashComboWidget ...: hud/hudmanager's statics)
    {0x54F900, 0x567170},   // g_hudManager (its views' fades), the HUD's statics, g_widgetMgr 0x54FF30 (the
                            // front end's widgets), g_frontEndShared 0x557880 (0x1A00 bytes: the fade timer / alpha +0x1DC /
                            // +0x1E0, the sprite view g_frontEndShared.m_texDict +0x1A0 inside it), g_screenMgr 0x559390 (the screens)
};
const int kNumRanges = sizeof(kRanges) / sizeof(kRanges[0]);
unsigned *s_rangeBuf[kNumRanges][2];
unsigned char *s_rangeMoving[kNumRanges];   // per dword: the last step changed it
int s_rangeCur;                  // which buffer of each range holds S_n
bool s_rangeValid;               // the other holds S_n-1

bool FloatOk(float f)
{
    // (zero only as +0: 0x80000000 is a flag bit or the base of the Xbox memory's 0x80000000 alias more often than -0)
    unsigned bits;
    memcpy(&bits, &f, 4);
    float a = fabsf(f);
    return bits == 0 || (a > 1e-6f && a < 1e6f);
}

// At the timer hook: S_n of every range; with `pair`, a X_RANGE item for each float that changed since S_n-1
void CaptureRanges(XList &l, bool pair)
{
    // $B3_INTERPRANGES: a mask of the ranges interpolated (default all; 0: none; a test aid)
    static int s_on = getenv("B3_INTERPRANGES") ? atoi(getenv("B3_INTERPRANGES")) : -1;
    if (!s_on)
        return;
    int cur = s_rangeCur ^ 1;
    for (int r = 0; r < kNumRanges; r++) {
        size_t n = (kRanges[r].hi - kRanges[r].lo) / 4;
        for (int k = 0; k < 2; k++)
            if (!s_rangeBuf[r][k])
                s_rangeBuf[r][k] = (unsigned *)calloc(n, 4);
        if (!s_rangeMoving[r])
            s_rangeMoving[r] = (unsigned char *)calloc(n, 1);
        if (!s_rangeBuf[r][0] || !s_rangeBuf[r][1] || !s_rangeMoving[r])
            return;
        memcpy(s_rangeBuf[r][cur], (const void *)kRanges[r].lo, n * 4);
    }
    s_rangeCur = cur;
    bool valid = s_rangeValid;
    s_rangeValid = true;
    if (!pair || !valid) {
        for (int r = 0; r < kNumRanges; r++)
            if (s_rangeMoving[r])
                memset(s_rangeMoving[r], 0, (kRanges[r].hi - kRanges[r].lo) / 4);
        return;
    }
    static unsigned long s_dump = getenv("B3_INTERPRANGEDUMP") ? strtoul(getenv("B3_INTERPRANGEDUMP"), NULL, 10) : 0;
    for (int r = 0; r < kNumRanges; r++) {
        if (!(s_on & (1 << r)))
            continue;
        const unsigned *a = s_rangeBuf[r][cur ^ 1], *b = s_rangeBuf[r][cur];
        size_t n = (kRanges[r].hi - kRanges[r].lo) / 4;
        unsigned char *moving = s_rangeMoving[r];
        for (size_t i = 0; i < n; i++) {
            if (a[i] == b[i]) {
                moving[i] = 0;
                continue;
            }
            // only a value that changed in the step before too: an animation in progress (a one-off change, a new
            // selection's id, a counter, a pointer, is never interpolated; an animation's first step is not either)
            bool was = moving[i] != 0;
            moving[i] = 1;
            if (!was)
                continue;
            float fa, fb;
            memcpy(&fa, &a[i], 4);
            memcpy(&fb, &b[i], 4);
            if (!FloatOk(fa) || !FloatOk(fb))
                continue;
            if (s_dump && (PortFrameNumber() >= s_dump && PortFrameNumber() < s_dump + 60))
                fprintf(stderr, "deburn3: interp range frame %lu 0x%08X %g -> %g\n", (unsigned long)PortFrameNumber(),
                        (unsigned)(kRanges[r].lo + i * 4), (double)fa, (double)fb);
            XAdd(l, (char *)(kRanges[r].lo + i * 4), X_RANGE, 0xA00u);
            if (l.full)
                return;
            XItem &it = l.item[l.n - 1];
            it.v[0] = fb;
            it.v[1] = fa;
            it.v[2] = fb;
            l.nRange++;
        }
    }
}

void ResetRanges() { s_rangeValid = false; }

// FNV hash of the ranges' current contents (the state logs)
unsigned HashRanges(bool frontEnd)
{
    unsigned h = 2166136261u;
    for (int r = frontEnd ? 1 : 0; r < kNumRanges; r++) {
        const unsigned char *p = (const unsigned char *)kRanges[r].lo;
        for (size_t i = 0, n = kRanges[r].hi - kRanges[r].lo; i < n; i++)
            h = (h ^ p[i]) * 16777619u;
    }
    return h;
}

int XFind(const XList &l, const int *index, char *key)
{
    int lo = 0, hi = l.n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        char *a = l.item[index[mid]].key;
        if (a == key)
            return index[mid];
        if (a < key)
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
    std::sort(s_xIndex, s_xIndex + p->n, [p](int a, int b) { return p->item[a].key < p->item[b].key; });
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
bool s_keep30;                   // this frame is the 30 Hz mode kept at 60 Hz by one extra frame (DrawKeep30)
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
bool FrontEnd();

// FNV hash of a list's items, the 2D ones or the others (the w lanes of matrices skipped: they hold whatever the SSE
// code left there; the 2D items' jump scales v[14], v[15] skipped: render-side)
unsigned HashItems(const XList &l, bool ui)
{
    unsigned hx = 2166136261u;
    for (int i = 0; i < l.n; i++) {
        const XItem &it = l.item[i];
        bool isUi = it.kind == X_UIFRAME || it.kind == X_UISPRITE;
        if (isUi != ui)
            continue;
        int nf = (int)KindBytes(it.kind) / 4;
        for (int k = 0; k < nf; k++) {
            if (!isUi && nf == 16 && (k & 3) == 3)
                continue;
            unsigned u;
            memcpy(&u, &it.v[k], 4);
            hx = (hx ^ u) * 16777619u;
        }
        if (isUi) {   // which node: its offset in the view's memory is deterministic, the address too
            unsigned a = (unsigned)(size_t)it.addr;
            hx = (hx ^ a) * 16777619u;
        }
    }
    return hx;
}

// $B3_STATELOG=<n> in the front end (agent 34): every n simulation steps (g_frameCount), the current screen
// (g_frontEndShared.m_screen 0x557A70), the menu flow's current state (g_menuFlow 0x567170 + 4), the lobby cars'
// placements and the 2D nodes' hash: an interpolated run must print the same lines, at the same frames, as one
// without (menus react to the same input at the same steps)
void StateLogFrontEnd(int every)
{
    static int s_slot = -1;
    int slot = g_frameCount / every;
    if (slot == s_slot)
        return;
    s_slot = slot;
    static XList s_xlog;
    CaptureExtras(s_xlog, true);
    unsigned hc = 2166136261u;
    char *w = (char *)&g_world;
    int n = *(int *)(w + 0x12B79C);
    if (n < 0) n = 0;
    if (n > kMaxCars) n = kMaxCars;
    for (int i = 0; i < n; i++)
        if (char *car = *(char **)(w + 0x12B7A8 + i * 4))
            for (int r = 0; r < 4; r++)
                for (int k = 0; k < 3; k++) {
                    unsigned u;
                    memcpy(&u, car + 0x10 + r * 16 + k * 4, 4);
                    hc = (hc ^ u) * 16777619u;
                }
    if (CViewTarget *tg = g_viewCamera.m_target) {   // the lobby camera (the car-pick screens move it per step)
        const unsigned *r = (const unsigned *)&tg->m_placement.rot, *p = (const unsigned *)&tg->m_placement.pos;
        for (int k = 0; k < 4; k++)
            hc = (hc ^ r[k]) * 16777619u;
        for (int k = 0; k < 3; k++)
            hc = (hc ^ p[k]) * 16777619u;
    }
    fprintf(stderr, "deburn3: festate frame %lu steps %d screen %08X flow %08X cars %d %08X ui %08X %d widgets %08X "
            "time %.5f\n", (unsigned long)PortFrameNumber(), g_frameCount, *(unsigned *)0x557A70,
            *(unsigned *)(0x567170 + 4), n, hc, HashItems(s_xlog, true), s_xlog.nUi, HashRanges(true),
            (double)g_worldTime);
}

// $B3_STATEDUMP=<frame>[,<frame>..] (agent 34): the whole game data range 0x3B2360..0x759000 as it is at the timer
// hook of those frames (after the steps, before any render), to stdump_<frame>.bin in the working directory: an off
// and an on run's dumps are compared offline (build/agent_port34/dumpcmp.py)
void StateDump()
{
    static const char *s_list = getenv("B3_STATEDUMP");
    if (!s_list)
        return;
    unsigned long f = PortFrameNumber();
    for (const char *p = s_list; *p;) {
        char *end;
        unsigned long v = strtoul(p, &end, 10);
        if (end == p)
            break;
        if (v == f) {
            char name[64];
            snprintf(name, sizeof name, "stdump_%lu.bin", f);
            if (FILE *fp = fopen(name, "wb")) {
                fwrite((const void *)0x3B2360, 1, 0x759000 - 0x3B2360, fp);
                fclose(fp);
            }
            return;
        }
        p = end;
        while (*p == ',')
            p++;
    }
}

void StateLog()
{
    StateDump();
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
    if (FrontEnd() || g_game.pausedBy != -1) {   // the menus, and the in-race pause menu (world time stops)
        StateLogFrontEnd(s_every);
        return;
    }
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
    unsigned ui = 0;      // the 2D nodes (agent 34): the HUD's and the front end's sprite views
    int nUi = 0;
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
        nExtra = s_xlog.n - s_xlog.nUi;
        nUi = s_xlog.nUi;
        extra = HashItems(s_xlog, false);
        ui = HashItems(s_xlog, true);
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
            "car0 %.4f %.4f %.4f extra %08X %d ui %08X %d widgets %08X\n", (unsigned long)PortFrameNumber(),
            g_frameCount, (double)g_worldTime, h, s.numCars, s.numTraffic, part[0], part[1], part[2],
            p0 ? (double)p0->x : 0.0, p0 ? (double)p0->y : 0.0, p0 ? (double)p0->z : 0.0, extra, nExtra, ui, nUi,
            HashRanges(false));
    static bool s_verbose = getenv("B3_STATELOG_V") != NULL;   // every car's position too
    if (s_verbose && cam) {
        // (wb4) each car's and traffic car's placement hash too (x, y, z of the four rows), to name the one that
        // differs between two builds (tools/webstate.py)
        auto matHash = [](const Mat &m) {
            unsigned hm = 2166136261u;
            for (int r = 0; r < 4; r++)
                for (int k = 0; k < 12; k++)
                    hm = (hm ^ ((const unsigned char *)&m.row[r])[k]) * 16777619u;
            return hm;
        };
        for (int i = 0; i < s.numCars; i++)
            if (s.cars[i].car)
                fprintf(stderr, "deburn3:   car %d %.4f %.4f %.4f m %08X\n", i, (double)s.cars[i].m.row[3].x,
                        (double)s.cars[i].m.row[3].y, (double)s.cars[i].m.row[3].z, matHash(s.cars[i].m));
        for (int i = 0; i < s.numTraffic; i++)
            fprintf(stderr, "deburn3:   traffic %d %.4f %.4f %.4f m %08X\n", i, (double)s.traffic[i].m.row[3].x,
                    (double)s.traffic[i].m.row[3].y, (double)s.traffic[i].m.row[3].z, matHash(s.traffic[i].m));
    }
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
    // (CB3Game::worldLoaded is set while a race runs: PrepareWorld's "loaded" result, despite the name)
    // The in-race pause menu (pausedBy = the pausing player, agent 34): the steps run the menu and freeze the
    // world, the render draws the frozen race and the menu's sprites; $B3_INTERPPAUSE=0 keeps it at 59.94 Hz
    static int s_pause = getenv("B3_INTERPPAUSE") ? atoi(getenv("B3_INTERPPAUSE")) : 1;
    if (g_game.mode != 5 || (g_game.pausedBy != -1 && !s_pause))
        return false;
    if (SplitScreen()) {
        static int s_split = getenv("B3_INTERPSPLIT") ? atoi(getenv("B3_INTERPSPLIT")) : 1;   // 0: as agent 28
        return s_split && g_viewCamera.m_target != NULL && g_viewCamera2.m_target != NULL;
    }
    if ((char *)g_game.current != (char *)&g_game + 0x2D430)
        return false;
    return g_viewCamera.m_target != NULL;
}

// The front end (agent 34): it is a task too, the loader CB3FrontEnd at g_game+0x2CE68 (vtable 0x3A9E7C), run by
// CB3Game::Update's case 5 like a race: per step the menu flow's message 4 and CFrontEndShared::Update 0x636D0 (the
// fade, the screen's Tick, the widgets' Slot0), the task's Update (CB3FrontEnd::Slot2 0x14C80: the movie, the
// sub-objects) while running; then FrameService, CFrameTimer::Update, RenderCurrent = the task's Render
// (FeLoaderSlot3 0x14D20: the clear and, on the car-pick screens, the lobby 3D pass RenderFrontEndWorld
// 0x1AE6F0) and the tail (the front-end sprites, the EA Trax panel, the Swap). So the timer hook sits between the
// menus' update and their draw, and PortRenderOnlyFrame is their render half. (Agent 32's "mode 4" was the loading
// arm; the menus run in mode 5.) Not while a local pause request is pending (pausedBy: the in-race pause).
bool FrontEnd()
{
    return g_game.mode == 5 && (char *)g_game.current == (char *)&g_game + 0x2CE68;
}
bool FrontEndEligible()
{
    static int s_fe = getenv("B3_INTERPFE") ? atoi(getenv("B3_INTERPFE")) : 1;   // 0: the front end at 59.94 Hz
    return s_fe && FrontEnd() && g_game.pausedBy == -1;
}

void Capture(State &s)
{
    s.valid = true;
    bool fe = FrontEnd();
    // (in the front end g_viewCamera follows the car-pick screens' orbiting lobby camera: the screen's step moves its
    // target and calls CViewCamera::Update 0x1C8A60 itself (0xC093A); elsewhere the target is a race's, unchanged)
    s.camTarget = g_viewCamera.m_target;
    if (s.camTarget) {
        s.camPlacement = s.camTarget->m_placement;
        s.camFov = s.camTarget->m_fov;
    }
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
    if (fe || !*(int *)tw)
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

bool ApplyCamera(CViewTarget *pt, const CQuatPos &pp, float pf, CViewTarget *tg, const CQuatPos &cp, float cf, float t)
{
    if (pt != tg || !tg || Dist2(pp.pos, cp.pos) >= kCut2)
        return false;
    if (!memcmp(&pp, &cp, sizeof(CQuatPos)) && pf == cf)
        return false;
    const float *qa = &pp.rot.x, *qb = &cp.rot.x;
    float dot = qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3];
    if (fabsf(dot) <= 0.866f)   // under 60 degrees a step; more is a cut
        return false;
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
    return true;
}
bool s_feCamera;                 // the front end's camera was interpolated: its RenderWare frame rebuilt (Apply / Restore)
unsigned char s_feCameraSave[0x98];   // g_viewCamera 0x4D6200 (CViewCamera, and the screen's +0x90 it sets after)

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

// (a 2D node that moves more than a quarter of its view in one step is a cut: XItem::aux, XAddUiView)
const XItem *s_uiLog;            // the 2D node that moved most in this period (B3_INTERPLOG)
float s_uiMoved;
unsigned long s_uiApplied;       // 2D nodes written by the last Apply
const XItem *s_rangeLog;         // the widget float that changed most in this period (B3_INTERPLOG)
float s_rangeMoved;

void ApplyExtras(float t)
{
    const XList &cur = *s_xCur, &prev = *s_xPrev;
    s_xApplied = 0;
    s_uiApplied = 0;
    s_uiMoved = 0.0f;
    s_uiLog = NULL;
    s_rangeMoved = 0.0f;
    s_rangeLog = NULL;
    static bool s_off = getenv("B3_INTERPX") && atoi(getenv("B3_INTERPX")) == 0;   // a test aid: agent 28's set only
    if (s_off)
        return;
    for (int i = 0; i < cur.n; i++) {
        const XItem &c = cur.item[i];
        if (c.kind == X_RANGE) {   // both states are in the item
            float v = Lerp(c.v[1], c.v[0], t);
            memcpy(c.addr, &v, 4);
            const_cast<XItem &>(c).v[2] = v;
            s_xApplied++;
            float d = fabsf(c.v[0] - c.v[1]);
            if (d > s_rangeMoved) {   // the widget float that changed most (B3_INTERPLOG)
                s_rangeMoved = d;
                s_rangeLog = &c;
            }
            continue;
        }
        int j = XFind(prev, s_xIndex, c.key);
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
        case X_UIFRAME:
        case X_UISPRITE: {
            // pos, size, colour; a node placed more than a quarter of the 640x480 layout away from where it was is a
            // cut (a widget re-placed or a block reused), as is anything not finite
            if (!memcmp(p.v, c.v, 32))
                continue;
            float dx = (c.v[0] - p.v[0]) * c.v[14], dy = (c.v[1] - p.v[1]) * c.v[15];
            if (!(dx * dx + dy * dy < c.aux))
                continue;
            float m[8];
            bool ok = true;
            for (int k = 0; k < 8; k++) {
                m[k] = Lerp(p.v[k], c.v[k], t);
                ok = ok && fabsf(m[k]) < 1e9f;
            }
            if (!ok)
                continue;
            memcpy(c.addr, m, sizeof(m));
            float mv = dx * dx + dy * dy;
            if (mv > s_uiMoved) {   // the item that moved most (B3_INTERPLOG)
                s_uiMoved = mv;
                s_uiLog = &c;
            }
            s_uiApplied++;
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
        if (c.kind == X_RANGE) {   // only what this wrote (v[2]); another writer's value stays
            if (!memcmp(c.addr, &c.v[2], 4))
                memcpy(c.addr, &c.v[0], 4);
            continue;
        }
        memcpy(c.addr, c.v, KindBytes(c.kind));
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
        int j = XFind(*s_xPrev, s_xIndex, c.key);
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
    bool camMoved = ApplyCamera(s_prev.camTarget, s_prev.camPlacement, s_prev.camFov, s_cur.camTarget,
                                s_cur.camPlacement, s_cur.camFov, t);
    // the front end's render does not update the view camera from its target (the car-pick screens' step does):
    // rebuild its RenderWare frame, view window and texture projection here, and again from S_n in Restore
    if (camMoved && FrontEnd() && g_viewCamera.m_camera) {
        if (!s_feCamera)   // the object as the step left it (TexProjection leaves column 3 of m_texProj unset)
            memcpy(s_feCameraSave, (const void *)&g_viewCamera, sizeof(s_feCameraSave));
        g_viewCamera.Update();
        s_feCamera = true;
    }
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
    if (s_feCamera) {
        s_feCamera = false;
        g_viewCamera.Update();   // S_n's camera frame and view window, as the step left them
        memcpy((void *)&g_viewCamera, s_feCameraSave, sizeof(s_feCameraSave));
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

// The time this frame is on screen: the vertical blanks its Swap waits at the console's rate (59.94 Hz, or the frame
// limiter's): one, two in the 30 Hz mode (also with CRASH CAMERAS 60 Hz since agent 48). Not its step count (agent 36): when the
// game's timer catches up with a late host (CFrameTimer mode 1, which the stage sets after the first crash camera,
// 0x1A130: Crash Results and its replay, the rest of a race) it gives a frame 2-4 steps that stand for time that has
// already passed, and the original shows them in one Swap. Presenting them over 2-4 step periods made every such
// frame last as long as its steps, so the timer never caught up: from the first hitch on (the LOADING card before
// Crash Results) the game stayed at 2-4 steps a frame (4, 2, 4, 2 ..: 20 Hz simulation frames) until the next crash
// camera put the timer back in mode 0.
double SimPeriod(int steps)
{
    (void)steps;
    double hz = PortSettingsGet().fps;
    if (hz <= 0.0 || PortVirtualClock())
        hz = 59.94;
    return (int)PortBlanksPerSwap() / hz;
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
            f, (unsigned long)PortPresentNumber(), extra ? "extra" : s_extrasThisFrame && !s_keep30 ? "game (not presented)" : "game",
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
    // the 2D node that moved most in this period, as drawn (its own pos and colour alpha; S_n-1 and S_n)
    if (const XItem *u = s_uiLog) {
        const float *live = (const float *)u->addr;
        int j = XFind(*s_xPrev, s_xIndex, u->key);
        const float *pv = j >= 0 ? s_xPrev->item[j].v : u->v;
        fprintf(stderr, "deburn3: interp frame %lu present %lu ui %s %p pos %.3f %.3f size %.3f %.3f alpha %.3f (S_n-1 "
                "%.3f %.3f, S_n %.3f %.3f; %lu nodes interpolated)\n", f, (unsigned long)PortPresentNumber(),
                u->kind == X_UIFRAME ? "frame" : "sprite", (void *)u->addr, live[0], live[1], live[2], live[3],
                live[7], pv[0], pv[1], u->v[0], u->v[1], s_uiApplied);
    }
    if (const XItem *r = s_rangeLog)
        fprintf(stderr, "deburn3: interp frame %lu present %lu widget float 0x%08X = %.5f (S_n-1 %.5f, S_n %.5f; %d "
                "changed); fade alpha %.5f\n", f, (unsigned long)PortPresentNumber(), (unsigned)(size_t)r->addr,
                *(const float *)r->addr, r->v[1], r->v[0], s_xCur->nRange, *(const float *)0x557A60);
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

// $B3_INTERPSTEPDIFF=<frame> (agent 34): what the simulation steps between the capture of the frame before and that
// frame changed in .data / .bss (0x3B2360..0x759000), a line per dword with its old and new value as a float (the
// 2D state the steps animate: which widget fields move); at most 600 lines
void StepDiff()
{
    static unsigned long s_frame = getenv("B3_INTERPSTEPDIFF") ? strtoul(getenv("B3_INTERPSTEPDIFF"), NULL, 10) : 0;
    static unsigned *s_before;
    if (!s_frame)
        return;
    unsigned long f = PortFrameNumber();
    if (f + 1 == s_frame) {
        if (!s_before)
            s_before = (unsigned *)malloc(0x759000 - 0x3B2360);
        if (s_before)
            memcpy(s_before, (const void *)0x3B2360, 0x759000 - 0x3B2360);
        return;
    }
    if (f != s_frame || !s_before)
        return;
    const unsigned *now = (const unsigned *)0x3B2360;
    int lines = 0;
    for (size_t i = 0, n = (0x759000 - 0x3B2360) / 4; i < n && lines < 600; i++)
        if (now[i] != s_before[i]) {
            float a, b;
            memcpy(&a, &s_before[i], 4);
            memcpy(&b, &now[i], 4);
            fprintf(stderr, "deburn3: interp stepdiff 0x%08X %08X -> %08X (%g -> %g)\n", (unsigned)(0x3B2360 + i * 4),
                    s_before[i], now[i], (double)a, (double)b);
            lines++;
        }
}

// What the extra frames' renders change in the game's data and is put back after them (pc-port.md "High refresh
// rate": B3_INTERPDIFF=1 listed every changed dword of .data / .bss over a race start). Only render-side state that
// accumulates from one render to the next, so that the game's own render continues from what it left last frame:
// the EA Trax panel's clock, the sun flare's fades, the particle list, the HUD's boost pips and icon flags, the
// boost blur view, the texture animation ticks, the flare quad / sun / projection, the spark trails' camera history
// and stamps, g_instancedMesh, the effects manager (timer, spark / streak / trail pools), the name tags' range.
// Not put back:
//   - what every render recomputes from the state it draws (the views and the camera blocks, the cars' and traffic
//     cars' light samples and world sections, the world streams' visibility): the game's own render writes them
//     again from S_n;
//   - the render APIs' caches (RenderWare's render-state copy 0x41AA70, the 2D batch state, g_graphicsManager.m_cullMode, the
//     model blur state, the vertex scratch buffers), which must stay coherent with the port's D3D state;
//   - anything another thread writes: the game's DVD I/O thread (DvdIoThread, src/cg1/fs/dvddevice.cpp) completes
//     reads into g_dvdDevice 0x3F9040, the music player and the world streams while the extra frames draw. Putting
//     the whole range back reverted those and broke the music stream (a crash in the WMA decoder within 600 frames).
const size_t kSnapLo = 0x3B2360, kSnapHi = 0x759000;
const struct { size_t lo, hi; } kPutBack[] = {
    {0x45B9E0, 0x45BAD0},   // the EA Trax panel's sprite view memory (InitSpriteView 0xF0 bytes at 0x45B9E0, 0x15C79):
                            // its info.slide (+0x50 = 0x45BA30), which CB3EATraxDisplay::Update 0x2EA40 advances by
                            // g_timeNow - its last time in every render (agent 34: the extra frames see an
                            // interpolated g_timeNow)
    {0x45BB00, 0x45BB20},   // g_eaTraxDisplay: its clock (m_lastTime 0x45BB08) and timer
    {0x45D120, 0x45D1A0},   // the sun flare's width / size / behind / aspect / fov, g_trailsCrashing (its test ring
                            // is set again after the hidden game frame: FlareRing below)
    {0x45D4C0, 0x45ED80},   // g_fxListParticles (SFxParticle[], 0x30 each)
    {0x4631D0, 0x463600},   // g_boostPipTex: the HUD's boost pips
    {0x466E70, 0x466F40},   // g_feIconFlags
    // (agent 48: the next three the game's own render rewrites in most frames, but not always: with them put back
    // the data range at the timer hook equals the option-off run's, apart from the flare ring above, the streaks'
    // vertex scratch past 0x4E1430 if ever used, and three w lanes of g_viewCamera's matrix 0x4D620C.. (the game's
    // own render leaves SSE garbage there); pc-port.md "60 Hz crash cameras: per-Swap code")
    {0x4CFB20, 0x4D13C0},   // g_playerFlows (two CB3PlayerCameraManager, 0xC50 each): the w lanes of the flow cameras'
                            // matrices, which the extra frames' camera writes leave as NaN
    {0x4D6340, 0x4D63D0},   // g_boostEffectView (g_graphicsManager+0x1D0)
    {0x4D63E0, 0x4D6470},   // g_boostEffectView2 (split screen's second view)
    {0x4D6850, 0x4D69C0},   // g_graphicsManager.m_texAnimTick ..
    {0x4D9190, 0x4D9410},   // g_flareQuad, g_flareSunA / B, g_flareProjX
    {0x4D9430, 0x4E1430},   // g_streakVerts (streaks.cpp: the light streaks' vertex scratch, 0x20 a vertex;
                            // declared [256], used past it: up to 0x4DD9A0 seen; nothing named up to 0x549280)
    {0x5492B0, 0x549DF0},   // g_trailCamHist (both views: split screen's second at 0x549850)
    {0x549E50, 0x549F30},   // g_instancedMesh
    {0x5A9A00, 0x60E000},   // g_effectsManager (timer, pools)
    {0x60E680, 0x60E6B0},   // g_tagRangeB
    {0x73A184, 0x74A7C0},   // g_raceState (g_racers, the AI drivers): a 36-byte block at +0x68 of the racers and
                            // drivers in view, which every render writes (0x73A238, 0x73F1F8, 0x743AD8 ..)
    {0x7547A0, 0x7547A4},   // g_compositeParity (flips per render in split screen)
};
unsigned *s_snap;
size_t s_restored;               // dwords put back after the last frame's extra frames

// The sun flare's visibility-test ring (agent 43; TestSunSeen 0x33130, src/render/lensflare.cpp): each render
// opens test g_flareFrame % 10 and reads test g_flareQueryIdx % 10, which moves on only when that result is in, so
// the read index settles where results are ready (two presents behind on Vulkan). The ring follows the PRESENTED
// frames: put back to S_n with the rest, the extra frames each period started from the index the hidden game frame
// had moved on (its own tests are dropped, but it read and advanced the index), and the extra frame that reached the
// test opened one present earlier got D3DERR_TESTINCOMPLETE: the flare's fallback, full strength with depth test
// (one present in three at 180 Hz: B3_VISLOG). Now the ring as the last extra frame left it is kept for the next
// period and the hidden frame's reads do not count. $B3_INTERPFLARE=0 (a test aid) = the old put-back.
struct FlareRing { int queryIdx; float fade; unsigned char noZ; int frame; };
int *const kFlareQueryIdx = (int *)0x45D174;          // g_flareQueryIdx
float *const kFlareFade = (float *)0x45D180;           // g_flareFade
unsigned char *const kFlareNoZ = (unsigned char *)0x45D188;   // g_flareNoZ
int *const kFlareFrame = (int *)0x45D18C;              // g_flareFrame
FlareRing s_flareRing;
bool s_flareRingKept;            // s_flareRing holds the presented frames' ring, to restore after the hidden frame
bool FlareRingCarry()
{
    static int s_on = -1;
    if (s_on < 0) {
        const char *e = getenv("B3_INTERPFLARE");
        s_on = !(e && e[0] == '0');
    }
    return s_on != 0;
}
void FlareRingSave()
{
    s_flareRing.queryIdx = *kFlareQueryIdx;
    s_flareRing.fade = *kFlareFade;
    s_flareRing.noZ = *kFlareNoZ;
    s_flareRing.frame = *kFlareFrame;
    s_flareRingKept = true;
}
void FlareRingLoad()
{
    *kFlareQueryIdx = s_flareRing.queryIdx;
    *kFlareFade = s_flareRing.fade;
    *kFlareNoZ = s_flareRing.noZ;
    *kFlareFrame = s_flareRing.frame;
    s_flareRingKept = false;
}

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
//   real clock: the rate's grid from the period's start, run on across periods (rate / 60 frames per period, the
//   fraction carried: 144 Hz = 2, 3, 2, 3, 2 ...). Without VSync it waits for each grid time; with VSync it does
//   not: FIFO presentation paces the frames, one per refresh. (Until 2026-11-26 VSync used t = now + 1 / rate: but
//   the CPU renders a period's frames in a burst of ~2 ms into the swapchain's queue, so their alphas bunched
//   (0.33, 0.36, 0.40), the display showed one picture three times then a jump, and 180 Hz looked like 60.)
// The flash over the whole screen (CScreenFlash::Update 0x188750: the end of a crash, its results, a takedown) is drawn
// and advanced by the render, a whole step a draw. Without this every extra frame was a full step further in the
// flash and PutBack took it back at the end of the period: the screen flickered. Each extra frame gets the clock with
// which its draw shows the flash at its own time: between what the frame before showed (the clock as it is now) and
// what the game's own frame will show (a step on; split screen draws and advances it once per view).
void RenderExtraFrame(float alpha)
{
    CScreenFlash *flash = (CScreenFlash *)0x5A9A00;   // the head of g_effectsManager
    CScreenFlash save = *flash;
    if (save.m_mode != CScreenFlash::FLASH_NONE) {
        float step = (float)*(const int *)((const char *)&g_game + 0x2E20C) *    // g_lastStepFrames
                     *(const float *)((const char *)&g_game + 0x705C);           // g_timeStep
        float time = save.m_time + (alpha - 1.0f) * step * (SplitScreen() ? 2.0f : 1.0f);
        flash->m_time = time > -step ? time : -step;   // a flash that has just begun: not before its start
    }
    PortRenderOnlyFrame();
    *flash = save;
}

// One extra frame, drawn and put back like the others (Snapshot / Apply / RenderExtraFrame / Restore / PutBack)
void DrawOneExtra(float alpha)
{
    Apply(alpha);
    s_frameDt = g_game.frameDt;
    g_game.frameDt = 0.0f;   // the render-side histories (spark trails) decay by the frame time once a frame
    s_extra = true;
    s_extraCount++;
    LogPresent(alpha, true);
    RenderExtraFrame(alpha);
    s_extra = false;
    g_game.frameDt = s_frameDt;
    Restore();
}

// CRASH CAMERAS 60 Hz without FRAME RATE (agent 48, pc-port.md "60 Hz crash cameras: per-Swap code"): the game keeps
// its 30 Hz mode exactly (the timer's (2, 8), two steps and two blanks a Swap), so everything it runs once a Swap
// (CB3Game::Update's generator step, FrameService: the sound manager, the player flows' Tick; the render) runs as on
// the console. The period's first blank shows one extra frame halfway between the last two simulated states (S_n-1
// + 0.5 (S_n - S_n-1): one step's worth of motion), the second the game's own frame (S_n, the option-off picture).
// The extra frame's render-side state is put back before the game's frame as with FRAME RATE, except the sun flare's
// visibility-test ring, which follows the presented frames (agent 43; FlareRing).
double s_trueAt;                 // the real clock without FIFO pacing: when the game's own frame is presented
double s_extraAt;                // .. and when its extra frame is
unsigned long s_keep30Skipped;   // periods without their extra frame (the host was late; B3_INTERPDEBUG)
void DrawKeep30()
{
    double hz = PortSettingsGet().fps;
    if (hz <= 0.0 || PortVirtualClock())
        hz = 59.94;
    bool virt = PortVirtualClock(), vsync = PortSettingsGet().vsync;
    double disp = vsync ? PortDisplayRefreshHz() : 0.0;
    bool fifoPaced = vsync && disp > 0.0 && fabs(hz - disp) < 1.0;
    // the real clock: the extra frame at the period's start, the game's own one blank later (device.cpp waits for
    // PortInterpTrueFrameAt); with VSync at the display's rate the swapchain's FIFO paces both
    s_trueAt = 0.0;
    if (!virt && !fifoPaced)
        s_trueAt = s_simStart + 1.0 / hz;
    unsigned long f = PortFrameNumber();
    if (f >= s_log0 && f <= s_log1)   // $B3_INTERPLOG: the schedule
        fprintf(stderr, "deburn3: interp frame %lu keep30 now %.3f start %.3f end %.3f true %.3f (ms)\n", f,
                PortPresentClock() * 1e3, s_simStart * 1e3, s_simEnd * 1e3, s_trueAt * 1e3);
    // a host too slow for it: when the two steps already took the extra frame's blank (heavy crash scenes, where a
    // step can cost 10 ms), the period shows the game's frame only, as the original (the extra frame would be on
    // screen for a few ms, and its render would make the next period later still)
    if (!virt && PortPresentClock() > s_simStart + 0.5 / hz) {
        s_extrasThisFrame = 0;
        s_keep30Skipped++;
        return;
    }
    // the extra frame's Swap waits for the period's start after its render (device.cpp, PortInterpExtraAt), so the
    // two presents are one blank apart whatever the render costs
    s_extraAt = !virt && !fifoPaced ? s_simStart : 0.0;
    s_extrasThisFrame = 1;
    Snapshot();
    DrawOneExtra(0.5f);
    bool carry = FlareRingCarry();
    if (carry)
        FlareRingSave();
    PutBack();
    if (carry)
        FlareRingLoad();   // the ring as the extra frame left it: the game's own frame (presented) continues from it
}

void DrawExtras()
{
    s_extrasThisFrame = 0;
    double rate = PortInterpRateHz();
    if (rate <= 0.0)
        return;
    double slot = 1.0 / rate;
    bool virt = PortVirtualClock(), vsync = PortSettingsGet().vsync;
    // VSync at the display's own rate: the swapchain's FIFO is the pacing (a lower FRAME RATE with VSync still
    // waits for its grid times, then presents at the next refresh)
    double disp = vsync ? PortDisplayRefreshHz() : 0.0;
    bool fifoPaced = vsync && disp > 0.0 && fabs(rate - disp) < 1.0;
    // $B3_INTERPVSYNCNOW=1, a test aid: the pre-2026-11-26 VSync timing (t = now + 1 / rate, bunched alphas), the
    // negative control of `porttest.py pacing --selftest`
    static bool s_vsyncNow = getenv("B3_INTERPVSYNCNOW") != NULL;
    bool snapped = false;
    for (int k = 0; k < 64; k++) {
        double t;
        if (virt) {
            t = PortPresentClock();
            if (t >= s_simEnd - 1e-9)
                break;
        } else if (vsync && s_vsyncNow) {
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
            if (!fifoPaced)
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
            RenderExtraFrame(alpha);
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
    if (snapped && !s_noPutBack) {
        if (FlareRingCarry())
            FlareRingSave();   // restored after the hidden game frame (PortInterpAfterShow)
        PutBack();
    }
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

// $B3_STEPLOG=1 (agent 36): a line whenever the game timer's request, its answer, the 30 Hz mode's flags or the
// Swap's blanks change (and every frame of $B3_STEPLOG=<a>-<b>), with the world clock and a hash of the camera
// target's placement: where a scene steps or presents at half rate
static void StepLog(int minFrames, int maxFrames, int frames)
{
    static int s_mode = -1;
    static unsigned long s_a, s_b;
    if (s_mode < 0) {
        const char *e = getenv("B3_STEPLOG");
        s_mode = e ? 1 : 0;
        if (e && sscanf(e, "%lu-%lu", &s_a, &s_b) != 2)
            s_a = s_b = 0;
    }
    if (!s_mode)
        return;
    unsigned hc = 2166136261u;
    if (CViewTarget *tg = g_viewCamera.m_target) {
        const unsigned *r = (const unsigned *)&tg->m_placement.rot, *p = (const unsigned *)&tg->m_placement.pos;
        for (int k = 0; k < 4; k++)
            hc = (hc ^ r[k]) * 16777619u;
        for (int k = 0; k < 3; k++)
            hc = (hc ^ p[k]) * 16777619u;
    }
    unsigned hm = 2166136261u;   // car 0's drawn placement (car+0x10)
    {
        char *w = (char *)&g_world;
        if (*(int *)(w + 0x12B79C) > 0)
            if (char *car = *(char **)(w + 0x12B7A8))
                for (int k = 0; k < 16; k++)
                    if ((k & 3) != 3)
                        hm = (hm ^ ((unsigned *)(car + 0x10))[k]) * 16777619u;
    }
    static unsigned s_lastHm;
    bool carSame = hm == s_lastHm;
    s_lastHm = hm;
    static unsigned s_lastHc;
    static int s_key = -1;
    static unsigned long s_since;
    int key = minFrames | maxFrames << 4 | frames << 8 | (g_halfRateRequest ? 1 << 12 : 0) | (g_halfRateOn ? 1 << 13 : 0) |
              (g_player1Crashing ? 1 << 14 : 0) | (int)(PortBlanksPerSwap() & 7) << 16 | ((int)g_game.mode & 15) << 20 |
              (*(int *)((char *)&g_game + 0x2E198) & 7) << 24;
    unsigned long f = PortFrameNumber();
    bool camSame = hc == s_lastHc;
    s_lastHc = hc;
    if (key != s_key || (f >= s_a && f <= s_b && s_b)) {
        fprintf(stderr, "deburn3: steplog frame %lu (after %lu) timer(%d,%d)->%d req %d saver %d hud-hidden %d blanks %u "
                "rs7f %08X mode %d steps %d time %.5f cam %08X%s car %08X%s tmode %d current +0x%X\n", f, f - s_since,
                minFrames, maxFrames, frames, (int)g_halfRateRequest, (int)g_halfRateOn, (int)g_player1Crashing, PortBlanksPerSwap(),
                (unsigned)D3D__RenderState[0x7F], (int)g_game.mode, g_frameCount, (double)g_worldTime, hc,
                camSame ? " same" : "", hm, carSame ? " same" : "", *(int *)((char *)&g_game + 0x2E198),
                (unsigned)((char *)g_game.current - (char *)&g_game));
        if (f >= s_a && f <= s_b && s_b)
            if (CViewTarget *tg = g_viewCamera.m_target) {   // the values behind the hash (agent 50)
                const float *r = (const float *)&tg->m_placement.rot, *p = (const float *)&tg->m_placement.pos;
                fprintf(stderr, "deburn3: steplog   target %p rot %.7g %.7g %.7g %.7g pos %.7g %.7g %.7g\n", (void *)tg,
                        r[0], r[1], r[2], r[3], p[0], p[1], p[2]);
            }
        if (key != s_key)
            s_since = f;
        s_key = key;
    }
}

// $B3_RNGLOG=1 (agent 48): at every timer hook (after the frame's steps and FrameService, before its render) a line
// with the step count, the world clock and the state of each of the game's global random generators (CRandom {a, b},
// include/core/random.h; the addresses from config/symbols.csv). Two runs are compared at their common step counts
// (tools/rnglogcmp.py): where the per-Swap code of one draws more often than the other's.
// $B3_RNGLOG=<a>-<b>: only those step counts.
static void RngLog()
{
    static int s_mode = -1;
    static long s_a, s_b;
    if (s_mode < 0) {
        const char *e = getenv("B3_RNGLOG");
        s_mode = e ? 1 : 0;
        if (e && sscanf(e, "%ld-%ld", &s_a, &s_b) != 2)
            s_a = s_b = 0;
    }
    if (!s_mode || (s_b && (g_frameCount < s_a || g_frameCount > s_b)))
        return;
    static const struct { unsigned addr; const char *name; } kRng[] = {
        {0x4D1FD8, "fe"},        // g_feRandom
        {0x47A138, "ai"},        // g_aiRandom
        {0x40F790, "audio"},     // g_audioRandom
        {0x460768, "scrape"},    // g_scrapeRandom
        {0x649B28, "traffic"},   // g_trafficRandom
        {0x47A080, "music"},     // g_musicRandom
        {0x64ACE8, "r64ACE8"},   // g_random64ACE8
        {0x478A38, "r478A38"},   // g_debugColourRandom
        {0x478A40, "r478A40"},   // g_playerCarRandom
        {0x40FBB8, "r40FBB8"},   // g_trafficSoundRandom (in g_soundMgr)
        {0x47A078, "r47A078"},   // g_dspJitterRandom (the DSP filters)
        {0x4A1BE0, "r4A1BE0"},   // g_soundRandom (the music shuffle, the sound player)
        {0x60E2F0, "fx"},        // g_fxRng (the effects)
        {0x45D1A0, "trail"},     // g_trailRng (the particle trails)
        {0x478A10, "slot"},      // g_slotRand
    };
    char line[1024];
    int n = snprintf(line, sizeof line, "deburn3: rng frame %lu steps %d time %.5f", (unsigned long)PortFrameNumber(),
                     g_frameCount, (double)g_worldTime);
    for (const auto &r : kRng) {
        const unsigned *p = (const unsigned *)(size_t)r.addr;
        n += snprintf(line + n, sizeof line - n, " %s %08X%08X", r.name, p[0], p[1]);
    }
    const unsigned *g = (const unsigned *)((char *)&g_game + 0x2AE38);   // the race's CRandomGen (CRandomGen::Next 0x15510)
    snprintf(line + n, sizeof line - n, " race %08X%08X\n", g[0], g[1]);
    fputs(line, stderr);
}

bool PortInterpPacing() { return s_frameActive; }
bool PortInterpExtraFrame() { return s_extra; }
double PortInterpExtraAt() { return s_extra && s_keep30 ? s_extraAt : 0.0; }

// The real CFrameTimer::Update (the original is CFrameTimer::Update_Xbox, port/src/cg1/timer/timer.cpp).
int CFrameTimer::Update(int minFrames, int maxFrames)
{
    CFrameTimer *gameTimer = (CFrameTimer *)((char *)&g_game + 0x2E198);
    if (this != gameTimer)
        return PortFrameTimerUpdateXbox(this, minFrames, maxFrames);
    int frames = PortFrameTimerUpdateXbox(this, minFrames, maxFrames);
    StepLog(minFrames, maxFrames, frames);
    RngLog();
    // CB3Game::Update case 5: the steps of this frame are done, its render follows
    ParseEnv();
    StateLog();
    StepDiff();
    bool fe = FrontEndEligible();
    // the 30 Hz mode (CB3Game::halfRateOn: the timer's (2, 8), render state 0x7F = two blanks a Swap) kept at 60 Hz by
    // an extra frame per Swap (DrawKeep30; until agent 48 the timer was asked for (1, 4) instead: one step a Swap,
    // which ran the game's per-Swap code twice as often). Keyed on the Swap's blanks, which the presentation follows:
    // the mode's first frame already asks (2, 8) but still waits one blank, its last asks (1, 4) and waits two. With
    // FRAME RATE above 60 Hz the extra frames do this anyway.
    double rate = PortInterpRateHz();
    s_keep30 = rate <= 0.0 && PortKeep60Hz() && PortBlanksPerSwap() == 2;
    bool on = (rate > 0.0 || s_keep30) && (RaceEligible() || fe);
    if (!on)
        s_keep30 = false;
    static bool s_debug = getenv("B3_INTERPDEBUG") != NULL;
    if (s_debug && PortFrameNumber() % 300 == 0)
        fprintf(stderr, "deburn3: interp check frame %lu rate %.1f mode %d state %d loading %d local %d current +0x%X "
                "target %p\n", (unsigned long)PortFrameNumber(), PortInterpRateHz(), g_game.mode, g_game.state,
                (int)g_game.worldLoaded, g_game.pausedBy, (unsigned)((char *)g_game.current - (char *)&g_game),
                (void *)g_viewCamera.m_target);
    static bool s_wasOn;
    if (on != s_wasOn) {
        s_wasOn = on;
        fprintf(stderr, "deburn3: interp %s at frame %lu (%.1f Hz%s; %lu extra frames so far, %lu 30 Hz periods "
                "without theirs)\n", on ? "on" : "off", (unsigned long)PortFrameNumber(), PortInterpRateHz(),
                s_keep30 ? ": the 30 Hz mode at 60 Hz" : "", (unsigned long)s_extraCount, s_keep30Skipped);
    }
    if (!on) {
        s_prev.valid = s_cur.valid = false;
        s_xPrev->n = s_xCur->n = 0;
        ResetRanges();
        s_scheduled = false;
        s_frameActive = false;
        return frames;
    }
    int steps = g_frameCount - s_lastFrameCount;
    s_lastFrameCount = g_frameCount;
    auto c0 = std::chrono::steady_clock::now();
    // a switch between the front end and a race passes a loading arm without this hook, so `on` may not go off in
    // between: another task is a new start (nothing of one is paired with the other)
    static CStageBase *s_task;
    if (g_game.current != s_task) {
        s_task = g_game.current;
        s_cur.valid = false;
    }
    if (steps != 0 && s_cur.valid) {
        s_prev = s_cur;
        Capture(s_cur);
        std::swap(s_xPrev, s_xCur);
        CaptureExtras(*s_xCur, fe);
        CaptureRanges(*s_xCur, true);
    } else {
        Capture(s_cur);      // paused or the first frame: no motion
        s_prev = s_cur;
        CaptureExtras(*s_xCur, fe);
        CaptureRanges(*s_xCur, false);
        s_xPrev->n = 0;
    }
    XSortPrev();
    s_stepTime = (steps > 0 ? steps : 1) / 60.0;
    if (s_debug) {
        static int s_last = -1;
        int key = s_xCur->nFlow | s_xCur->nParts << 8 | s_xCur->nSkinned << 16 | ((s_xCur->nUi / 16) & 0x3F) << 24 | (fe ? 0x40000000 : 0);
        if (key != s_last) {
            s_last = key;
            fprintf(stderr, "deburn3: interp frame %lu (t %.3f)%s: %d flow cars, %d detached parts in flight, %d skinned "
                    "models, %d 2D sprites, %d items\n", (unsigned long)PortFrameNumber(), (double)g_worldTime,
                    fe ? " front end" : "", s_xCur->nFlow, s_xCur->nParts, s_xCur->nSkinned, s_xCur->nUi, s_xCur->n);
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
    if (s_keep30)
        DrawKeep30();
    else
        DrawExtras();
    return frames;
}

// After the game's own Swap (PortShowRaster, port/rw/names.cpp): the race frame is over.
void PortInterpAfterShow(int camera, int dev, int flags)
{
    (void)camera; (void)dev; (void)flags;
    if (s_flareRingKept)
        FlareRingLoad();   // the hidden game frame is over: the flare's ring continues from the presented frames
    if (!s_frameActive)
        return;
    LogPresent(1.0f, false);
    s_frameActive = false;
}

// device.cpp: when the game's own frame of an interpolated race frame is done (without VSync, the real clock: the
// end of its simulation period, so the next steps start on time; 0 = at once)
double PortInterpTrueFrameAt()
{
    if (!s_frameActive)
        return 0.0;
    if (s_keep30)
        return s_trueAt;   // one blank after the extra frame (DrawKeep30)
    if (PortVirtualClock() || PortSettingsGet().vsync)
        return 0.0;
    return s_simEnd;
}

// device.cpp: the game's own frame of an interpolated race frame is drawn but not presented (its period's extra
// frames were); in the 30 Hz mode kept at 60 Hz it is presented after its one extra frame (DrawKeep30)
bool PortInterpHideTrueFrame() { return s_frameActive && s_extrasThisFrame > 0 && !s_extra && !s_keep30; }
