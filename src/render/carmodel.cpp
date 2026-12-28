// Car models: DrawModelAtLod draws a car with its panels, wheels and load; the rest turns the file offsets of a loaded
// model into pointers. The names with "Blur" are ours and mislead: a "blur set" is a mesh of the model, a "blur file" one
// level of detail.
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
#include "core/rdataconst.h"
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
#include "physics/cardamage.h"            // SCarDamage
#include "audio/enginesoundcfg.h"
#include "cg1/rendertarget.h"
#include "cg1/viewcamera.h"
#include "audio/soundmgr.h"          // g_audioTime
#include <xgmath.h>
#include <xmmintrin.h>

#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
#include <math.h>                           // fabsf
#include "app/racetask.h"                    // g_graphicsManager.m_currentView
#include "app/racetask.h"
#include "cg1/fenode.h"
#include "game/b3game.h"
#include "render/graphicsmgr.h"
#include "cg1/intersection.h"               // SphereInFrustum, CFrustumPlanes
void SetPartMode(SBlurSet *s, int mode);

// 0x45BB20..0x45BB8C: one object, SBlurTuneTab (render/radialblur.h): the levels of the reflection on a car's paint.
extern int   g_blurTabA;                                // 0x0045BB20
extern int   g_blurTabB;                                // 0x0045BB24
extern float g_blurLevelLo[8];                          // 0x0045BB28
extern float g_blurLevelMid[8];                         // 0x0045BB48
extern float g_blurLevelHi[8];                          // 0x0045BB68
extern float g_blurTabC;                                // 0x0045BB88
extern float g_blurTabD;                                // 0x0045BB8C
void __stdcall DrawBlurParts(CGraphicsManager *gm, int unused1, const CMatrix *placement, SBlurSet *set, float unused2, unsigned short mask, unsigned short lampsOn);
void __stdcall DrawBlurPartsSkinned(CGraphicsManager *gm, int unused1, const CMatrix *placement, int matrixCount, SBlurSet *set, float unused2, unsigned short partMask, unsigned short lampsOn, const CMatrix *matrices);

// FUNCTION: 0x00030150
// Sets up what the draws of all cars share: `table` is the SModelDrawState (its slots of -1 become 0), and the levels of the
// reflection on the paint get their defaults. It has nothing to do with blur.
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
        g_blurLevelLo[level] = kTenth;
        g_blurLevelMid[level] = kPoint35;
        g_blurLevelHi[level] = 0.7f;
    }
    ((SModelDrawState *)table)->m_blur = false;
    return true;
}

// FUNCTION: 0x000302a0
// The rotation about an axis by the angle with this sine and cosine. Right only for the x, y or z axis, as here:
// the terms with two components of the axis are left out. Row 3 is zero, the w column is not set.
// Must stay: t in front of `one`, and both read from kUnity (1.0).
CMatrix BuildDirectionMatrix(const CVec4 *axis, float sine, float cosine)
{
    float t = kUnity - cosine;
    const float one = kUnity;
    CVec4 d = -*axis;
    d = d + one;
    d *= t;
    CVec4 e = *axis * sine;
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

static __forceinline void Mvp_DrawParts(const CMatrix *placement, SBlurSet *set, SModelDrawState *state, int pass, unsigned short mask, unsigned short lampsOn)
{
    DrawBlurParts((CGraphicsManager *)state, (pass == 1) ? 2 : 0, placement, set, 1.0f, mask, lampsOn);   // ((p != 1) - 1) & 2
}

// Must stay a wrapper: a direct call from DrawModelAtLod changes how DrawBlurPartsSkinned 0x31E70 takes its matrix.
static __forceinline void SkinnedDraw(const CMatrix *placement, int count, SModelDrawState *state, int unused1, SBlurSet *set,
                                      float unused2, unsigned short mask, unsigned short lampsOn, const CMatrix *matrices)
{
    DrawBlurPartsSkinned((CGraphicsManager *)state, unused1, placement, count, set, unused2, mask, lampsOn, matrices);
}

// The entity table's pool of loose car parts (vehicle/entitytable.h; +0xD3380, 64 x 0x4E0, with in-use bits at 0x734FA8).
struct SPartOwner { char pad000[0xCC4]; void *m_damage; };      // +0xCC4: the block the part came from
// A part that came off a car and flies or lies about by itself (vehicle/looseobjects.h); it is still drawn with its car's model.
struct SPartPoolEntry
{
    char          pad000[0x204];
    CMatrix      *m_matrix;             // +0x204
    char          pad208[0x2B0 - 0x208];
    SPartOwner   *m_owner;              // +0x2B0
    char          pad2B4[4];
    short         m_part;               // +0x2B8 for a piece of load: which one of the payload
    unsigned char m_state;              // +0x2BA the kind: 0 a wheel, 1 a body part, 2 a piece of load
    char          tail[0x4E0 - 0x2BB];
};
// The entity table (g_carMgr), of which only that pool is used here.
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

// A skinned panel's two matrices.
struct SMatrixPair { CMatrix m[2]; };
void __stdcall SetBlurGeometry(const SBlurGeometrySrc *src, SBlurGeometry *geo, float constant, float scale);

// FUNCTION: 0x000303d0
// Draws a car model at level of detail `lod`, or the next higher number it has, else the next lower: the body, the panels
// (farthest first) and the glass, the wheels (three meshes, chosen by the spin) and the load, on the car or lying about.
// placement is the car's SCarDefinition, block its SCarDamage: wheelMatrix[] = the wheels' matrices, partBase[] = the
// panels', partResult[] the skin matrices of a dented body, partPairA[] those of a dented panel.
// visible: 0 = outside the view, 1 = wholly in it, else partly. An undamaged car is one mesh, body and panels together (set60).
// Must stay: fields and loop limits read again at each use, one counter `i` for all loops, products assigned to locals.
void __stdcall DrawModelAtLod(SModelDrawState *state, CMatrix *placement, void *block, int lod)
{
#define blk ((SCarDamage *)block)
#define pl ((SCarDefinition *)placement)
#define anyPartOff (blk->partFlags[6])                              // +0x1022 PrepareTrafficView's result
    // model must stay in front of i
    SLoadedModel *model = (SLoadedModel *)pl->model;
    int i = 0;
    unsigned short lampsOn = (unsigned char)(pl->lights & 0xFC);
    state->tune = (SBlurTuneTab *)&g_blurTabA;
    state->palette = pl->colour;
    CMatrix M;
    M = *placement;
    if (!pl->visible && !anyPartOff)
        return;
    SModelBlurFile **lods = model->blur;                            // find a level of detail that the model has
    SModelBlurFile **slot = &lods[lod];
    SModelBlurFile *lo = *slot;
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

    const SModelBlurFile *sets = lo;
    // The paint: the more a car is worn the less it reflects, and one that has exploded turns dark within 0.4 s.
    {
        float shine = 1.0f, scale = 1.0f;
        if (blk->deformed)
            shine = 1.0f - blk->fx.totalWear * 0.6f;
        if (blk->pending & 0x10) {
            float sinceExplosion = g_worldTime - blk->explosionTime;
            if (sinceExplosion > 0.4f) {
                scale = 0.25f;
                shine *= 0.1f;
            } else {
                scale = 1.0f - sinceExplosion * 1.875f;
                shine = (1.0f - sinceExplosion * 2.25f) * shine;
            }
        }
        SetBlurGeometry((const SBlurGeometrySrc *)pl, (SBlurGeometry *)lo, shine, scale);
    }
    CPackedTexture *pal = model->tex;                               // a car's texture has its paints in place of the surfaces
    int idx = pl->colour;
    if (pal) {
        state->textures[0] = (CTexture *)pal;
        if (idx < pal->m_numSurfaces)
            D3DDevice_SetPalette(0, (D3DPalette *)pal->m_surfaces[idx]);
        else
            D3DDevice_SetPalette(0, (D3DPalette *)pal->m_surfaces[0]);
    } else {
        state->textures[0] = 0;
    }
    SetPartMode(lo->mainSet, blk->level);                           // whole, cracked or smashed glass
    // The body leans on its suspension: roll, then pitch.
    CMatrix rot;
    rot = BuildDirectionMatrix((const CVec4 *)&kTiltAxisZ, pl->rollSin, pl->rollCos);
    CMatrix T;
    T = MatMul(rot, M);
    rot = BuildDirectionMatrix((const CVec4 *)&kTiltAxisX, pl->pitchSin, pl->pitchCos);
    T = MatMul(rot, T);
    M = T;
    if (pl->visible) {
#ifdef B3_MVP_CAR_CULL_WORKAROUND
        RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
#else
        if (state->cullCCW)
            SetRenderStateInline(D3DRS_CULLMODE, D3DCULL_CCW);
        else
            SetRenderStateInline(D3DRS_CULLMODE, D3DCULL_CW);
#endif
        if (blk->deformed)
            SkinnedDraw(&M, 8, state, (pl->visible == 1) ? 2 : 0, lo->mainSet, 1.0f, 0xFF, lampsOn, blk->partResult);
        else
            Mvp_DrawParts(&M, &lo->set60, state, pl->visible, 0x3FF, lampsOn);
    }
    if (state->cullCCW)                                             // (cull off either way round: the game tests the flag again)
        SetRenderStateInline(D3DRS_CULLMODE, D3DCULL_NONE);
    else
        SetRenderStateInline(D3DRS_CULLMODE, D3DCULL_NONE);
    // The panels of a damaged car, farthest first. State 3 = came off: its matrix is its place in the world; 4 = gone.
    if (blk->deformed) {
        const CMatrix *cameraMatrix = (const CMatrix *)g_graphicsManager.m_currentView->m_target;
        const CVec4 cam = cameraMatrix->row[3];
        CMatrix parts[6];
        float dist[6];
        signed char order[6];
        for (i = 0; i < model->numPanels; i++) {
            const CMatrix *src = &blk->partBase[i];
            if ((signed char)blk->partState[i] >= 3)
                parts[i] = *src;
            else
                parts[i] = MatMul(*src, M);
        }
        for (i = 0; i < model->numPanels; i++) {
            CVec4 d(_mm_sub_ps(parts[i].row[3].v, cam.v));
            dist[i] = LengthSq(d);
            order[i] = (signed char)i;
        }
        for (i = 0; i < model->numPanels; i++)         // farthest first
            for (int j = i + 1; j < model->numPanels; j++)
                if (dist[j] > dist[i]) {
                    float f = dist[i];
                    signed char o = order[i];
                    dist[i] = dist[j];
                    order[i] = order[j];
                    dist[j] = f;
                    order[j] = o;
                }
        for (i = 0; i < model->numPanels; i++) {
            int idx = order[i];
            int pass;
            switch ((signed char)blk->partState[idx]) {
            case 3:                     // came off and lies about: drawn even where the car itself is out of the view
                pass = 1;
                break;
            case 4:                     // gone
                continue;
            default:
                pass = pl->visible;
                break;
            }
            SetPartMode(sets->setsA[idx], blk->level);
            if (!pass)
                continue;
            if (blk->partFlags[idx])
                SkinnedDraw(&parts[idx], 2, state, (pass == 1) ? 2 : 0, sets->setsA[idx], 1.0f, 0x3FF, lampsOn,
                            ((const SMatrixPair *)blk->partPairA)[idx].m);
            else
                Mvp_DrawParts(&parts[idx], sets->setsA[idx], state, pass, 0x3FF, lampsOn);
        }
        // The body's glass last (pass mask 0x300; the body itself was 0xFF).
        if (pl->visible) {
            M = T;
            if (blk->deformed)
                SkinnedDraw(&M, 8, state, (pl->visible == 1) ? 2 : 0, lo->mainSet, 1.0f, 0x300, lampsOn, blk->partResult);
            else
                Mvp_DrawParts(&M, lo->mainSet, state, pl->visible, 0x300, lampsOn);
        }
    }
    // The wheels, which do not lean with the body; above 25 and 50 rad/s a wheel has a mesh that looks blurred.
    M = *placement;
    for (i = 0; i < model->numWheels; i++) {
        int sel = 0;
        int pass = pl->visible;
        CMatrix W;
        W = blk->wheelMatrix[i];
        if (blk->wheelState[i] == 3)
            pass = 1;
        else
            W = MatMul(W, M);
        const float *spin = &blk->wheelSpinRate[i];
        if (Abs(*spin) > 50.0f && lo->setsB[2])
            sel = 2;
        else if (Abs(*spin) > 25.0f && lo->setsB[1])
            sel = 1;
        if (pass)
            Mvp_DrawParts(&W, sets->setsB[sel], state, pass, 0x3FF, lampsOn);
    }
    // The load: on the car, or once it has dropped the pieces of it in the pool of loose parts.
    if (!model->attachedParts)
        return;
    int attPass = pl->visible;
    CMatrix W;
    if (blk->payloadDropped != 1 && !anyPartOff) {
        if (!attPass)
            return;
        for (i = 0; i < blk->payload->count; i++) {
            W = MatMul(blk->payload->parts[i].matrix, M);
            Mvp_DrawParts(&W, sets->setsC[blk->payload->parts[i].box], state, attPass, 0x3FF, lampsOn);
        }
    } else {
        SPartPoolMgr *pool = (SPartPoolMgr *)&g_carMgr;
        for (i = 0; i < 64; i++) {
            SPartPoolEntry *p = &pool->m_parts[i];
            if (((1ULL << i) & pool->m_used) != 0 && p && p->m_owner->m_damage == block && p->m_state == 2) {   // LOOSEPART_PAYLOAD
                W = *p->m_matrix;
                Mvp_DrawParts(&W, sets->setsC[blk->payload->parts[p->m_part].box], state, 1, 0x3FF, lampsOn);
            }
        }
    }
#undef blk
#undef pl
#undef anyPartOff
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
// Turns the file offsets of one level of detail of a freshly loaded model into pointers.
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

// A vertex buffer's data address.
static __forceinline void RelocBlob(SModelBlurFile::SData *b, void *f)
{
    unsigned int d = b->data + (unsigned int)f;
    if ((b->flags & 0x70000) != 0x20000)
        d &= 0x0FFFFFFF;
    b->data = d;
}

// FUNCTION: 0x000310f0
// Turns the offsets of a freshly loaded car model into pointers: its texture, the meshes of its levels of detail, the load
// and the settings of its engine sound. RelocBlob must stay a helper with a pointer: indexed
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
    if (model->attachedParts) {
        model->attachedParts += (int)model;
        for (int i = 0; i < model->numAttachedParts; i++)
            ((SAttachedPart *)model->attachedParts)[i].data += (int)model;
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
