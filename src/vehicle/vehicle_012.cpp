// Vehicle models / entity classes, HUD car tags (provisional; config/tu_split.csv tu 492, 0x18EA50-0x18FE20).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"

const float krTagFadeOutScale = 1.75f;
const float krTagFadeInScale  = 0.5f;
const float krTagFullScale    = 1.25f;

#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "rw/rwcore.h"
#include "cg1/twod.h"
#include "fx/fxtypes.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "core/matrix.h"
#include "core/vec4init.h"
#include "camera/cartables.h"
#include "frontend/fetext.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "game/racers.h"
#include "vehicle/raceresults.h"
#include "audio/sound3d.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "gamemodes/gamemode.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 492 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTagHalf       = 0.5f;
const float krTagGrowth     = 1.5f;
const float krFlagScale     = 0.5f;
const float krTagMaxWidth   = 320.0f;
const float krTagFullAlpha  = 1.0f;
const float krTagNearestZ   = 1.0f;
const float krTagShrinkZ    = 75.0f;
const float krTagHideZ      = 2.0f;
const float krTagTextWidth  = 0.9f;
const float krTagLines      = 2.0f;
const float krTagSolidZ     = 2.7f;
const float krTagFadeRange  = 25.0f;
const float krTagFadeZ      = 175.0f;
const float krTagFadeZCrash = 100.0f;
const float krTagFullHeight = 1.0f;
const float krTagMinWidth   = 20.0f;
const float krTagMinHeight  = 7.0f;
const float krTagBarZ       = 35.0f;

const float krNameFadeDepthValue = krTagFadeZCrash - krTagShrinkZ;      // 0x0060E570 25
const float krTagMaxZ = krTagFadeZ + krTagFadeRange;                    // 0x0060E560 200
const float krTagMaxZCrash = krTagFadeZCrash + krTagFadeRange;          // 0x0060E540 125

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants492(float r) { return r * krTagFadeInScale + r * krTagGrowth + r * krTagFullHeight; }

void HudBeginBatch();               // 0x001C72F0 (2D library)
void HudEndBatch();                     // 0x001C6F30
void Set2DMode(int mode);               // 0x001C82E0 (mode=ESI; render2d_006.cpp)

// The cars drawn in the HUD (0x00731E90, count 0x00731F9C): the player car class (carentity.h).
struct CHudCar
{
    // 0x0018EF10 (this=ESI, idx=EAX, rest on the stack, ret 0x10): draws one car's tag.
    void DrawTag(int idx, void *tags, int money, float scale, bool flag);
};
#define g_hudCarCount IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C
#define g_hudCars IN_OBJECT(g_world, 0x123490, CHudCar *(*)[])  // 0x00731E90

// Set2DState8F(false) as it is expanded in this module (render2d_007.cpp:0x1C8690).
static __forceinline void Set2DState8FOff()
{
    if (g_2dState8F) {
        if (g_2dBatchCount > 0)
            Flush2D();
        RwXbSetRenderState(0x8F, 0);
        g_2dState8F = false;
    }
}

// ---- 0x18EA50: the name tags above the rival cars in a race with results (DrawResultTags) ----
void Set2DState8F(bool enable);         // 0x001C8690 (render2d_007.cpp; one stack argument, caller-pop)
void Set2DStateB(int index);            // 0x001C83D0 (index=ESI)

// 0x18F060 (edx = position, nine stack arguments, ret 0x24): draws the tag (see DrawTag below).
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, bool moneyTag, float flagScale);

// The game calls CVec4::Length (0x13C10) out of line here; a wrapper keeps it a call. `inline` makes it
// a COMDAT like the real out-of-line copy, so the caller assumes the full clobber set (R8, esc174).
inline __declspec(noinline) float ResultLengthOf(const CVec4 &v) { return v.Length(); }

// A racer as the tags read it (a CRacer: progress block at +0x10D0).
struct CResultRacer
{
    char          pad0000[0x10D0];
    CRaceProgress progress;             // +0x10D0 (rank at +0x10D0, finished at +0x1170, slot at +0x19BC)
};
// What the tags read of a racer's car: world matrix (row 3 = position) and the height above it.
struct CResultCarPart { char pad00[0xE84]; float m_E84; };
struct CResultCarDef  { char pad00[0x40]; CResultCarPart *m_40; };
struct CResultCar
{
    char           pad000[0x204];
    CMatrix       *m_matrix;            // +0x204
    char           pad208[0xCC0 - 0x208];
    CResultCarDef *m_CC0;               // +0xCC0
};

// esc524: DrawTagSprite now takes pos in EDX as the game (conv SAME): 208 -> 203, no source change here; the
// DrawTagSprite remarks at the end of the note below are history.
// FUNCTION: 0x0018ea50 (h5v 120 -> MATCH: the rank test as two `rank--` statements, 120 -> 10; n read before camPos,
// 10 -> 4; the car through `idx`, not order[s] again, 4 -> 0. History: w49ae 203 -> 130: `CVec4 pos = car->m_matrix->row[3];` (copy-initialised) instead of `CVec4 pos; pos = ...`: the declared-then-assigned CVec4 copy is ONE movaps pair, the copy-initialised one is the game's four dword moves (add ecx,0x30; mov edx,[ecx]..); one shared `int i` for the order fill and the s loop changes nothing (VC splits the webs); left: the rank loop (game: rank in EBX, n and n - 3 re-read from the slot each iteration; ours: n - 3 hoisted into EBX, rank a `dec dword ptr [esp+0x1c]` slot, so n sits at [esp+0x20] where the game has 0x1c and every later slot shifts), and the p = row[3] dword copy interleave (game stores each word right after its load, ours loads two ahead); esc522 276 -> 208: the order[] fill and the distance loop are ONE loop in the source (the compiler splits the store out into the game's `rep stosd`, both under one n > 0 guard; two loops tested n twice; a shared `int i`, an outer `if (n > 0)` and a separate index were all 276-278). Left: the rank loop keeps n - 3 in EBX and the rank in a slot (game: rank in EBX, n re-read from [esp+0x1c]); tried a hoisted `last = n - 1` (223), nested if / unsigned rank / while (208). DrawTagSprite 0x18F060 still takes pos in EAX (game EDX): its draft (score 1879) reads g_graphicsManager+0x580 in place where the game copies it and the view matrix to locals first (rep movsd, 0x18F09B/0x18F0EC), so EAX is busy with the view; fixing that head is the lever left. esc295 284 -> 282: IsAhead 0x194200 called as the member r->progress.IsAheadOf(&other->progress) (this=EDX set last, as the game's ECX-first set-up; esc293 rule), driver stand-in unpinned + FSink; logic complete; the game keeps camPos in a stack slot (subps with a memory operand), n spilled to [esp+0x1c] with the rank counter in EBX, and a 0x10 larger frame; ours holds camPos in XMM3 and n in EBX; tried: _mm_sub_ps vs Vec4Sub, diff hoisted to function scope, n declared before camPos; esc174: ResultLengthOf as a COMDAT (`inline __declspec(noinline)`) 323 -> 284)
// Draws the "place" tag above every other racer's car for local racer `view` (EAX), nearest last:
// sorts the cars by distance from the camera, ranks each one (the session's own ranking when it
// has one, else the racer's rank) and draws the tag with the text for that place.
void __stdcall DrawResultTags(CRaceResults *results, int view)
{
    bool begun = false;
    if (results->modeValue && (void *)g_session != (void *)&g_tracker) {
        CResultRacer *self = (CResultRacer *)&g_raceState.racerPool[view];
        int selfSlot = self->progress.slot;
        if (!*((char *)self + 0x18FA) && !*(int *)((char *)self + 0x10D8)) {
            int n = g_raceState.numRacers;
            CVec4 camPos;
            camPos = *(CVec4 *)((char *)g_graphicsManager.m_currentView->m_target + 0x30);
            float dist[kMaxRacers];
            int order[kMaxRacers];
            for (int i = 0; i < n; i++) {
                order[i] = -1;          // split out into the game's `rep stosd` under the loop's own n > 0 guard
                CResultCar *car = (CResultCar *)g_slotCars[i].car;
                float d;
                if (car) {
                    CVec4 p = car->m_matrix->row[3];
                    CONV_EXPOSE(p);
                    CVec4 diff = Vec4Sub(p, camPos);
                    d = ResultLengthOf(diff);
                } else {
                    d = 0.0f;
                }
                dist[i] = d;
            }
            for (int i = 0; i < n; i++) {
                int rank = n - 1;
                for (int j = 0; j < n; j++) {
                    if (i != j) {
                        if (dist[i] > dist[j])
                            rank--;         // two statements: VC merges them, but rank's second use gives it EBX
                        else if (dist[i] == dist[j] && i < j)
                            rank--;
                    }
                }
                order[rank] = i;
            }
            for (int s = 0; s < n; s++) {
                int idx = order[s];
                if (idx < 0 || idx == selfSlot)
                    continue;
                CResultRacer *other = (CResultRacer *)g_raceState.racers[idx];
                if (*((char *)other + 0x18FA))
                    continue;
                int place;
                CB3GameMode *mode = g_session ? *(CB3GameMode **)((char *)g_session + 0x1B8) : 0;
                if (mode && mode->Slot44()) {
                    place = 0;
                    for (int j = 0; j < n; j++) {
                        CResultRacer *r = (CResultRacer *)g_raceState.racers[j];
                        if (r != other && r->progress.IsAheadOf(&other->progress) && !r->progress.finished)
                            place++;
                    }
                } else {
                    place = other->progress.rank - 1;
                }
                if (place < 0 || place >= n)
                    continue;
                CResultCar *car = (CResultCar *)g_slotCars[idx].car;
                CVec4 pos = car->m_matrix->row[3];
                pos.y = car->m_CC0->m_40->m_E84 + pos.y;
                if (!begun) {
                    begun = true;
                    HudBeginBatch();
                    Set2DMode(0);
                    Set2DStateB(0);
                    Set2DState8F(true);
                }
                DrawTagSprite(&pos, results, (unsigned short *)g_textBank->strings[1993 + place], s, (int)other,
                              (int)self, 0.0f, 0, 0, krHalfFrame);
            }
            if (begun) {
                if (g_2dBatchCount > 0)
                    Flush2D();
                HudEndBatch();
            }
        }
    }
}

// FUNCTION: 0x0018ee10
// esc160: the entry pushes need an aligned entry: HudBeginBatch 0x1C72F0 is NEED (ALIGN_NEED in its stand-in)
// and the driver calls this from a provider, as the game's realigning 0x1AE340 does.
void __stdcall DrawHudCarTags(void *arg)
{
    bool begun = false;
    if ((void *)g_session != (void *)&g_tracker) {
        int n = g_hudCarCount;
        for (int i = 0; i < n; i++) {
            CHudCar *car = g_hudCars[i];
            int id = BreakerId(&g_breakerState, (int)car);
            if (!begun) {
                begun = true;
                HudBeginBatch();
                Set2DMode(0);
                Set2DStateB(0);
                Set2DState8FOff();
            }
            car->DrawTag(i, arg, id, 0.5f, false);
        }
        if (begun) {
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        }
    }
}

// ---- p170_veh: 0x18EF10 ----
// What DrawTag reads of the car (CCarEntity's layout, vehicle/carentity.h, plus fields it lacks).
struct CTagHeightSrc { char pad00[0xE84]; float m_E84; };       // the object at (car+0xCC0)->+0x40
struct CTagHeightHolder { char pad00[0x40]; CTagHeightSrc *m_40; };
struct CTagRacerId { char pad00[0x1970]; CgsID m_1970; };       // the racer's car id
struct CHudCarView
{
    char              pad000[0x204];
    CMatrix          *m_matrix;         // +0x204 world matrix (row 3 = position)
    char              pad208[0x215 - 0x208];
    char              m_control;        // +0x215 1 = local human player
    char              pad216[0xCC0 - 0x216];
    CTagHeightHolder *m_CC0;            // +0xCC0
    char              padCC4[0x13F4 - 0xCC4];
    CTagRacerId      *m_racer;          // +0x13F4
    char              pad13F8[0x242A - 0x13F8];
    unsigned char     m_traffic;        // +0x242A traffic model index
};
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70 (physics_001.cpp)
extern const int g_hudCarText[];        // 0x003A00C8 text ids of the player cars' tag names (per car)
extern const int g_hudTrafficText[];    // 0x003A0970 text ids of the traffic models' tag names
extern float g_hudTagHeight;            // 0x00494E70
extern unsigned short g_hudTagName[64]; // 0x00494E78 (the last character is forced to 0)

// 0x18F060 (edx = position, nine stack arguments, ret 0x24): draws the tag.
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, bool moneyTag, float flagScale);

// esc524: with DrawTagSprite's pos in EDX (conv SAME) the height store before the pos copy scores 6 (was 19-20):
// the only difference left is the store of g_hudTagHeight, which the game puts after the car+0x204 load; a
// matrix pointer local and a height local both scored 33.
// esc565: MATCH (6 -> 0) with the source unchanged: harness/vehicle/vehicle_012.p170.cpp no longer escapes
// &g_hudTagHeight, so the store cannot alias car->m_matrix and VC hoists that load above it as the game does.
// FUNCTION: 0x0018ef10 ?DrawTag@CHudCar@@QAEXHPAXHM_N@Z
// History (before esc565, NONMATCHING): entry schedule: game loads height, then car+0x204, stores g_hudTagHeight, then movaps row 3; plus pos passed in EAX not EDX to DrawTagSprite; tried: pos before/after the height store, matrix/height/ref locals, no h local, += vs y + pos.y, pos.v copy; suspect: DrawTagSprite 0x18F060's own entry convention takes EAX, game EDX: fix that callee first; esc125: the height store before the pos copy gives the game's first loads but sinks the movaps store below the pushes (28), with the matrix pointer or the height in a local 54/28, and unescaping g_hudTagHeight 36; esc156: the game's second site 0x17E46C added to the driver (tags 0x735550, scale from memory, not 0.5): unchanged; `CVec4 pos = row3` initialised after the height store 57; best score 20 or lower)
void CHudCar::DrawTag(int idx, void *tags, int money, float scale, bool flag)
{
    CONV_STACK(money);
    CHudCarView *car = (CHudCarView *)this;
    CTagHeightHolder *h = car->m_CC0;
    CVec4 pos;
    g_hudTagHeight = h->m_40->m_E84;
    pos = car->m_matrix->row[3];
    pos.y += h->m_40->m_E84;
    unsigned short *text = (unsigned short *)((char *)tags + idx * 0x80 + 0x24);
    FormatMoney(text, money);
    int nameId;
    if (car->m_control == 1) {
        int i = FindCarIndex(car->m_racer->m_1970);
        nameId = i > -1 ? g_hudCarText[i] : 0x4E9;
    } else {
        int i = FindTrafficIndex(g_trafficCarIds[car->m_traffic]);
        nameId = i > -1 ? g_hudTrafficText[i] : 0x4E9;
    }
    const unsigned short *s = g_textBank->strings[nameId];
    unsigned short *d = g_hudTagName;
    *d = *s;
    for (;;) {
        if (*s == 0)
            goto copied;
        s++;
        unsigned short c = *s;
        d++;
        *d = c;
        if (d < &g_hudTagName[63])
            continue;
        g_hudTagName[63] = 0;
        break;
    }
copied:
    float flagScale = flag ? krFlagScale : 0.0f;
    DrawTagSprite(&pos, tags, text, -1, 0, 0, scale, money, 1, flagScale);
}

// ---- 0x18F060: one name tag / money tag ----
#include "frontend/feicons.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/fenode.h"
#include "score/combo.h"
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);     // 0x1C7C90 (game order, esc100)

// Tag colours (.data of this TU: 0x416830, 0x416840, 0x416850, 0x416860, 0x416870).
static __forceinline CVec4 TagV4(float x, float y, float z, float w)
{
    CVec4 r;
    r.v = _mm_set_ps(w, z, y, x);
    return r;
}
// (b4x) static bytes in the game: core/vec4init.h.
static SVec4Init kTagOrangeData = { 0.49f, 0.25f, 0.0f, 1.0f };        // 0x416830
static SVec4Init kTagRedData = { 0.5f, 0.0f, 0.0f, 1.0f };             // 0x416840
static SVec4Init kTagGreyData = { 0.5f, 0.5f, 0.5f, 1.0f };            // 0x416850
static SVec4Init kTagBlueData = { 0.125f, 0.25f, 0.5f, 1.0f };         // 0x416860
static SVec4Init kTagDimData = { 0.5f, 0.5f, 0.5f, 1.0f };             // 0x416870
#define kTagOrange ((const CVec4 &)kTagOrangeData)
#define kTagRed ((const CVec4 &)kTagRedData)
#define kTagGrey ((const CVec4 &)kTagGreyData)
#define kTagBlue ((const CVec4 &)kTagBlueData)
#define kTagDim ((const CVec4 &)kTagDimData)

template <class T> static inline T &TagAt(void *p, int off) { return *(T *)((char *)p + off); }

// A racer as DrawTagSprite reads it (byte offsets into the racer record).
#define TAG_STATE(r)    TagAt<int>(r, 0x134C)
#define TAG_FINISHED(r) TagAt<bool>(r, 0x1170)
#define TAG_PROGRESS(r) ((CRaceProgress *)((char *)(r) + 0x10D0))
#define TAG_COMBO(r)    ((CScoreCombo *)((char *)(r) + 0x11F4))
#define TAG_BUMP(r)     TagAt<float>(r, 0x16C4)
#define TAG_FLAG(r)     TagAt<int>(r, 0x1920)

// The view being rendered as the tags read it (g_graphicsManager.m_currentView, 0x4D6520): a CViewCamera (cg1/viewcamera.h)
// followed by the screen size and the clip planes.
struct CTagView
{
    CMatrix      matrix;                // +0x00 world -> view
    CVec2        offset;                // +0x40
    CVec2        viewWindow;            // +0x48
    CVec2        invWindow;             // +0x50
    char         pad58[0x78 - 0x58];
    int          width;                 // +0x78 pixels
    int          height;                // +0x7C
    int          m_80;
    float        nearZ;                 // +0x84
    float        farZ;                  // +0x88
};
// g_graphicsManager + 0x580 (0x4D66F0): the camera's world -> clip matrix.
#define TAG_CLIP_MATRIX (*(const CMatrix *)((const char *)&g_graphicsManager + 0x580))
struct CTagV3 { float x, y, z; };       // a point without w (RwV3d-like)
struct CTagV4 { float x, y, z, w; };    // an unaligned 4-vector (movups store)

// HAND-ASM: Criterion's point transform (v.x * row0 + row3 + v.y * row1 + v.z * row2), expanded at
// 0x18F161..0x18F19F: the pointers are read back from their stack homes as inline asm does, and the
// result is stored unaligned.
static __forceinline void TagTransformPoint(CTagV4 *out, const CTagV3 *v, const CMatrix *m)
{
#if defined(_M_IX86)
    __asm {
        mov     eax, v
        mov     ecx, m
        movss   xmm2, [eax]
        shufps  xmm2, xmm2, 0
        mulps   xmm2, [ecx]
        movss   xmm1, [eax+4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, [ecx+16]
        movss   xmm3, [eax+8]
        shufps  xmm3, xmm3, 0
        mulps   xmm3, [ecx+32]
        addps   xmm2, [ecx+48]
        mov     eax, out
        addps   xmm2, xmm1
        addps   xmm2, xmm3
        movups  [eax], xmm2
    }
#else
    out->x = v->x * m->row[0].x + m->row[3].x + v->y * m->row[1].x + v->z * m->row[2].x;
    out->y = v->x * m->row[0].y + m->row[3].y + v->y * m->row[1].y + v->z * m->row[2].y;
    out->z = v->x * m->row[0].z + m->row[3].z + v->y * m->row[1].z + v->z * m->row[2].z;
    out->w = v->x * m->row[0].w + m->row[3].w + v->y * m->row[1].w + v->z * m->row[2].w;
#endif
}

// The game calls TransformPoint (0x13CA0) and CVec4::operator= (0x116A0) out of line here: inline_depth(0)
// inside these helpers keeps them calls while the helpers themselves inline (esc254/esc517).
#pragma inline_depth(0)

// The bump bar's black frame (a function static, set member by member at first use) and its left offset in
// bar units (16.5, .rdata 0x3B1F44, copied into a guarded static).
struct CTagColour : CVec4
{
    CTagColour(float r, float g, float b, float a)
    {
        x = r;
        y = g;
        z = b;
        w = a;
    }
};
// w8c: the game's static is guarded and its first use stores the pool literal 16.5f (0x3B1F44; the .rdata pool, so
// not a named object): dynamic initialisation, which a function call (inlined afterwards) gives and a `static const
// float` initialiser does not (that one is folded into the data, no guard, no store).
static __forceinline float TagBarLeft() { return 16.5f; }

// Hands a set-up sprite to its draw callback.
static __forceinline void TagDrawSprite(CFeSpriteDef &spr, SFeIconRect &out)
{
    out.colour = spr.colour;
    out.pos = spr.pos;
    out.size = spr.size;
    ((void (*)(SFeIconRect *, void *))spr.draw)(&out, &spr.invSize);
}
#pragma inline_depth()

// m52x (98 -> 0, 32 builds): aspect, halfBar and line are plain float locals. Each conflicts with every other 4-byte slot, so they make
// a slot of their own in front of invWindow's, which window, rectPivot and rr join later: the game's [esp+0x40]. As members of
// `window` / of a CVec2 the slot came behind invWindow's and vp, window and the pivots stood in another order. The name line's
// text pointer: SetupStyledTextB takes (anchor, pivot, text, scale, style, ..), see frontend/feicons.h.
// Needed as they stand (each plainer form tried: 54 to 316): tri at function scope, the bar's height written out twice, `inv` as the
// bump bar's unit, `bar * 2.0f` again in the money line's call, `name = true` in both arms of case 5, `mine` set in two arms (it keeps
// the CurrentEvent call in front of EitherMet), TransformPoint called directly (its result is read through EAX).
// FUNCTION: 0x0018f060 (MATCH since m52x; history: esc524 1879 -> 1203, w9b 931, w12b 811, h11v 539, i1v 458, l1v 396, m46x 98)
// Draws one tag at world position *pos: a name tag (moneyTag false: a triangle marker when far, otherwise
// the text, a bump bar, a name line), or the money tag (text, money line, backdrop).
// `tags` is the per-car tag state block (state per car at [a], mode at +0x18, style at +0x20),
// `b` the racer the tag is for, `c` the local racer.
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, bool moneyTag, float flagScale)
{
    CTagView *view = (CTagView *)g_graphicsManager.m_currentView;
    // m46x: the order of these definitions gives the variables their numbers, and with them the operand order of the products below
    CVec2 tri[3];               // the triangle marker (a slot of its own, [esp+0x128] in the game)
    CVec2 window = view->viewWindow;
    CVec2 invWindow = view->invWindow;
    CMatrix viewM = view->matrix;
    float w = (float)view->width;
    float h = (float)view->height;
    float halfW = 0.0f, halfBar = 0.0f;     // m52x: half the marker's width, half the bar's height; first named here, so `sx + halfW`, `sy + halfBar` read sx / sy first
    bool chevron = false;       // draw the bump bar
    bool name = false;          // draw the racer's name line
    float inv = invWindow.y / w;                      // later 1 / z, then the bump bar's unit
    float aspect = inv * window.x * h;                // the bar-height scale
    CVec2 zero(0.0f, 0.0f);     // the triangle's origin
    CVec2 anchor;               // the text position
    CVec2 textScale;            // m52x: a local of its own (was invWindow written again)
    float nearZ = view->nearZ;
    float farZ = view->farZ;
    CMatrix clipM = TAG_CLIP_MATRIX;
    CTagV3 p = *(CTagV3 *)pos;
    CTagV4 clip;
    TagTransformPoint(&clip, &p, &clipM);

    if (b != 0) {
        if (!TagAt<char>((void *)b, 0x19A8))
            return;
        if (TAG_STATE((void *)b) == 0)
            return;
    }
    CVec4 vp;                   // the tag in view space; x and y are then replaced by the screen position
#pragma inline_depth(0)         // the call written here, not through TagViewPoint: its result is read through EAX
    vp.v = TransformPoint(viewM, *pos).v;
#pragma inline_depth()
    float z = vp.z;
    if (z <= nearZ)
        return;
    if (farZ <= z)
        return;

    bool box;                   // draw the triangle marker instead of the text
    if (moneyTag)
        box = false;
    else {
        if (((int *)tags)[a] == 0) {
            box = true;
            if (z < krTagBarZ && ((int *)tags)[6] == 1) {
                box = false;
                ((int *)tags)[a] = 1;
            }
        } else {
            box = false;
            if (krTagBarZ < z && ((int *)tags)[6] == 1) {
                box = true;
                ((int *)tags)[a] = 0;
            }
        }
    }
    inv = 1.0f / z;
    vp.x = vp.x * inv * w;
    vp.y = vp.y * inv * h;
    float cw = (1.0f + (z - krTagNearestZ) * 0.013513514f) * invWindow.x * inv * w * 0.75f;    // marker width
    if (krTagMaxWidth < cw)
        cw = krTagMaxWidth;
    vp.y -= cw * aspect * 0.33333334f;                // m46x: the bar's height written out here and again below, not
    float bar = cw * aspect * 0.33333334f;            // through `bar`: this places bar's store and its register
    const float &sx = vp.x, &sy = vp.y;
    float tagH = invWindow.y * inv;
    tagH *= h;
    tagH *= g_hudTagHeight;
    tagH *= 0.5f;
    if (cw * -krTagHalf > sx)
        return;
    if (bar * -krTagHalf > sy)
        return;
    if (cw * krTagHalf + w < sx)
        return;
    halfBar = bar * krTagHalf;
    if (halfBar + h < sy)
        return;
    Set2DTexelBias(clip.z, clip.w);

    CVec4 col1, col2;
    CFeSpriteDef spr;           // every text and rectangle sprite of the tag
    SFeIconRect out;            // the transformed rectangle handed to its draw callback
    float alpha = krTagFullAlpha;
    if (moneyTag) {
        // Money tag: the colour follows the amount, the fade follows the tag's scale.
        if (money <= 2500)
            col1 = g_hudManager.white * kTagDim;
        else if (money <= 10000)
            col1 = kTagOrange;
        else
            col1 = g_hudManager.colourLo * kTagDim;
        col2 = kTagGrey;
        if (scale < krTagFadeOutScale) {
            if (scale < 0.5f)
                alpha = scale * 2.0f;
            if (krTagFullScale < scale)
                alpha = (krTagFadeOutScale - scale) * 2.0f;
            if (alpha < 0.1f)
                alpha = 0.0f;
        } else
            alpha = 0.0f;
        chevron = false;
        name = false;
        col2.w = alpha;
    } else {
        switch (((int *)tags)[8]) {
        case 1:
            col1 = kTagBlue;
            box = true;
            if (TAG_FLAG((void *)b) == 0)
                name = true;
            break;
        case 2:
            if (TAG_STATE((void *)b) == 3)
                box = true;
            if (TAG_FLAG((void *)b) == 0)
                name = true;
            if (TAG_PROGRESS((void *)c)->EitherMet(TAG_PROGRESS((void *)b)))
                col1 = kTagRed;
            else if (b == TAG_COMBO((void *)c)->CurrentEvent())
                col1 = kTagOrange;
            else
                col1 = g_hudManager.textColour * kTagDim;
            break;
        case 4: {
            if (TAG_STATE((void *)b) == 3)
                box = true;
            bool mine;          // set in two arms: keeps the CurrentEvent call in front of EitherMet, as the game
            if (b == TAG_COMBO((void *)c)->CurrentEvent())
                mine = true;
            else
                mine = false;
            if (TAG_PROGRESS((void *)c)->EitherMet(TAG_PROGRESS((void *)b)))
                col1 = kTagRed;
            else if (mine)
                col1 = kTagOrange;
            else
                col1 = g_hudManager.textColour * kTagDim;
            name = true;
            break;
        }
        case 5:
            if (TAG_STATE((void *)b) == 3)
                box = true;
            if (TAG_FINISHED((void *)b)) {
                col1 = kTagRed;
                name = true;    // m46x: in both arms, so the store stands in front of the jump (as the game) and `b` keeps ESI
                box = true;
            } else {
                col1 = kTagGrey;
                name = true;
            }
            break;
        case 3:
            chevron = !box;
            box = true;
            if (0.1f >= TAG_BUMP((void *)b))
                col1 = kTagRed;
            else
                col1 = kTagBlue;
            break;
        }
        // Fade out with the distance (the far limit is shorter in the 0x5A3759 mode) and very close up.
        if (g_fe_5A3759) {
            if (krTagMaxZCrash < z)
                return;
            if (krTagFadeZCrash < z)
                alpha = 1.0f - (z - krTagFadeZCrash) * 0.04f;
        } else {
            if (krTagMaxZ < z)
                return;
            if (krTagFadeZ < z)
                alpha = 1.0f - (z - krTagFadeZ) * 0.04f;
        }
        if (z < krTagSolidZ) {
            if (z < krTagHideZ)
                return;
            alpha = (z - krTagHideZ) * alpha * 1.4285713f;
        }
        if (alpha > 1.0f)
            alpha = krTagFullAlpha;
    }
    col1.w = alpha;

    if (box) {
        // The triangle marker.
        halfW = cw * 0.3f;
        tri[0].x = sx - halfW;
        tri[0].y = sy - halfBar;
        tri[1].x = sx + halfW;
        tri[1].y = sy - halfBar;
        tri[2].x = sx;
        tri[2].y = sy + halfBar;
        Draw2DStrip(&col1, &zero, tri, 3);
    } else {
        // The tag text (the money amount for a money tag).
        if (cw < krTagMinWidth)
            cw = krTagMinWidth;
        if (bar < krTagMinHeight)
            bar = krTagMinHeight;
        float lineH = bar * 2.0f;
        anchor.x = sx;
        anchor.y = sy - bar;
        if (moneyTag) {
            textScale.x = krTagTextWidth;
            textScale.y = krTagTextWidth;
        } else {
            textScale.x = 0.03f;
            textScale.y = 0.03f;
        }
        CVec2 pivot(flagScale, 0.0f);
        spr.SetupStyledText(0.0f, 0.0f, lineH, text, &anchor, &pivot, &textScale, 2, &col1, g_graphicsManager.m_font);
        TagDrawSprite(spr, out);
    }

    if (moneyTag) {
        // The car's name under the amount, and the bar beside both.
        float line = bar * krTagLines;        // the height of a text line; the call's own `bar * 2.0f` keeps the product in SSE (m46x)
        anchor.x = sx;
        anchor.y = sy - bar;
        textScale.x = krTagTextWidth;
        textScale.y = krTagTextWidth;
        CVec2 pivot(0.0f, krTagFullAlpha);
        spr.SetupStyledText(0.0f, 0.0f, bar * 2.0f, g_hudTagName, &anchor, &pivot, &textScale, 2, &col2, g_graphicsManager.m_font);
        TagDrawSprite(spr, out);

        anchor.x = sx - 10.0f;
        anchor.y = sy - bar - line * 0.9f;
        CVec2 size(4.0f, line + tagH + bar);
        anchor.x -= 0.45f;
        anchor.y -= 0.45f;
        CVec2 rectPivot(0.0f, 0.0f);
        spr.SetupRect(&anchor, &rectPivot, &size, &col2);
        TagDrawSprite(spr, out);
    }

    if (chevron) {
        // The bump bar: a black frame, filled to the racer's bump amount.
        static float s_scale = TagBarLeft();       // 0x754BB0 (guard bit 1 of 0x754BB4)
        static CTagColour s_black(0.0f, 0.0f, 0.0f, 1.0f);    // 0x754BA0 (guard bit 2)
        inv = cw * 0.015625f;   // the bar's unit
        if (inv < 0.5f)
            inv = 0.5f;
        float base = inv * 16.0f + sy;
        CVec4 barCol;
        if (0.1f >= TAG_BUMP((void *)b))
            barCol = kTagRed;
        else
            barCol = g_hudManager.textColour * kTagDim;
        float x0 = sx - s_scale * inv;
        CVec2 rr[2];
        rr[0].x = x0;
        rr[0].y = base - inv;
        rr[1].x = inv * 34.0f + x0;
        rr[1].y = inv * 5.0f + base;
        CVec2 org(0.0f, 0.0f);
        Draw2DFlatRects(&s_black, &org, rr, 1);
        rr[0].x = x0 + inv;
        rr[0].y = base;
        float fill = TAG_BUMP((void *)b) * 32.0f;
        rr[1].x = fill * inv + rr[0].x;
        rr[1].y = inv * 4.0f + base;
        CVec2 org2(0.0f, 0.0f);
        Draw2DFlatRects(&barCol, &org2, rr, 1);
    }

    if (name) {
        // The racer's name above the tag.
        if (bar < krTagMinHeight)
            bar = krTagMinHeight;
        float lineH = bar * 2.0f;
        anchor.x = sx;
        if (box)
            anchor.y = sy - (bar * 0.5f - 1.0f);
        else
            anchor.y = sy - (lineH * 0.5f - 1.0f);
        textScale.x = 0.03f;
        textScale.y = 0.03f;
        CVec2 pivot(0.5f, 1.0f);
        unsigned short *who = (unsigned short *)((char *)b + 0x1984);      // the racer's name
        spr.SetupStyledTextB(0.0f, 0.0f, lineH, &anchor, &pivot, who, &textScale, 2, &col1, g_graphicsManager.m_font);
        TagDrawSprite(spr, out);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_hudTagHeight;                                    // 0x00494E70
unsigned short g_hudTagName[64];                         // 0x00494E78
// ==== end of data ====
