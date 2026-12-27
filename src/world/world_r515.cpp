// world_r515. Part of trafficmodels.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "world/trafficnet.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/statustable_aae48.h"
#include "game/gameobj.h"
#include "hud/racestate.h"
#include "vehicle/entitytable.h"
#include "physics/corona.h"

// The file's own constants, in the game's order (row 515 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krHalfWidth           = 0.5f;
const float krMinStreakSize       = 1.5f;
const float krTrafficDrawDistance = 275.0f;

extern const float krCarRangeSq = krTrafficDrawDistance * krTrafficDrawDistance; // 0x0060E944 75625 275 m squared

// f38m, Streak 0x1A55D0 (25 holds): CONV_STACK on origin / vel / racer in all 7 combinations, each with both add
// orders: 25-35 (only vel alone keeps 25). The origin load is hoisted in front of the t store with or without the
// pin. FxGlowStreak's parameter order (include/physics/corona.h) is the untested lead for the call set-up, after
// the StepLaneSpan / NextTable result (docs/research/batches/f38m.md).
// f38o: that lead is closed. The call set-up already has the game's instruction order (size, vel, &pos, owner
// pushed, then b in ECX and a in EAX = the declaration right to left); only the scratch registers differ (game vel
// ECX / size EAX / &pos EDX), which follows from the first half: the game loads `racer` into EDX before the multiply
// while pt is still live in EAX. Also 25-55: pos-first add 29, origin / racer->pos pointer locals 29, the vector
// locals declared first 29, the size expression in the argument list 32, pos computed before up 55.
extern struct CB3EffectsManager g_effectsManager;  // 0x005A9A00
#define g_corona IN_OBJECT(g_effectsManager, 0, char (*)[])  // 0x005A9A00
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"
#include "core/matrix.h"
#include "core/maths.h"
#include <string.h>
#include "assets/idlist.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "assets/trackregion.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"

#define tw this
#undef tw
#include "world/trafficaxle.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "world/worldstream.h"
#include "cg1/math_001.h"
#include "render/water.h"
#include <stdlib.h>
struct CModelBlurState;
struct SModelBlurLights;
#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[])  // 0x007397C8 (0x1CC each, by view)
#define g_racePlayerRacer73BB8C IN_OBJECT(g_world, 0x12d18c, char (*)[])  // 0x0073BB8C (0x27E0 per view: the view's racer)
extern char g_blurSlotTable[];  // 0x004D6C90
#define g_modelBlurState IN_OBJECT(g_blurSlotTable, 0, CModelBlurState *)  // 0x004D6C90
#define g_flowFlagsC20 IN_OBJECT(g_game, 0x295a0, unsigned char (*)[])  // 0x004D0740 (g_playerFlows[n]+0xC20, stride 0xC50)
#include "core/vec4init.h"
extern SVec4Init g_axisXData;  // 0x004175F0 (1, 0, 0, 0)
#define g_axisX ((CVec4 &)g_axisXData)
extern SVec4Init g_axisYData;  // 0x00417600 (0, 1, 0, 0)
#define g_axisY ((CVec4 &)g_axisYData)
extern CB3EffectsManager g_effectsManager;                                   // 0x005A9A00
extern SVec4Init g_glowVecsData[];  // 0x00417620 (glow colours red / amber / green, then origin offsets (0,0.5,0) (0,-0.5,0))
#define g_glowVecs ((CVec4 *)g_glowVecsData)
void SetupModelBlur(SModelBlurLights *s);                // 0x31690 (this=EDI)
void ResetBlurDeviceState();                             // 0x31800
void __stdcall DrawModelAtLod(CModelBlurState *state, CMatrix *placement, void *block, int lod);   // 0x303D0
#define TF(T, p, off) (*(T *)((char *)(p) + (off)))

// A drawn traffic car: sorted by distance (CompareByFloat4), then by model (CompareByKeyByte9).
struct STrafficDraw
{
    char          *d;                   // +0x00 the driver
    float          dist2;               // +0x04
    signed char    lod;                 // +0x08
    unsigned char  model;               // +0x09
    char           pad[2];
};
// A drawn flow car (16 bytes): sorted by distance, then by the dword at +0xC, which the game never writes.
struct SFlowDraw
{
    char          *car;                 // +0x00
    float          dist2;               // +0x04
    int            lod;                 // +0x08
    int            key;                 // +0x0C (uninitialised in the game)
};
// esc452: each draw list keeps its count right after its array (game frame: list +0x180 / count +0x480, VIPs
// +0x484 / +0x544, flow +0x548 / +0x948), so the count is re-read after every store through the array.
template <class T, int N> struct SDrawList
{
    T              e[N];
    int            n;
};
// The batch the stream's blocks fill (AddDriverToBatch) and the per-entry visibility bytes. The game keeps
// only the part from +0x7D0 on (CDriverBatch pads the front so the field offsets are the game's).
struct SViewBatch
{
    CMatrix3       matrices[9];         // +0x7D0
    int            ids[9];              // +0x980
    unsigned char  vis[12];             // +0x9A4
    int            count;               // +0x9B0
};

// The game's frame object: the draw lists sit in the 0x7D0 bytes in front of the batch, and the whole object is
// the CDriverBatch the stream's blocks fill (w8c: the lists + batch at one address, 0x9B4 bytes; the batch
// pointer is the frame's address, `lea edx,[esp+0x180]`, not a runtime `&sb - 0x7D0`).
struct SRenderFrame
{
    SDrawList<STrafficDraw, 64> list;       // +0x000 (count +0x300)
    SDrawList<STrafficDraw, 16> vip;        // +0x304 (count +0x3C4)
    SDrawList<SFlowDraw, 64>    flow;       // +0x3C8 (count +0x7C8)
    SViewBatch                  sb;         // +0x7D0
};

// Whether the batch entry for driver id `s` is visible: the game's exits leave a found id to the visibility test
// and an absent one to the caller's `continue` (no second i < count compare).
static __forceinline unsigned char BatchShows(const SViewBatch &sb, signed char s)
{
    for (int i = 0; i < sb.count; i++) {
        if (sb.ids[i] == s)
            return sb.vis[i];
    }
    return 0;
}

// Whether the stream block slot that holds entry `id` shows (flags & 3); an entry in no slot shows.
static __forceinline unsigned char StreamBlockShows(char *stream, int id)
{
    for (int j = 0; j < 0x11; j++) {
        if (TF(int, stream, 0xC4 + j * 4) == TF(int, stream, 0x17C + id * 4))
            return (TF(unsigned char, stream, 0x58 + j * 2) & 3) != 0;
    }
    return 1;
}

// w52c: LengthSq's result slot is one function-level scratch `t` for both call sites (the game's two squared-length
// temporaries share a frame slot; per-expansion locals get one each).
static __forceinline float DistSq4(const CVec4 &a, const CVec4 &b, float &t)
{
    CVec4 d;
    d.v = _mm_sub_ps(a.v, b.v);
    __m128 sq = _mm_mul_ps(d.v, d.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    _mm_store_ss(&t, len);
    return t;
}

// 0x314F0 (EDI = the draw view at car+0x1360, the pushed flag block at car+0x13E0): the frustum test of the
// view's sphere (+0x30, radius = model+0x14) into view+0x5B, and whether any wheel of the flag block shows 3.
// esc568: RenderTraffic aligns; its direct FxSub187C70 calls took that function's EBX param away in ltcgfull
// (esc57/esc65). Called through a forceinline helper, which carries no aligned context (esc500).
static __forceinline void RenderTraffic_CarFx(char *car) { FxSub187C70(&g_effectsManager, car, 0); }

void __stdcall PrepareTrafficView(char *view, char *flags);   // 0x314F0 (view=EDI; src/render/radialblur.cpp)

// The frustum test of a drawn car's view part (a traffic driver's starts at +0x70, a player car's at +0x1360): the
// sphere at +0x30 with the model's radius; the result is kept at +0x5B. The first lines of 0x314F0, expanded here.
static __forceinline unsigned char ViewVisible(char *view)
{
    CVec4 sphere;
    sphere.x = TF(float, view, 0x30);
    sphere.y = TF(float, view, 0x34);
    sphere.z = TF(float, view, 0x38);
    sphere.w = TF(float, TF(char *, view, 0x40), 0x14);
    unsigned char vis = (unsigned char)SphereInFrustum(&sphere, (const CFrustumPlanes *)g_graphicsManager.m_viewFrustum);
    TF(unsigned char, view, 0x5B) = vis;
    return vis;
}

// A traffic LOD distance, scaled for the current view and squared.
static __forceinline float LodDist2(float lod)
{
    float d = lod;
    d *= TF(float, g_graphicsManager.m_currentView, 0x90);
    return d * d;
}
#include "world/trafficjunction.h"
#include "core/startvalue.h"
#include "core/vec4init.h"
extern SVec4Init g_axisXData;
extern SVec4Init g_axisYData;
extern SVec4Init g_glowVecsData[5];

// FUNCTION: 0x001a4420
// Found by tools/permuter.py: the dst->row alias (tmp2/tmp0) is what makes the row stores use the folded
// [ecx+eax+0x7D0] addressing before the dst lea, as the original does.
void AddDriverToBatch(CB3TrafficVehicle *driver, int id, CDriverBatch *batch)
{
    CVec4 t;
    t.v = driver->m_matrix.row[0].v;
    CMatrix3 *dst = &batch->matrices[batch->count];
    CMatrix3 *tmp2 = dst;
    CVec4 *tmp0 = tmp2->row;
    dst->row[0].v = t.v;
    t.v = driver->m_matrix.row[1].v;
    dst->row[1].v = t.v;
    t.v = driver->m_matrix.row[2].v;
    tmp0[2].v = t.v;
    batch->ids[batch->count] = id;
    batch->count++;
}

// FUNCTION: 0x001a4490
int FindDriverInBatch(const float *pos, CDriverBatch *batch)
{
    int i = 0;
    if (batch->count > 0) {
        float x = pos[0];
        float z = pos[2];
        do {
            const CMatrix3 *m = &batch->matrices[i];
            CVec4 r;
            r.v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(m->row[0].v, _mm_load1_ps(&x)),
                                        _mm_mul_ps(m->row[1].v, _mm_load1_ps(&z))), m->row[2].v);
            if (!(r.x < 0.0f) && !(r.y < 0.0f) && !(r.z < 0.0f) && !(r.w < 0.0f))
                return batch->ids[i];
            i++;
        } while (i < batch->count);
    }
    return -1;
}

// FUNCTION: 0x001a4540 (matches with the ddc stand-ins (esc239); earlier notes: orig loads the 1.0 constant first (XMM1) and computes t=1-cos before the negation, then the scheduling/XMM homes of the later 1-diag terms follow; mine loads 1.0 into XMM0 after the negation; tried: -axis+1 in one expression, split neg/add/mul, t before/after the vector copy, += with set1, (-axis+1)*(1-v.y) one expression (92), `float one` local, t from sc, s local, 0.0f-ns, diag rows first; suspect: t/1.0 scheduled across the operator- asm block - orig keeps t live across it; best score 60)
// Rotation by `radians` about an axis-aligned unit axis (the cross terms of a general axis rotation are
// dropped, so `axis` must have a single non-zero component). Returned by value (hidden slot in EAX).
// Rotation matrix about a unit axis (axis components act as 0/1 selectors) by `radians`.
CMatrix AxisAlignedRotation(const CVec4 &axis, float radians)
{
    CVec4 sinCos;
    sinCos.x = Sin(radians);
    sinCos.y = Cos(radians);
    CVec4 angle = sinCos;
    float one = 1.0f;
    angle.y = one - angle.y;
    CVec4 diagonal = -axis;
    diagonal = diagonal + one;
    diagonal *= angle.y;
    CMatrix rotation;
    CVec4 axisSin = axis * angle.x;
    rotation.row[0].x = one - diagonal.x;
    rotation.row[0].y = axisSin.z;
    rotation.row[0].z = -axisSin.y;
    rotation.row[1].x = -axisSin.z;
    rotation.row[1].y = one - diagonal.y;
    rotation.row[1].z = axisSin.x;
    rotation.row[2].x = axisSin.y;
    rotation.row[2].y = -axisSin.x;
    rotation.row[2].z = one - diagonal.z;
    rotation.row[3].v = _mm_setzero_ps();
    return rotation;
}

// FUNCTION: 0x001a46b0
int CompareByFloat4(const void *a, const void *b)
{
    float x = ((const float *)a)[1];
    float y = ((const float *)b)[1];
    if (y > x)
        return -1;
    return 1;
}

// FUNCTION: 0x001a46d0
int CompareByKeyByte9(const void *a, const void *b)
{
    char x = ((const char *)a)[9];
    char y = ((const char *)b)[9];
    return (x >= y) ? 1 : -1;
}

// FUNCTION: 0x001a46f0
int CompareByKeyDword12(const void *a, const void *b)
{
    return ((const unsigned *)a)[3] < ((const unsigned *)b)[3] ? -1 : 1;
}

// i9v 396 -> 152 (14 rows without stack slots, was 86): the visibility block as one inline on the view part at d+0x70 (lod keeps EBX:
// 338), the +0x373E4 store in each arm (282), vis read back from the view (248), `d = lod; d *= scale` (234), the second light
// loop's cross product scaled with *= (200), the stream array indexed again at ForEachB (159), the mask word by index (149), the
// flow copy in the game's order (152). Left: scalar slots, vel / origin of the two light loops share slots in the game.
// h16c: 428 holds over 33 single changes and two climbs (LOD test shape, list entries through an inline, the glow pointer,
// matrix rows, light loop, sort keys).
// h18c (396 holds, 23 forms): lod / dsq per loop 400-405, the +0x373E4 store in two arms 400, the flow copy storing the car
// first (the game's order, 0x1A4F20) 399, one vel / origin pair for both glow loops 567, `word` read through maskp 452.
// k1v 149 -> 5: one vel / origin pair for both light loops, together with the model box as one object `bb` (430 without it; as CVec4[2] the link calls the array constructor)
// and the two squared LOD distances as one array, far first (325 -> 56); one counter `i` shared by the flow scan, the near-list model
// loop and the two effect loops (30 -> 10); the flow copy loop as a pointer to the lod member (10 -> 5). Left: the two LOD
// products load [view+0x90] first (the game the global: arrays, struct members, references, a member inline all the same), and
// [k + ids] in the first light loop (11 index forms).
// m3s: 5 -> 1 found, not used: both globals read through a volatile access (`LodDist2(*(MATCH_VOLATILE float *)&g_graphicsManager.m_trafficLodNear)`)
// are loaded first as in the game. The last row, [k + ids] at 0x1A53B8, holds over 40 more forms (typed records, swapped sums,
// equal arms, references, the counter outside, an inline, the counter shared).
// m5s, m8s, m11s: 50 more changes of blocks, index forms and borders: 1.
// m17s: 5 -> 0: m3s's volatile reads, and at the last row the list's own address plus k renamed by equal arms (13 forms).
// FUNCTION: 0x001a4710 ?RenderTraffic@@YGXPAVCB3TrafficSystem@@H@Z (older notes: j1v 149: the flow copy loop writes the lod first, 152 -> 149; left are stack slots; h17c 428 -> 396: DrawModelAtLod takes the lod last (403 -> 396); the wheel matrix a named local copied once after the
// switch, for the pointer to a by-value result; a store in each arm 604-671. h12c 648 -> 428: the LOD distances through one inline (the globals load first), the box
// point `lp` declared with the box and assigned (frame 0xE74, the game's), the flow copy loop reads the lod first, the
// near list's matrix as one CMatrix copy, the effect loops' car pointer moved to the frame (+0x70 / +0x1360). About 700
// climbed forms. Left: lod / model homes in the near list, the two glow loops (one shared vel / origin pair in the game),
// DrawModelAtLod's lod loaded before the pushes. w52c 591 -> 585:`dsq` (the LengthSq result slot of DistSq4, now a by-reference scratch) and `lod` are function-level locals shared by the near-list and flow loops (591 -> 589 -> 585); the game's d2 temp and lod share ONE frame slot ([esp+0x10], d2 reloaded into XMM6 before lod is stored), ours keeps them in two (0x14 / 0x1c); tried no gain: `float far2, near2` declared far-first (589); the low-scalar area still differs (game S0 = 24 refs: sb walker / k / loop pointers share [esp+0xc], ours spreads them over three slots); w47b 712 -> 591: (1) the three "find the entry, then test it" scans are loops that LEAVE on a hit (helpers BatchShows / StreamBlockShows: `for (..) if (ids[i] == s) return vis[i]; return 0;`), so the game's exits are a found-id test and a not-found `continue` with no second `i < count` compare (712 -> 664, instruction counts 913/913); (2) `nf = flow.n` is read after the first copy loop (-> 627), not together with `n`; (3) the model's box pair through one pointer `const CVec4 *box = (const CVec4 *)(model + 0xE80); box[0], box[1]` (the game's `add eax,0xE80` then `[eax+0x10]`: -> 591). Tried, no gain: `stream` formed first thing (717: the imul moves up, the game loads `view` into EDX at entry and forms the stream later), `CVec4 lp; lp = TransformPoint(..)` (704), sphere xyz read through a typed struct view (642: the `lea ebx,[edi+0xa0]` CSE stays), `fx = car + 0x70` before the flag test (no change), DistSq4 for the near list (same code as the open-coded sub + LengthSq, kept). Left: the CSE of &d->pos (`lea ebx,[edi+0xa0]` + pos vector held in XMM6 across the FindDriverInBatch call) takes EBX so lod spills to [esp+0xc] and d2 sits in XMM7 where the game has XMM6 (the game's lea is just the ecx argument and dies at the call); frame slot order (lods/flowLods at 0x54/0x98 where the game has 0x60/0x120); the second glow loop's head loads g_glowVecs[0] into a stack temp early; earlier: w38 712, no change (re-measured: 913 game / 916 ours insns, mnemonic skeleton diff 93; the only structural block is the draw-list frame copy after the flow loop; the rest is register homes: the game pushes ESI/EBX after the eye copy (ours before it), eye is copied through ESI where ours uses EDX, i = ESI / zero = EBX swapped, near2/far2 operand order); w29b 765 -> 712: the stream-block visibility byte is assigned per branch (no `v = 1` pre-initialisation: it cost `mov dl,1` up front where the game has `mov al,1` only on the not-found exit and a shared out-of-line `test byte [..+0x58],3; setne al`): `if (!stream[0x44]) v = 1; else if (id == -1) v = 0; else { j = first match (while loop); v = j < 0x11 ? (flags & 3) != 0 : 1; }`; left: i/zero registers swapped in the first loops (game i = ESI, zero = EBX, lod = EBX later; ours i = EBX, zero = ESI, lod on the stack), the flow loop's `i = 0` is `xor ebx,ebx; cmp [n],ebx; mov [esp+0xc],ebx` in the game (ours folds to `test eax,eax; mov [esp+0xc],0`); tried w29b: near2/far2 as `g * scale` or `scale * g` (VC loads [view+0x90] first either way, the game loads the global first: 772), `extern inline` on the SphereInFrustum stand-in (810, 45 worse); w11b 798 -> 765: cam scale read twice through g_graphicsManager.m_currentView (no camScale local: the game's mulss takes [view+0x90] as a memory operand), no `pos` reference, the stream pointer formed just before ForEachB (the game stores it after the count stores), the wheel result rows loaded into four locals before the destination address is formed (game: 4 loads, then 4 stores). Open: (1) the game reloads [d+0xB0] for the radius after the SphereInFrustum call and the byte store, ours keeps the model pointer in EBX; a stand-in that writes memory (`g_sR = 0;` in harness/world/trafficmodels.render.cpp SphereInFrustum) reloads it like the game and scores 10 lower, but the real body is call-free and read-only, so it was not kept; (2) lod is spilled to [esp+0xc] because the lea of &d->pos takes EBX; (3) spinA/steer matrix slot order, scalar slot order (racer / near2 / far2 / d2 at the game's 0x14 / 0x24 / 0x20 / 0x10), the glow loop's word/maskp slots. w8c 1424 -> 798: frame object SRenderFrame (lists + batch, the game's 0xE74 frame with every slot at the game's offset), PrepareTrafficView 0x314F0 called not inlined, wheel arms with own temporaries, DistSq4 = LengthSq, field-wise list appends, no model/fl locals. Left: lod and the model pointer compete for EBX (game: lod in EBX, model re-read after the sphere test), visibility byte in DL, scheduling. esc452 (1897 -> 1424): draw lists as {array; count} structs (the vip append loop was a rep movsd memcpy), wheel matrix memcpy -> CMatrix assignment. Older: whole function written from the disassembly, callees at their game conventions, frame 0xE84 vs 0xE74; aligned LCS of the two instruction streams only 0.22 (stack slots and register homes of the three 12/16-byte lists and the batch differ throughout); tried: AxisAlignedRotation results copied (m = f()) instead of initialised, the batch as a CDriverBatch cast with the 0x7D0 pad removed)
void __stdcall RenderTraffic(CB3TrafficSystem *traffic, int view)
{
    char *tw = (char *)traffic;
    char *cam = TF(char *, g_graphicsManager.m_currentView, 0x68);
    CVec4 eye = TF(CVec4, cam, 0x30);
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (!*(int *)tw || !g_graphicsManager.m_trafficDrawOn)
        return;
    float lodDist2[2];                          // far, near
    // matching (m3s, m17s): volatile reads, the game loads the two tunables before the view's scale
    lodDist2[1] = LodDist2(*(MATCH_VOLATILE float *)&g_graphicsManager.m_trafficLodNear);
    lodDist2[0] = LodDist2(*(MATCH_VOLATILE float *)&g_graphicsManager.m_trafficLodFar);
    int racer = g_racePlayerRacer73BB8C[view * 0x27E0];

    SRenderFrame frame;
    SViewBatch &sb = frame.sb;
    SDrawList<STrafficDraw, 64> &list = frame.list;
    SDrawList<STrafficDraw, 16> &vip = frame.vip;
    SDrawList<SFlowDraw, 64> &flow = frame.flow;
    CDriverBatch *batch = (CDriverBatch *)&frame;
    sb.count = 0;
    list.n = 0; vip.n = 0; flow.n = 0;
    CWorldStream *stream = &g_worldStreams[view];
    g_worldStreams[view].ForEachB((CWorldStream::BlockFn)AddDriverToBatch, &frame);
    for (int i = 0; i < sb.count; i++) {
        unsigned char v;
        int id = sb.ids[i];
        if (!TF(char, stream, 0x44)) {
            v = 1;
        } else if (id == -1) {
            v = 0;
        } else {
            v = StreamBlockShows((char *)stream, id);
        }
        sb.vis[i] = v;
    }

    for (int k = 0; k < traffic->m_36350[racer]; k++) {
        char *d = (char *)traffic->m_drivers[traffic->m_racerFlag[racer][k]];
        unsigned char fl = TF(unsigned char, d, 0x174);
        if (!(fl & 1))
            continue;
        float dsq;
        float d2 = DistSq4(((CB3TrafficVehicle *)d)->m_matrix.row[3], eye, dsq);
        if (d2 > krCarRangeSq && !(fl & 4))
            continue;
        int lod = d2 > lodDist2[1] ? 0 : (d2 > lodDist2[0] ? 1 : 2);
        const float *at = &TF(float, d + 0x70, 0x30);
        if (fl & 4) {
            TF(signed char, d, 0xCA) = (signed char)FindDriverInBatch(at, batch);
        } else {
            signed char s = (signed char)FindDriverInBatch(at, batch);
            TF(signed char, d, 0xCA) = s;
            if (!BatchShows(sb, s))
                continue;
        }
        ViewVisible(d + 0x70);
        unsigned char vis = TF(unsigned char, d, 0xCB);
        if (!vis)
            continue;
        unsigned char inside = 0;
        if ((*(unsigned __int64 *)(g_flowFlagsC20 + view * 0xC50) & 4) && vis == 1) {
            float r = TF(float, TF(char *, d, 0xB0), 0x14);
            if (r * r > d2) {
                CMatrix m;
                m = ((CB3TrafficVehicle *)d)->m_matrix;
                NormaliseLook(&m);
                // The model's box in one object. Not a CVec4[2]: the whole-program link calls the array constructor for it.
                struct SModelBox { CVec4 hi, lo; } bb;
                CVec4 lp;
                const CVec4 *box = (const CVec4 *)(TF(char *, d, 0xB0) + 0xE80);
                bb.hi.v = box[0].v;
                bb.lo.v = box[1].v;
                lp = TransformPoint(m, eye);
                inside = lp.x >= bb.lo.x && lp.y >= bb.lo.y && lp.z >= bb.lo.z
                    && bb.hi.x >= lp.x && bb.hi.y >= lp.y && bb.hi.z >= lp.z;
            }
        }
        if (!inside) {
            if (TF(unsigned char, d, 0x174) & 4) {
                if (vip.n < 16) {
                    vip.e[vip.n].lod = lod;
                    vip.e[vip.n].d = d;
                    vip.e[vip.n].dist2 = d2;
                    vip.e[vip.n].model = TF(unsigned char, d, 0x176);
                    vip.n++;
                }
            } else {
                if (list.n < 64) {
                    list.e[list.n].lod = lod;
                    list.e[list.n].d = d;
                    list.e[list.n].dist2 = d2;
                    list.e[list.n].model = TF(unsigned char, d, 0x176);
                    list.n++;
                }
            }
            TF(unsigned char, d, 0x17A) &= 0xFD;
        } else {
            TF(unsigned char, d, 0x17A) |= 2;
        }
    }

    int i;                                      // one counter for this loop, the near-list model loop and the two effect loops
    for (i = 0; i < g_hudCarCount; i++) {
        char *car = (char *)g_flowCars[i];
        float dsq;
        float d2 = DistSq4(TF(CVec4, TF(char *, car, 0x204), 0x30), eye, dsq);
        if (d2 > krCarRangeSq)
            continue;
        int lod = d2 > lodDist2[1] ? 0 : (d2 > lodDist2[0] ? 1 : 2);
        signed char s = (signed char)FindDriverInBatch(&TF(float, car, 0x1390), batch);
        TF(signed char, car, 0x13BA) = s;
        if (!BatchShows(sb, s))
            continue;
        PrepareTrafficView(car + 0x1360, car + 0x13E0);
        if (TF(char, car, 0x13BB) || TF(char, car, 0x2402)) {
            if (flow.n < 64) {
                flow.e[flow.n].lod = lod;
                flow.e[flow.n].car = car;
                flow.e[flow.n].dist2 = d2;
                flow.n++;
            }
        }
    }

    qsort(vip.e, vip.n, sizeof(STrafficDraw), CompareByFloat4);
    qsort(list.e, list.n, sizeof(STrafficDraw), CompareByFloat4);
    qsort(flow.e, flow.n, sizeof(SFlowDraw), CompareByFloat4);
    if (vip.n > 8)
        vip.n = 8;
    if (list.n > 32 - vip.n)
        list.n = 32 - vip.n;
    if (flow.n > 32)
        flow.n = 32;
    for (int k = 0; k < vip.n; k++)
        list.e[list.n + k] = vip.e[k];
    list.n += vip.n;
    qsort(list.e, list.n, sizeof(STrafficDraw), CompareByKeyByte9);
    qsort(flow.e, flow.n, sizeof(SFlowDraw), CompareByKeyDword12);
    int n = list.n;

    char *cars[32];
    char *flowCars[32];
    signed char lods[32];
    signed char flowLods[32];
    for (int i = 0; i < n; i++) {
        char *d = list.e[i].d;
        cars[i] = d;
        lods[i] = list.e[i].lod;
        stream->SampleLight(TF(signed char, d, 0xCA), &TF(CVec4, d, 0xA0), (SLight *)(d + 0xCC),
                            TF(float, TF(char *, d, 0xB0), 0x14));
    }
    int nf = flow.n;
    int f = 0;
    if (nf > 0) {
        // The game walks the list by the lod member and reads the car behind it.
        const int *lod = &flow.e[0].lod;
        do {
            flowCars[f] = ((const SFlowDraw *)((const char *)lod - offsetof(SFlowDraw, lod)))->car;
            flowLods[f] = (signed char)*lod;
            f++;
            lod = (const int *)((const char *)lod + sizeof(SFlowDraw));
        } while (f < nf);
    }

    SetupModelBlur((SModelBlurLights *)&g_modelBlurState);
    char *block = tw + 0x363C0;
    memset(block, 0, 0x410 * 4);
    for (i = n - 1; i >= 0; i--) {
        char *d = cars[i];
        char *model = TF(char *, tw, 0x343F0 + TF(unsigned char, d, 0x176) * 4);
        float inv = 1.0f / TF(float, model, 0x18);
        for (int j = 0; j < TF(signed char, model, 0xD); j++)
            TF(float, tw, 0x36890 + j * 4) = TF(float, model, 0x18);
        for (int j = 0; j < TF(signed char, model, 0xC); j++)
            TF(CMatrix, tw, 0x36540 + j * 0x40) = TF(CMatrix, model, 0xD00 + j * 0x40);   // 4 movaps (esc452)
        CMatrix spinA, spinB, steer;
        spinA = AxisAlignedRotation(g_axisX, TF(float, d, 0x128));
        spinB = AxisAlignedRotation(g_axisX, 0.0f - TF(float, d, 0x128));
        steer = AxisAlignedRotation(g_axisY, 0.0f - TF(float, d, 0x130));
        for (int j = 0; j < TF(signed char, model, 0xD); j++) {
            TF(float, tw, 0x368A8 + j * 4) = TF(float, d, 0xC4) * inv;
            // Stored once after the arms join, as in the game: a store in each arm gets the arm's constant j folded in.
            CMatrix wheel;
            switch (j) {
            case 0:
                wheel = (spinA * steer) * TF(CMatrix, model, 0xB80);
                break;
            case 1:
                wheel = (spinB * steer) * TF(CMatrix, model, 0xBC0);
                break;
            default:
                if (j % 2 == 0)
                    wheel = spinA * TF(CMatrix, model, 0xB80 + j * 0x40);
                else
                    wheel = spinB * TF(CMatrix, model, 0xB80 + j * 0x40);
                break;
            }
            TF(CMatrix, tw, 0x363C0 + j * 0x40) = wheel;
        }
        TF(char, tw, 0x373E3) = 0;
        if (TF(signed char, model, 0x16C8) > 0)
            TF(char *, tw, 0x373E4) = TF(char *, model, 0x16C0) + TF(unsigned char, d, 0x171) * 0xC;
        else
            TF(char *, tw, 0x373E4) = 0;
        DrawModelAtLod(&g_modelBlurState, (CMatrix *)(d + 0x70), block, lods[i]);
    }
    for (int i = nf - 1; i >= 0; i--)
        DrawModelAtLod(&g_modelBlurState, (CMatrix *)(flowCars[i] + 0x1360), flowCars[i] + 0x13E0, flowLods[i]);
    ResetBlurDeviceState();

    for (i = 0; i < n; i++) {
        char *car = cars[i] + 0x70;             // the drawn frame; its effect flag is at +0x58
        if (TF(char, car, 0x58))
            RenderTraffic_CarFx(car);
    }
    for (i = nf - 1; i >= 0; i--) {
        char *car = flowCars[i] + 0x1360;
        if (TF(char, car, 0x58))
            RenderTraffic_CarFx(car);
    }

    CGlowModelRef *glow = (CGlowModelRef *)tw;
    CVec4 vel, origin;                          // shared by the two light loops
    for (int i = 0; i < TF(int, *(char **)tw, 0x38); i++) {
        char *light = tw + 0x117CC + i * 0x18;
        switch (TF(unsigned char, light, 0x14)) {
        case 0:
            vel = g_glowVecs[2];
            origin = g_glowVecs[4];
            break;
        case 2:
            vel = g_glowVecs[0];
            origin = g_glowVecs[3];
            break;
        default:
            vel = g_glowVecs[1];
            origin.v = _mm_setzero_ps();
            break;
        }
        for (int k = 0; k < TF(unsigned char, *(char **)light, 0x14); k++) {
            // matching (m17s): the point list by its own address and k under a new name (two equal arms), so that k is numbered
            // behind the pointer: `[k + ids]` as in the game. No instruction comes out. Same as light->ids[k].
            unsigned char *ids = *(unsigned char **)light + 0x10;
            int at = k ? k : k;
            int idx = ids[at];
            if (!TF(char, tw, 0x363BA)) {
                CVec4 pu = glow->model->points[idx].up * -1.0f;
                CVec4 cr = Vec4Cross(up, pu);
                switch (TF(unsigned char, light, 0x14)) {
                case 0:
                    origin = cr * krHalfWidth;
                    break;
                case 2:
                    origin = cr * -0.5f;
                    break;
                }
            }
            glow->Streak(idx, &origin, &vel, (const CTrafficRacer *)cam);
        }
    }
    unsigned word = TF(unsigned, tw, 0x36320);
    int w = 0;
    vel = g_glowVecs[2];
    origin = g_glowVecs[4];
    unsigned bit = 1;
    for (int i = 0; i < TF(int, *(char **)tw, 0xB0); i++) {
        if (bit & ~word) {
            if (!TF(char, tw, 0x363BA)) {
                CVec4 pu = glow->model->points[i].up * -1.0f;
                origin = Vec4Cross(up, pu);
                origin *= krHalfWidth;
            }
            glow->Streak(i, &origin, &vel, (const CTrafficRacer *)cam);
        }
        if (bit < 0x7f000000) {
            bit <<= 1;
        } else {
            w++;
            bit = 1;
            word = ((unsigned *)(tw + 0x36320))[w];
        }
    }
}
// FUNCTION: 0x001a55d0
// h3d 25 -> MATCH: (1) the harness FxGlowStreak is the real body: the old stand-in kept its a / b pointers, so diff and
// up escaped; (2) `model->points[i]` written out at both uses, plain CVec4 operators (45 with the old stand-in).
// History (all measured against the old stand-in): f39c (11 more forms, none kept): the one root is that ours loads `origin` ([ebp+8]) into EDX right after the model load, before t is stored, where the game loads it into ECX after pt is formed and racer right after the load1 of t; every other register follows. Insensitive to: pointer locals for origin / racer, pt->pos first (29), operator* for up (29), a size local (29), named pointers to pt->pos / racer->pos (29), the whole body or its pos / diff part in a local forceinline helper with the arguments in either order (24, the same rows with pt->pos first; not kept: a helper only for one row); same instructions;GPR homes differ: the game loads pt->pos into XMM0 and origin into XMM1, ours the reverse after the add-operand swap, and the game sets up the call with vel=ECX/t=EAX; tried: t reuse for size, Vec4Add/Sub helpers, operator*, pos-first order, separate size local, add(origin,pt->pos) = best; suspect: stack-arg load scheduling, possibly the harness caller; esc217 also tried CVec4::operator*(-1.0f) for up (29 with add(pos,origin), 25 with add(origin,pos)), no pt local (45), pt before t (29); best score 25; f7b: every pos-first form scores the same 29 (copy then `+=` / `-=`, `.v` copies, reference locals for *origin and racer->pos, __m128 locals, one helper for pos and diff): the game creates its scratch values in the order &t (EDX), origin (ECX), racer (EDX) and loads both parameters before the multiply, ours origin first)
// f39f (25 holds, 8 more forms): `model->points[i].up` in the product with pt declared after up 45-46, the pos
// sum before up 50-55, diff before up 52, __m128 copies or pointers of origin / racer taken where the game loads
// the two parameters 29-41.
// f42a (25 holds): the game's add is pos-first (`movaps xmm0,[pt]; movaps xmm1,[origin]; addps xmm0,xmm1`), but
// every pos-first form still scores 29: _mm_add_ps(pt->pos.v, origin->v), a `.v` copy then add, `pos += *origin`,
// an `__m128 o = origin->v` local, the add nested in the sub's argument (build/agent_f42a/gen_1a55d0.py).
void CGlowModelRef::Streak(int i, const CVec4 *origin, const CVec4 *vel, const CTrafficRacer *racer)
{
    CVec4 up = model->points[i].up * -1.0f;
    CVec4 pos = Vec4Add(model->points[i].pos, *origin);
    CVec4 diff = Vec4Sub(pos, racer->pos);
    float size = diff.NormaliseLength() * 0.004f + krMinStreakSize;
    FxGlowStreak(&diff, &up, (struct SFxGlowOwner *)g_corona, (const RwV3d *)&pos, vel, size);
}

// (q38x) From trafficmodels.cpp: only this file reads them, and they stand behind its header's axes (row 515).
SVec4Init g_axisXData(1.0f, 0.0f, 0.0f, 0.0f);           // 0x004175F0
SVec4Init g_axisYData(0.0f, 1.0f, 0.0f, 0.0f);           // 0x00417600
SVec4Init g_unread417610(0.0f, 0.0f, 1.0f, 0.0f);        // 0x00417610 nothing reads it
SVec4Init g_glowVecsData[5] = {                          // 0x00417620
    SVec4Init(1.8f, 0.0f, 0.0f, 0.0f), SVec4Init(2.0f, 1.4f, 0.2f, 0.0f), SVec4Init(0.8f, 2.0f, 0.8f, 0.0f),
    SVec4Init(0.0f, 0.5f, 0.0f, 0.0f), SVec4Init(0.0f, -0.5f, 0.0f, 0.0f),
};
