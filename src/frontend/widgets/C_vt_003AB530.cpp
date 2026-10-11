// Front-end widget C_vt_003AB530 (config/tu_split.csv, 0xC5B20-0xC7C60, g_widgetMgr+0x5D60): the
// globe screen's widget. Only Show (0xC6690) and the transition starter (0xC7C20) are decompiled.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fe3d.h"

#include <stdio.h>
#include "cg1/cgsid.h"
#include "cg1/unicode.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "game/savegame.h"
#include "game/raceobj.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "frontend/screenmgr.h"          // g_feFade
#include "frontend/C_vt_003AB5D8.h"      // CFeUVRect
#include "hud/hudwidget.h"               // HudDrawFn

extern struct CTexture *g_feTexture4645C8;      // 0x004645C8 (= g_carSlots+0x5B0)
extern struct CTexture *g_feTexture464504;      // 0x00464504 (= g_carSlots+0x4EC)
extern HudDrawFn g_hudFontTextDraw;             // 0x003A7B88
void FeDrawListBar(CFeSpriteDef *spr, void *ctx);   // 0x000F9850 (not decompiled)

// Layout constants of the globe screen's statistics strip (.data dynamic initialisers 0x4070F0-0x407194).
static float kStripY      = 343.0f;                         // 0x4070F4 .. 0x40714C (the strip's centre line)
static float kIcon1X      = 140.0f;                         // 0x407128
static float kIcon1Size   = 72.0f;                          // 0x407130 / 0x407134
static float kIcon2X      = 255.0f;                         // 0x407150
static float kIcon2Size   = 32.0f;                          // 0x407158 / 0x40715C
static float kIcon5X      = 410.0f;                         // 0x4070F0
static float kIcon5Size   = 48.0f;                          // 0x4070F8 / 0x4070FC
static float kIcon6X      = 530.0f;                         // 0x407118
static float kIcon6Size   = 32.0f;                          // 0x407120 / 0x407124
static float kLabel1X     = 213.0f;                         // 0x407148
static float kLabel2X     = 480.0f;                         // 0x407110
static CVec2 kPivotRight(1.0f, 0.6f);                       // 0x407188
static CVec2 kPivotLeft(0.0f, 0.4f);                        // 0x407190
static CFeUVRect kUvSel[3] = { { CVec2(0.5f, 0.0f), CVec2(1.0f, 0.5f) },     // 0x407160
                               { CVec2(0.0f, 0.0f), CVec2(0.5f, 0.5f) },     // 0x4A32F0 / 0x407170
                               { CVec2(0.0f, 0.5f), CVec2(0.5f, 1.0f) } };   // 0x407178
static CFeUVRect kUvHalf  = { CVec2(0.5f, 0.5f), CVec2(1.0f, 1.0f) };        // 0x407100

#define FLD(T, off) (*(T *)((char *)this + (off)))

// Places an image sprite at anchor - pivot * size (an image of `texture`, uv rectangle uv, drawn by Draw2DImage).
static __forceinline void FeIconSprite(CFeSpriteDef *spr, struct CTexture *texture, const CFeUVRect &uv,
                                       float ax, float ay, float size)
{
    CFeImageCtx *ctx = (CFeImageCtx *)((char *)spr + 0x20);   // TODO(merge): image sprites overlay CFeImageCtx on CFeSpriteDef from +0x20 (invSize..); needs a union member in include/frontend/feicons.h
    ctx->texture = texture;
    ctx->uv0 = uv.uv0;
    ctx->uv1 = uv.uv1;
    ctx->palette = 0;
    CVec2 sz(size, size);
    CVec2 half(0.5f, 0.5f);
    CVec2 anchor(ax, ay);
    spr->pos = anchor - half * sz;
    spr->size = sz;
    CVec4 white;
    white.x = white.y = white.z = white.w = 1.0f;
    spr->colour = white;
    spr->draw = (PFN_FeSpriteDraw)Draw2DImage;
}

// Lays out the number text `n` ("%d/" or "%d") in the font at (ax, 343), scaled 0.8 / size.
static __forceinline void FeCountText(CFeSpriteDef *spr, int n, const char *fmt, unsigned short *dst, float ax,
                                      const CVec2 *pivot, const CVec4 *colour, float height, float scaleY)
{
    char text[24];
    sprintf(text, fmt, n);
    Utf8ToUnicodeChecked(text, dst, 6);
    CVec2 anchor(ax, kStripY);
    spr->SetupFontText(g_font, &anchor, pivot, colour, dst, (PFN_FeSpriteDraw)g_hudFontTextDraw, height);
    spr->textScale.x = 0.8f / spr->size.x;
    spr->textScale.y = scaleY / spr->size.y;
}

// The track variant region of an event or vehicle id: the first letter of its variant name.
static int FeRegionOfVariant(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    char key[16];
    key[0] = name[6];
    key[1] = name[7];
    key[2] = '_';
    key[3] = name[8];
    key[4] = name[9];
    key[5] = '_';
    key[6] = name[10];
    key[7] = name[11];
    key[8] = 0;
    CgsID variant = CgsIDFromString(key);
    int k = 0;
    while (k < 36 && g_trackVariants[k] != variant)
        k++;
    if (k == 36)
        k = -1;
    CgsIDToString(g_trackVariants[k], name);
    char c = name[0];
    if (c == 'A')
        return 2;
    if (c == 'E')
        return 1;
    return c == 'U' ? 0 : 3;
}

// FUNCTION: 0x000c5b20 ?Func_C5B20@C_vt_003AB530@@QAE_NH@Z (NONMATCHING convention: game this=EBX with sel on the stack, ours receives this on the stack too (ret 8, frame 0x54 vs 0x48), which shifts every register; flow, call order and field stores follow the disassembly; tried: driver caller with and without FE_ALIGNED_FRAME; sprite blocks and the region lookup are written through helpers, not compared past the prologue)
// Builds the globe screen's statistics strip for region `sel`: counts, per region, the events and vehicles of
// the profile that are finished (state 3), then creates the nine strip sprites (globe plate, two icons with
// "n/" and "m" counts, and the same for the totals).
bool C_vt_003AB530::Func_C5B20(int sel)
{
    m_active = true;
    m_0B = false;
    SProfileRecord *profile;
    int layer = m_layer;
    m_sprite = g_feTexDict.Alloc(g_feTextureId, layer);
    if (!InitGlobeSprite(m_sprite)) {
        if (g_globeMesh) {
            g_scratchLock.busy = 2;
            g_globeMesh = 0;
        }
        g_feTexDict.Free(m_sprite, m_layer);
        m_sprite = 0;
    }
    m_58 = sel;
    m_5c = sel;
    m_54 = 0;
    m_60 = 0.0f;
    profile = g_profile;
    *((char *)&g_race + 0x2d09a) = 0;

    for (int i = 0; i < 3; i++) {
        FLD(int, 0x70 + i * 4) = 0;
        FLD(int, 0x7c + i * 4) = 0;
        FLD(int, 0x88) = 0;
        FLD(int, 0x8c) = 0;
        for (int j = 0; j < 73; j++) {
            FLD(int, 0x8c)++;
            CgsID id = g_events[j];
            if (id < 7)
                id = *g_eventGroups[(unsigned)id];
            bool match = FeRegionOfVariant(id) == i;
            if (match)
                FLD(int, 0x7c + i * 4)++;
            if (j == -1 || ((signed char *)profile)[j + 0x386] == 3) {
                if (match)
                    FLD(int, 0x70 + i * 4)++;
                FLD(int, 0x88)++;
            }
        }
        for (int j = 0; j < 100; j++) {
            FLD(int, 0x8c)++;
            char name[16];
            CgsIDToString(g_vehicleIds[j], name);
            bool match = false;
            switch (i) {
            case 0: match = name[6] == 'U'; break;
            case 1: match = name[6] == 'E'; break;
            case 2: match = name[6] == 'A'; break;
            }
            if (match)
                FLD(int, 0x7c + i * 4)++;
            if (j == -1 || ((signed char *)profile)[j + 0x3cf] == 3) {
                if (match)
                    FLD(int, 0x70 + i * 4)++;
                FLD(int, 0x88)++;
            }
        }
    }

    int parent = g_feTextureId;
    CFeSpriteDef **blk = (CFeSpriteDef **)m_blk;
    if (!blk[0]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, layer + 1);
        CVec2 size(500.0f, 64.0f);
        CVec2 pivot(0.5f, 0.5f);
        CVec2 anchor(320.0f, 345.0f);
        blk[0] = spr;
        *(int *)((char *)spr + 0x20) = 7;
        spr->pos = anchor - pivot * size;
        spr->size = size;
        spr->colour = *(CVec4 *)g_feCameraTarget;
        spr->draw = (PFN_FeSpriteDraw)FeDrawListBar;
    }
    if (!blk[1]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, layer + 2);
        blk[1] = spr;
        CFeUVRect uv;
        switch (sel) {
        case 0: uv = kUvSel[0]; break;
        case 1: uv = kUvSel[1]; break;
        case 2: uv = kUvSel[2]; break;
        }
        FeIconSprite(spr, g_feTexture4645C8, uv, kIcon1X, kStripY, kIcon1Size);
    }
    if (!blk[2]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, layer + 2);
        blk[2] = spr;
        CFeUVRect uv = { CVec2(0.0f, 0.0f), CVec2(1.0f, 1.0f) };
        FeIconSprite(spr, g_feTexture464504, uv, kIcon2X, kStripY, kIcon2Size);
    }
    if (!blk[3]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, layer + 2);
        blk[3] = spr;
        FeCountText(spr, FLD(int, 0x70 + sel * 4), "%d/", &FLD(unsigned short, 0x90), kLabel1X, &kPivotRight,
                    (const CVec4 *)g_feCameraTarget, 36.0f, 0.8f);
    }
    if (!blk[4]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, layer + 2);
        blk[4] = spr;
        FeCountText(spr, FLD(int, 0x7c + sel * 4), "%d", &FLD(unsigned short, 0x9c), kLabel1X, &kPivotLeft,
                    &g_feFade.colour, 25.0f, 0.5f);
    }
    if (!blk[5]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, layer + 2);
        blk[5] = spr;
        FeIconSprite(spr, g_feTexture4645C8, kUvHalf, kIcon5X, kStripY, kIcon5Size);
    }
    if (!blk[6]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, layer + 2);
        blk[6] = spr;
        CFeUVRect uv = { CVec2(0.0f, 0.0f), CVec2(1.0f, 1.0f) };
        FeIconSprite(spr, g_feTexture464504, uv, kIcon6X, kStripY, kIcon6Size);
    }
    if (!blk[7]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, layer + 2);
        blk[7] = spr;
        FeCountText(spr, FLD(int, 0x88), "%d/", &FLD(unsigned short, 0xa8), kLabel2X, &kPivotRight,
                    (const CVec4 *)g_feCameraTarget, 36.0f, 0.8f);
    }
    if (!blk[8]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, layer + 2);
        blk[8] = spr;
        FeCountText(spr, FLD(int, 0x8c), "%d", &FLD(unsigned short, 0xb4), kLabel2X, &kPivotLeft,
                    &g_feFade.colour, 25.0f, 0.5f);
    }
    CVec4 faded;
    faded.x = faded.y = faded.z = 1.0f;
    faded.w = 0.0f;
    for (int k = 0; k < 9; k++)
        blk[k]->colour = faded;
    return true;
}

// FUNCTION: 0x000c6690
// Allocates the globe's sprite; when the globe mesh can't be built, frees it again.
bool C_vt_003AB530::Show()
{
    int layer = m_layer;
    m_active = true;
    m_0B = false;
    m_sprite = g_feTexDict.Alloc(g_feTextureId, layer);
    if (!InitGlobeSprite(m_sprite)) {
        if (g_globeMesh) {
            g_scratchLock.busy = 2;
            g_globeMesh = 0;
        }
        g_feTexDict.Free(m_sprite, m_layer);
        m_sprite = 0;
    }
    m_58 = 3;
    m_5c = 3;
    m_54 = 8;
    m_60 = 0.0f;
    m_64 = 0.0f;
    return true;
}

// FUNCTION: 0x000c7c20 (NONMATCHING the game copies target to ESI in the first branch (push esi/mov esi,edx) and forms 4-(x!=1) as neg/sbb/add 4; ours subtracts in place and uses mov edx,4/sub; tried: cur<target vs target>cur, temp d, ternary, 3+(x!=1), -(x!=1)+4, __fastcall pin)
// Starts moving from the current position m_58 to `target`; m_54 is the transition kind (3 or 4
// for a step of one, 4 or 3 plus one otherwise, by direction).
void __fastcall C_vt_003AB530::Func_C7C20(int target)
{
    int cur = m_58;
    m_60 = 0.0f;
    m_5c = target;
    if (target > cur)
        m_54 = (target - cur != 1) + 3;
    else
        m_54 = 4 - (cur - target != 1);
}

// FUNCTION: 0x000c7af0
// Release: frees the globe mesh lock and every sprite block the widget holds.
void C_vt_003AB530::Release()
{
    CGlobeMesh *mesh = g_globeMesh;
    m_active = false;
    if (mesh) {
        g_scratchLock.busy = 2;
        g_globeMesh = 0;
    }
    g_feTexDict.Free(m_sprite, m_layer);
    m_sprite = 0;
    if (m_blk[0]) {
        g_feTexDict.Free(m_blk[0], m_layer + 1);
        m_blk[0] = 0;
    }
    if (m_blk[1]) {
        g_feTexDict.Free(m_blk[1], m_layer + 2);
        m_blk[1] = 0;
    }
    if (m_blk[2]) {
        g_feTexDict.Free(m_blk[2], m_layer + 2);
        m_blk[2] = 0;
    }
    if (m_blk[3]) {
        g_feTexDict.Free(m_blk[3], m_layer + 2);
        m_blk[3] = 0;
    }
    if (m_blk[4]) {
        g_feTexDict.Free(m_blk[4], m_layer + 2);
        m_blk[4] = 0;
    }
    if (m_blk[5]) {
        g_feTexDict.Free(m_blk[5], m_layer + 2);
        m_blk[5] = 0;
    }
    if (m_blk[6]) {
        g_feTexDict.Free(m_blk[6], m_layer + 2);
        m_blk[6] = 0;
    }
    if (m_blk[7]) {
        g_feTexDict.Free(m_blk[7], m_layer + 2);
        m_blk[7] = 0;
    }
    if (m_blk[8]) {
        g_feTexDict.Free(m_blk[8], m_layer + 2);
        m_blk[8] = 0;
    }
}
