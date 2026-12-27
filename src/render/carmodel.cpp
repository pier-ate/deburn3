// Car models: DrawModelAtLod draws a car with its panels, wheels and loose parts; the rest turns the file offsets of a
// loaded model into pointers. The names with "Blur" are ours and mislead: a "blur set" is a mesh of the model.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/twentyfive.h"

// The file's own constants stand at three places between the headers.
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

// The axes a car's body is tilted about.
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
#include "core/assign.h"                // AssignRef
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
#include "cg1/intersection.h"               // SphereInFrustum, CFrustumPlanes
void SetPartMode(SBlurSet *s, int mode);

// 0x45BB20..0x45BB8C: constant block written by ResetBlurSlotTable.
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
// Builds a 3x3 rotation-like matrix (row 3 zero, the w column left unset) from the direction `n`:
// diagonal 1 - (1 - n) * (1 - b), off-diagonals n * a with alternating signs.
// Must stay: t in front of `one`, and both read from g_k3B168C (1.0).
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

// RwXbSetRenderState (rw/rwcore.h), always expanded. Must stay: that one would become a call at some places.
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

// Must stay a wrapper: a direct call from DrawModelAtLod changes how DrawBlurPartsSkinned 0x31E70 takes its matrix.
static __forceinline void SkinnedDraw(const CMatrix *view, int count, CGraphicsManager *gm, int unused1, SBlurSet *set,
                                      float unused2, unsigned short mask, unsigned short arg, const CMatrix *matrices)
{
    DrawBlurPartsSkinned(gm, unused1, view, count, set, unused2, mask, arg, matrices);
}

// The car manager's pool of detached parts (g_carMgr + 0xD3380, 64 x 0x4E0; in-use bits at g_carMgr + 0xE9C98 =
// 0x734FA8), as DoCrashBreakerBlast (vehicle/surfaces.cpp) walks it.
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

// Must stay a wrapper: the results are then read from where the game reads them.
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

// FUNCTION: 0x000303d0
// Draws a car model at the level of detail nearest to `lod` that it has: the body, the panels (farthest first), the wheels
// (three meshes, chosen by the spin) and the attached parts, or the car's parts that fly about on their own.
// The records have no struct yet; MvpF reads them by offset:
//   placement = car+0x10: matrix, +0x40 model, +0x44..0x50 tilt, +0x58 pass byte, +0x59 palette, +0x5B visible;
//   block = car+0x90: wheel matrices, +0x180 panel matrices, +0x4AC / +0x4B2 wheel / panel states, +0x4E8 wheel spin, +0x500
//   skin matrices, +0x1014 part mode, +0x101B skinned, +0x1022 / +0x1023 parts are off, +0x1024 list of attached parts.
// Must stay: fields and loop limits read again at each use, one counter `i` for all loops, products assigned to locals.
void __stdcall DrawModelAtLod(CModelBlurState *stateArg, CMatrix *placement, void *block, int lod)
{
#define state ((char *)stateArg)
#define blk ((char *)block)
#define pl ((char *)placement)
    // model must stay in front of i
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
// Turns the file offsets of a freshly loaded blur file (one level of detail of a model) into pointers.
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

// A loaded model block (0x1C8E20 / 0x31010 / 0x159470 turn the offsets of its parts into pointers).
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
// Turns the offsets of a freshly loaded model block into pointers. RelocBlob must stay a helper with a pointer: indexed
// fields let the compiler exchange a load and a store.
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
