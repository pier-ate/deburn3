// render_r062. Part of radialblur.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/twentyfive.h"

// The file's own constants stand at three places between the headers (row 62 of config/xcu/header_profiles.csv). Names are ours.
const float krLodFarDistance = 50.0f;
#include "core/consts/halves.h"
#include "core/consts/smallranges.h"
#include "core/consts/heightrange.h"
const float krLodShare0 = 0.4f;
const float krLodShare1 = 0.4f;
const float krLodShare2 = 0.25f;
const float krLodShare3 = 0.1f;
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
const float krLodNearDistance = 25.0f;
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/constvector.h"

// The axes a set of blurred parts is tilted about (q37x: constant vectors of the file behind the headers', not data of the function).
const CConstVector kTiltAxisX(1.0f, 0.0f, 0.0f);                        // 0x003FB770
const CConstVector kTiltAxisZ(0.0f, 0.0f, 1.0f);                        // 0x003FB780

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants62(float r)
{
    return r * krLodFarDistance + krLodShare0 * krLodShare1 - krLodShare2 * r + krLodShare3 * krLodNearDistance;
}
#include "core/inobject.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include <xtl.h>
#include "core/conv.h"
#include "core/assign.h"                // AssignRef (esc631)
#include "core/matrix.h"
#include "core/vec2.h"
#include "render/radialblur.h"
#include "cg1/twod.h"                     // g_2dBoundTexture
#include "world/environment.h"            // g_environment
#include "track/texdict.h"
#include "rw/rwcore.h"
#include "cg1/packedtexture.h"
#include "audio/enginesoundcfg.h"
#include "cg1/rendertarget.h"
#include "audio/soundmgr.h"          // g_audioTime
#include <xgmath.h>
#include <xmmintrin.h>

#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
#include <math.h>                           // fabsf
#include "app/racetask.h"                    // g_graphicsManager.m_currentView
#include "app/racetask.h"
#include "cg1/fenode.h"
#include "game/raceobj.h"
#include "render/graphicsmgr.h"
#include "cg1/math_001.h"                   // SphereInFrustum, CFrustumPlanes
void SetPartMode(SBlurSet *s, int mode);

// 0x45BB20..0x45BB8C: constant block written by ResetBlurSlotTable. Placeholder names.
extern int   g_blurTabA;                                // 0x0045BB20
extern int   g_blurTabB;                                // 0x0045BB24
extern float g_blurLevelLo[8];                          // 0x0045BB28
extern float g_blurLevelMid[8];                         // 0x0045BB48
extern float g_blurLevelHi[8];                          // 0x0045BB68
extern float g_blurTabC;                                // 0x0045BB88
extern float g_blurTabD;                                // 0x0045BB8C
void __stdcall DrawBlurParts(CGraphicsManager *gm, int unused1, const CMatrix *view, SBlurSet *set, float unused2, unsigned short mask, unsigned short arg);
void __stdcall DrawBlurPartsSkinned(CGraphicsManager *gm, int unused1, const CMatrix *view, int matrixCount, SBlurSet *set, float unused2, unsigned short partMask, unsigned short partArg, const CMatrix *matrices);

// FUNCTION: 0x00030150
// Replaces the -1 ("unset") entries of the six-int slot table with 0, clears its flag byte and
// restores the default radial-blur level tables.
bool ResetBlurSlotTable(void *table)
{
    int *slots = (int *)table;
    for (int slot = 0; slot < 6; slot++)
        if (slots[slot] == -1)
            slots[slot] = 0;
    g_blurTabC = 0.225f;
    g_blurTabD = 0.925f;
    g_blurTabA = 0;
    g_blurTabB = 0;
    for (int level = 0; level < 8; level++) {
        g_blurLevelLo[level] = g_k3A69C4;
        g_blurLevelMid[level] = g_k39B2B0;
        g_blurLevelHi[level] = 0.7f;
    }
    *((char *)table + 0x18) = 0;
    return true;
}

// FUNCTION: 0x000302a0
// (esc292: MATCH with t = 1 - b computed from the pool constant in its own statement BEFORE `one` is declared:
// both are stack locals whose address escapes (CVec4 + float takes a reference), and their stores follow
// statement order; b = 1.0f - b with the literal first scores 17, `one` first 18. esc254: the pool read
// instead of the literal hoists the 1.0 load to the top.)
// Builds a 3x3 rotation-like matrix (row 3 zero, the w column left unset) from the direction `n`:
// diagonal 1 - (1 - n) * (1 - b), off-diagonals n * a with alternating signs.
CMatrix BuildDirectionMatrix(const CVec4 *n, float a, float b)
{
    float t = g_k3B168C[0] - b;
    const float one = g_k3B168C[0];
    CVec4 d = -*n;
    d = d + one;
    d *= t;
    CVec4 e = *n * a;
    CMatrix m;
    m.row[0].x = one - d.x;
    m.row[0].y = e.z;
    m.row[0].z = -e.y;
    m.row[1].x = -e.z;
    m.row[1].y = one - d.y;
    m.row[1].z = e.x;
    m.row[2].x = e.y;
    m.row[2].y = -e.x;
    m.row[2].z = one - d.z;
    m.row[3].v = _mm_setzero_ps();
    return m;
}

// RwXbSetRenderState (rw/rwcore.h) expanded where the game expands it: that body is over the compiler's inline
// budget, which left the later sites of DrawPart and 0x303D0 as calls (in the whole-program link at least).
static __forceinline void SetRenderStateInline(RwUInt32 state, RwUInt32 value)
{
    if (!g_rwXbRenderStateDirty[state]) {
        g_rwXbRenderStateDirty[state] = 1;
        g_rwXbRenderStateList[g_rwXbRenderStateNumDirty] = state;
        g_rwXbRenderStateNumDirty++;
    }
    g_rwXbRenderState[state] = value;
}
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20
struct CModelBlurState;
template <class T> static inline T &MvpF(const void *p, int off) { return *(T *)((char *)p + off); }

static __forceinline void Mvp_DrawParts(const CMatrix *view, SBlurSet *set, void *state, int pass, unsigned short mask, unsigned short arg)
{
    DrawBlurParts((CGraphicsManager *)state, (pass == 1) ? 2 : 0, view, set, 1.0f, mask, arg);   // ((p != 1) - 1) & 2
}

// esc44: DrawModelAtLod is an aligned (`and esp,-16`) caller; calling DrawBlurPartsSkinned 0x31E70 directly from it moved
// the callee's matrix (EAX) to the stack and cost its match. The wrapper holds no aligned object.
static __forceinline void SkinnedDraw(const CMatrix *view, int count, CGraphicsManager *gm, int unused1, SBlurSet *set,
                                      float unused2, unsigned short mask, unsigned short arg, const CMatrix *matrices)
{
    DrawBlurPartsSkinned(gm, unused1, view, count, set, unused2, mask, arg, matrices);
}

// The car manager's pool of detached parts (g_carMgr + 0xD3380, 64 x 0x4E0; in-use bits at g_carMgr + 0xE9C98 =
// 0x734FA8), as CarMgrCall (vehicle/surfaces.cpp) walks it.
struct SPartOwner { char pad000[0xCC4]; void *m_damage; };      // +0xCC4: the block the part came from
struct SPartPoolEntry
{
    char          pad000[0x204];
    CMatrix      *m_matrix;             // +0x204
    char          pad208[0x2B0 - 0x208];
    SPartOwner   *m_owner;              // +0x2B0
    char          pad2B4[4];
    short         m_part;               // +0x2B8 index into the block's attached-part list
    unsigned char m_state;              // +0x2BA 2 = flying
    char          tail[0x4E0 - 0x2BB];
};
struct SPartPoolMgr
{
    char             pad0000[0xD3380];
    SPartPoolEntry   m_parts[64];       // +0xD3380
    char             padE6B80[0xE9C98 - 0xE6B80];
    unsigned __int64 m_used;            // +0xE9C98
};
struct CCarMgr;
#define g_carMgr IN_OBJECT(g_world, 0x3c910, CCarMgr *)  // 0x0064B310

// The game reads every product's result from its return slot (never through EAX): a forwarder (esc179).
static __forceinline CMatrix MatMul(const CMatrix &a, const CMatrix &b)
{
    return a * b;
}

// One LOD of a drawn model as its part sets; the attached parts a block lists at +0x1024; a skinned panel's two matrices.
struct SDrawLod { SBlurSet *body; SBlurSet *panels[6]; SBlurSet *wheels[3]; SBlurSet *attached[1]; };
struct SAttach { char pad00[0xC]; signed char kind; char pad0D[3]; CMatrix m; };
struct SAttachList { signed char count; char pad01[7]; SAttach *items; };
struct SMatrixPair { CMatrix m[2]; };
void __stdcall SetBlurGeometry(const SBlurGeometrySrc *src, SBlurGeometry *geo, float constant, float scale);

// h11b 917 -> 28: (1) the parameter order of the draw callees: DrawBlurParts / DrawBlurPartsSkinned take the graphics
// manager and the cull mode BEFORE the matrix (`lea eax,[matrix]` is evaluated before `push gm`: 284 -> 92), SetBlurGeometry
// the source before the geometry (-2); (2) each panel's set is read again at its draw, not held in a local (917 -> 752 with
// the attached parts read through the block each time -> 710); (3) one function-wide `int i` (-156), order[6] / dist[6]
// (-79), the swap with both temporaries first (-40); (4) c / scale in their own block; (5) the cull-off write once per arm of
// the state[0x375] test (-15); (6) one matrix W for the attached and the detached parts, declared after their pass (-45).
// Behaviour (h11b): the detached pool parts are drawn with cull mode 2 (`push 2` at 0x30FCE), i.e. pass 1; this source passed pass
// 2 (cull mode 0). h13b 28 -> MATCH: the view's matrix pointer goes in a local before its position row is copied (-16), and
// the wheel's `sel` is set before the matrix copy (-12).
// w48h 1016 -> 917 (0 lost in the TU): (1) the placement's pass byte (+0x5B) is NOT held in a `vis` local: the game re-reads
// `mov al,[edi+0x5b]` at each of its uses (the test, then again for `(pass == 1) ? 2 : 0` / the Mvp_DrawParts pass argument),
// because the char read cannot be kept across the dword stores of the inlined render-state writes and the calls; the local
// copy (CSE'd in AL) cost 82 points (1016 -> 934); (2) `idx = pl[0x59]` is read before `if (pal)`, as the game's
// `movsx ecx,[edi+0x59]` sits above the je (-15); (3) statement order tab store, arg, model (-2). Tried, no change (934):
// wheel sets through a `SBlurSet **` view (`wheelSets[2]` tests): the game's `mov ecx,[ebx+0x24]; test ecx,ecx` instead of
// our `cmp [edx+0x24], eax` is not the source form. Left (917): lo / pl / blk live in EDI / ESI / EBX (the game: EBX / EDI /
// ESI) and the loop counters sit in registers where the game keeps them at [esp+0x10] (the pool walk then loads m_used into
// registers, the game `and eax,[0x734fa8]`); the game's join after the body draw has a dead `mov al,[state+0x375]; test al,al`
// (a state[0x375] test whose both arms are the same cull-mode write); frame 0x2F4 vs 0x304.
// FUNCTION: 0x000303d0 (h13b MATCH, notes above; earlier history: w48h 1016 -> 917; w42a 1053 -> 1016 (whole-program relink 1059 -> 1022, DrawModel 0x18DE00 still MATCH): the LOD walk's down loop sits inside `if (!lo) { slot = &lods[lod]; while (!lo && lod > 0) .. }` (the game's `jmp` over the second loop's test and the `lea` after it: -18); the wheel / panel loop bounds are re-read from the model (`i < MvpF<signed char>(model, 0xD)`: the game reloads the byte after each call, `movsx edx,[ecx+0xd]`) and the wheel spin is tested with core/maths.h Abs(*spin) twice through a pointer (fld/fabs/fstp twice: -11 with the re-read bound); state / blk / pl are macros over the three parameters, so VC re-reads the stack parameters as the game does (-8; a local copy of each keeps a register). Tried, no gain: one function-scope `int i` for all loops (1019: the counters stay in EBX in the wheel / pool loops, the game keeps them at [esp+0x10] and gives EBX to lo there), `pool->m_used & (1ULL << i)` (same: the game's `and eax,[mem]` form needs the registers to be busy), dist / order declaration order. Left: register homes (game pl EDI, model ESI, lo EBX in the tail with the loop counters in memory, state ECX); g12:lod = EAX as in the game (was ECX; DrawModel 0x18DE00 matches in the whole-program relink again): the LOD walk works the slot out again from lod between the up and the down loop (`slot = &lods[lod]`, the game's second `lea ecx,[esi+eax*4+0x4c]`); with one pointer walked through both loops the slot took EAX and lod ECX. `arg` is a 16-bit local (the game's `movzx bx,bl; mov word [esp+0x24],bx`); the game pushes that slot as a dword, so the draw functions' `arg` is an unsigned short (DrawPart 0x31AB0 masks it as one): retyping DrawPart / DrawBlurParts / DrawBlurPartsSkinned is open, ours widens with movzx in the wrappers. Tried: fully indexed walk `lods[++lod]` (EAX too, but no slot pointer: 1079), the down loop inside `if (!lo)` with a break (1080), a union word view of a pointer (scalarised to a dword: no change); w32a 1765 -> 1067(docs/research/batches/w32a.md): the detached-part pool walk written (g_carMgr part pool, as CarMgrCall), RenderState writes as an if/else of two inlined copies (SetRenderStateInline: the body is over the inline budget), `M = *placement` assigned (movaps), parts[6] and one shared `rot` matrix (frame 0x304 = the game's), panel distance as CVec4 subps + LengthSq, MatMul forwarder (result read from the return slot), product results ASSIGNED to declared locals (T, wheel/part W), panel loop `s >= 3` copy first, switch (3: pass 1, 4: skip), LOD search as a pointer walk with no null test; left: register roles (game pl=EDI model=ESI lo=EBX, state/block re-read from the parameters), `arg` is a word local in the game (high half stale), the wheel `sel` test uses the asm Abs twice in the game (Abs(*spin) gives the shape but 1180: the temporaries take other slots), dist[]/order[] slots 0x30/0x18 in the game (ours 0x50/0x30), the pool test reads `and eax,[0x734FA8]` memory operands in the game (ours loads m_used into registers); fields are raw MvpF offsets)
// TODO(merge): the placement/block/model records have no struct yet; MvpF reads them by offset.
void __stdcall DrawModelAtLod(CModelBlurState *stateArg, CMatrix *placement, void *block, int lod)
{
#define state ((char *)stateArg)
#define blk ((char *)block)
#define pl ((char *)placement)
    // k1: one counter for every loop below, first used beside `model`: the order of their two reloads at 0x308B4 follows the
    // symbol numbers modulo 64 (tools/padscan.py). p3x: model first, wrong at 1 of 32 pads; the counter first, at 10 of 32.
    char *model = MvpF<char *>(pl, 0x40);
    int i = 0;
    unsigned short arg = (unsigned char)(MvpF<unsigned char>(pl, 0x58) & 0xFC);
    MvpF<void *>(state, 0x370) = &g_blurTabA;
    MvpF<char>(state, 0x374) = MvpF<char>(pl, 0x59);
    CMatrix M;
    M = *placement;
    if (!MvpF<char>(pl, 0x5B) && !MvpF<char>(blk, 0x1022))
        return;
    char **lods = (char **)(model + 0x4C);                          // the nearest present LOD, then the nearest lower one
    char **slot = &lods[lod];
    char *lo = *slot;
    while (!lo && lod < 4) {
        lo = *++slot;
        lod++;
    }
    if (!lo) {
        slot = &lods[lod];                                           // (the game works the slot out again from lod)
        while (!lo && lod > 0) {
            lo = *--slot;
            lod--;
        }                                                            // (the game does not test for "no LOD at all")
    }

    const SDrawLod *sets = (const SDrawLod *)lo;
    {
        float c = 1.0f, scale = 1.0f;
        if (MvpF<char>(blk, 0x101B))
            c = 1.0f - MvpF<float>(blk, 0x370) * 0.6f;
        if (MvpF<unsigned char>(blk, 0x1015) & 0x10) {
            float t = g_worldTime - MvpF<float>(blk, 0x100C);
            if (t > 0.4f) {
                scale = 0.25f;
                c *= 0.1f;
            } else {
                scale = 1.0f - t * 1.875f;
                c = (1.0f - t * 2.25f) * c;
            }
        }
        SetBlurGeometry((const SBlurGeometrySrc *)pl, (SBlurGeometry *)lo, c, scale);
    }
    char *pal = MvpF<char *>(model, 0x60);
    int idx = MvpF<signed char>(pl, 0x59);
    if (pal) {
        MvpF<char *>(state, 0x334) = pal;
        if (idx <MvpF<unsigned char>(pal, 0x69))
            D3DDevice_SetPalette(0, MvpF<D3DPalette *>(pal, 0x14 + idx * 4));
        else
            D3DDevice_SetPalette(0, MvpF<D3DPalette *>(pal, 0x14));
    } else {
        MvpF<char *>(state, 0x334) = 0;
    }
    SetPartMode(MvpF<SBlurSet *>(lo, 0), MvpF<unsigned char>(blk, 0x1014));
    CMatrix rot;
    rot = BuildDirectionMatrix((const CVec4 *)&kTiltAxisZ, MvpF<float>(pl, 0x44), MvpF<float>(pl, 0x48));
    CMatrix T;
    T = MatMul(rot, M);
    rot = BuildDirectionMatrix((const CVec4 *)&kTiltAxisX, MvpF<float>(pl, 0x4C), MvpF<float>(pl, 0x50));
    T = MatMul(rot, T);
    M = T;
    if (MvpF<signed char>(pl, 0x5B)) {
#ifdef B3_MVP_CAR_CULL_WORKAROUND
        RwXbSetRenderState(0x93, 0);
#else
        if (MvpF<char>(state, 0x375))
            SetRenderStateInline(0x93, 0x901);
        else
            SetRenderStateInline(0x93, 0x900);
#endif
        if (MvpF<char>(blk, 0x101B))
            SkinnedDraw(&M, 8, (CGraphicsManager *)state, (MvpF<signed char>(pl, 0x5B) == 1) ? 2 : 0,
                        MvpF<SBlurSet *>(lo, 0), 1.0f, 0xFF, arg, (const CMatrix *)(blk + 0x500));
        else
            Mvp_DrawParts(&M, (SBlurSet *)(lo + 0x60), state, MvpF<signed char>(pl, 0x5B), 0x3FF, arg);
    }
    if (MvpF<char>(state, 0x375))                                   // (cull off either way round: the game tests the flag again)
        SetRenderStateInline(0x93, 0);
    else
        SetRenderStateInline(0x93, 0);
    if (MvpF<char>(blk, 0x101B)) {
        const CMatrix *viewMatrix = MvpF<CMatrix *>(g_graphicsManager.m_currentView, 0x68);
        const CVec4 cam = viewMatrix->row[3];
        CMatrix parts[6];
        float dist[6];
        signed char order[6];
        for (i = 0; i < MvpF<signed char>(model, 0xC); i++) {
            const CMatrix *src = &((const CMatrix *)(blk + 0x180))[i];
            if (MvpF<signed char>(blk, 0x4B2 + i) >= 3)
                parts[i] = *src;
            else
                parts[i] = MatMul(*src, M);
        }
        for (i = 0; i < MvpF<signed char>(model, 0xC); i++) {
            CVec4 d(_mm_sub_ps(parts[i].row[3].v, cam.v));
            dist[i] = LengthSq(d);
            order[i] = (signed char)i;
        }
        for (i = 0; i < MvpF<signed char>(model, 0xC); i++)         // farthest first
            for (int j = i + 1; j < MvpF<signed char>(model, 0xC); j++)
                if (dist[j] > dist[i]) {
                    float f = dist[i];
                    signed char o = order[i];
                    dist[i] = dist[j];
                    order[i] = order[j];
                    dist[j] = f;
                    order[j] = o;
                }
        for (i = 0; i < MvpF<signed char>(model, 0xC); i++) {
            int idx = order[i];
            int pass;
            switch (MvpF<signed char>(blk, 0x4B2 + idx)) {
            case 3:
                pass = 1;
                break;
            case 4:
                continue;
            default:
                pass = MvpF<signed char>(pl, 0x5B);
                break;
            }
            SetPartMode(sets->panels[idx], MvpF<unsigned char>(blk, 0x1014));
            if (!pass)
                continue;
            if (MvpF<char>(blk, 0x101C + idx))
                SkinnedDraw(&parts[idx], 2, (CGraphicsManager *)state, (pass == 1) ? 2 : 0, sets->panels[idx], 1.0f, 0x3FF, arg,
                            ((const SMatrixPair *)(blk + 0x900))[idx].m);
            else
                Mvp_DrawParts(&parts[idx], sets->panels[idx], state, pass, 0x3FF, arg);
        }
        if (MvpF<signed char>(pl, 0x5B)) {
            M = T;
            if (MvpF<char>(blk, 0x101B))
                SkinnedDraw(&M, 8, (CGraphicsManager *)state, (MvpF<signed char>(pl, 0x5B) == 1) ? 2 : 0,
                            MvpF<SBlurSet *>(lo, 0), 1.0f, 0x300, arg, (const CMatrix *)(blk + 0x500));
            else
                Mvp_DrawParts(&M, MvpF<SBlurSet *>(lo, 0), state, MvpF<signed char>(pl, 0x5B), 0x300, arg);
        }
    }
    // Wheels: the plain placement, each wheel's blur set chosen by its spin.
    M = *placement;
    for (i = 0; i < MvpF<signed char>(model, 0xD); i++) {
        int sel = 0;
        int pass = MvpF<signed char>(pl, 0x5B);
        CMatrix W;
        W = ((const CMatrix *)blk)[i];
        if (MvpF<char>(blk, 0x4AC + i) == 3)
            pass = 1;
        else
            W = MatMul(W, M);
        const float *spin = &MvpF<float>(blk, 0x4E8 + i * 4);
        if (Abs(*spin) > 50.0f && MvpF<void *>(lo, 0x24))
            sel = 2;
        else if (Abs(*spin) > 25.0f && MvpF<void *>(lo, 0x20))
            sel = 1;
        if (pass)
            Mvp_DrawParts(&W, sets->wheels[sel], state, pass, 0x3FF, arg);
    }
    if (!MvpF<void *>(model, 0x16C0))
        return;
    int attPass = MvpF<signed char>(pl, 0x5B);
    CMatrix W;
    if (MvpF<char>(blk, 0x1023) != 1 && !MvpF<char>(blk, 0x1022)) {
        if (!attPass)
            return;
        for (i = 0; i < MvpF<SAttachList *>(blk, 0x1024)->count; i++) {
            W = MatMul(MvpF<SAttachList *>(blk, 0x1024)->items[i].m, M);
            Mvp_DrawParts(&W, sets->attached[MvpF<SAttachList *>(blk, 0x1024)->items[i].kind], state, attPass, 0x3FF, arg);
        }
    } else {
        // The car's detached parts live in the car manager's part pool: draw the ones this block owns.
        SPartPoolMgr *pool = (SPartPoolMgr *)&g_carMgr;
        for (i = 0; i < 64; i++) {
            SPartPoolEntry *p = &pool->m_parts[i];
            if (((1ULL << i) & pool->m_used) != 0 && p && p->m_owner->m_damage == block && p->m_state == 2) {
                W = *p->m_matrix;
                Mvp_DrawParts(&W, sets->attached[MvpF<SAttachList *>(blk, 0x1024)->items[p->m_part].kind], state, 1, 0x3FF, arg);
            }
        }
    }
#undef state
#undef blk
#undef pl
}

// SBlurSet::Relocate's body for one table entry, inlined three times by RelocateBlurFile.
static __forceinline void RelocateEntry(SBlurFile *file, SBlurSet **slot)
{
    if (*slot) {
        SBlurSet *set = (SBlurSet *)((char *)*slot + (int)file);
        *slot = set;
        set->partsOff += (int)set;
        for (int i = 0; i < set->count; i++) {
            SBlurPart *e = (SBlurPart *)((char *)set->parts + i * 0x1c);
            e->off_c += (int)e;
        }
    }
}

// FUNCTION: 0x00031010
// Turns the file offsets of a freshly loaded blur file into pointers (file = EBX).
void RelocateBlurFile(SBlurFile *file)
{
    if (file->mainOff) {
        file->mainSet = (SBlurSet *)((char *)file->mainOff + (int)file);
        file->mainSet->Relocate();
    }
    for (int n = 6; n; n--)
        RelocateEntry(file, &file->setsA[6 - n]);
    for (int n = 3; n; n--)
        RelocateEntry(file, &file->setsB[3 - n]);
    for (int n = 8; n; n--)
        RelocateEntry(file, &file->setsC[8 - n]);
}

// SBlurSet::Relocate expanded in place (FixupLoadedModel inlines it three times).
static __forceinline void RelocateSetInline(SBlurSet *set)
{
    set->partsOff += (int)set;
    for (int i = 0; i < set->count; i++) {
        SBlurPart *e = (SBlurPart *)((char *)set->parts + i * 0x1c);
        e->off_c += (int)e;
    }
}

// A blur file as the model loader sees it: SBlurFile plus the tail that FixupLoadedModel relocates.
struct SModelBlurFile : SBlurFile
{
    struct SData
    {
        unsigned int flags;             // +0x48 / +0x54 (bits 16-18: memory type)
        unsigned int data;              // +0x4C / +0x58 offset from the file, then an address
        char         pad[4];
    } blob[2];
    SBlurSet     set60;                 // +0x60 embedded set
};

// A loaded model block: offsets become pointers (placeholder name; 0x1C8E20 / 0x31010 / 0x159470 are
// the per-block fix-ups).
struct SLoadedModel
{
    char          pad00[0x4C];
    SModelBlurFile *blur[5];            // +0x4C
    CPackedTexture *tex;                // +0x60
    SBlurSet       *setA;               // +0x64
    SBlurSet       *setB;               // +0x68
    char          pad6c[0x1060 - 0x6C];
    int           tab1060[5];           // +0x1060 offsets from +0x1060
    char          pad1074[0x1664 - 0x1074];
    int           tab1664[3][6];        // +0x1664
    char          pad16ac[0x16c0 - 0x16AC];
    char         *list16c0;             // +0x16C0
    char         *p16c4;                // +0x16C4
    signed char   count16c8;            // +0x16C8
    char          pad16c9[0x16dc - 0x16C9];
    CEngineSoundCfg *cfg[2];            // +0x16DC
};

static __forceinline void RelocBlob(SModelBlurFile::SData *b, void *f)
{
    unsigned int d = b->data + (unsigned int)f;
    if ((b->flags & 0x70000) != 0x20000)
        d &= 0x0FFFFFFF;
    b->data = d;
}

// FUNCTION: 0x000310f0
// Turns the offsets of a freshly loaded model block into pointers (buffer = ESI).
// The blur-file fix-up goes through a pointer to the entry (RelocBlob): indexed `f->blob[k]` fields are
// disjoint to the scheduler, which hoisted blob[1]'s flags load above blob[0]'s store; through a pointer
// it keeps the game's store-then-load order. (The list16c0 SIB pair follows the same edit.)
bool FixupLoadedModel(void *buffer)
{
    SLoadedModel *model = (SLoadedModel *)buffer;
    if (model->tex) {
        model->tex = (CPackedTexture *)((char *)model->tex + (int)model);
        model->tex->Fixup();
    }
    for (int n = 0; n < 5; n++) {
        if (model->blur[n]) {
            SModelBlurFile *blurFile = (SModelBlurFile *)((char *)model->blur[n] + (int)model);
            model->blur[n] = blurFile;
            RelocateBlurFile(blurFile);
            RelocBlob(&blurFile->blob[0], blurFile);
            RelocBlob(&blurFile->blob[1], blurFile);
            RelocateSetInline(&blurFile->set60);
        }
    }
    if (model->setA) {
        model->setA = (SBlurSet *)((char *)model->setA + (int)model);
        RelocateSetInline(model->setA);
    }
    if (model->setB) {
        model->setB = (SBlurSet *)((char *)model->setB + (int)model);
        RelocateSetInline(model->setB);
    }
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 6; j++)
            if (model->tab1664[i][j])
                model->tab1664[i][j] += (int)model;
    if (model->p16c4)
        model->p16c4 += (int)model;
    if (model->list16c0) {
        model->list16c0 += (int)model;
        for (int i = 0; i < model->count16c8; i++)
            *(int *)(model->list16c0 + i * 12 + 8) += (int)model;
    }
    int *table = model->tab1060;
    table[0] += (int)table;
    table[1] += (int)table;
    table[2] += (int)table;
    table[3] += (int)table;
    table[4] += (int)table;
    for (int i = 0; i < 2; i++) {
        if (model->cfg[i]) {
            model->cfg[i] = (CEngineSoundCfg *)((char *)model->cfg[i] + (int)model);
            model->cfg[i]->Relocate();
        }
    }
    return true;
}
extern int g_blurTabA;
extern int g_blurTabB;
extern float g_blurLevelLo[8];
extern float g_blurLevelMid[8];
extern float g_blurLevelHi[8];
extern float g_blurTabC;
extern float g_blurTabD;
extern CGraphicsManager g_graphicsManager;
