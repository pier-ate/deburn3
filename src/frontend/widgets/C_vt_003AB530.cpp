// Front-end widget CB3GlobeComponent (config/tu_split.csv, 0xC5B20-0xC7C60, g_widgetMgr+0x5D60): the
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
#include "assets/trackregion.h"          // EventTrackRegion (Func_C5B20)
#include "assets/vehicledb.h"
#include "game/savegame.h"
#include "game/raceobj.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "frontend/screenmgr.h"          // g_feFade
#include "frontend/C_vt_003AB5D8.h"      // CFeUVRect
#include "hud/hudwidget.h"               // HudDrawFn
#include "audio/sfxplayer.h"             // g_sfx
#include "core/maths.h"                  // Cos, ClampF
#include "core/rdataconst.h"             // g_k3A1248 (pi/180: the game reads the .rdata object, esc208)

extern struct CTexture *g_feTexture4645C8;      // 0x004645C8 (= g_carSlots+0x5B0)
extern struct CTexture *g_feTexture464504;      // 0x00464504 (= g_carSlots+0x4EC)
// Link-only escape (j1x): both are words of g_carSlots, whose address the game takes, so their loads stay behind the
// strip's pointer stores (0xC5B20). /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeGlobe[] = { &g_feTexture4645C8, &g_feTexture464504 };
extern HudDrawFn g_hudFontTextDraw;             // 0x003A7B88
void FeDrawListBar(CFeSpriteDef *spr, void *ctx);   // 0x000F9850 (not decompiled)

// Layout constants of the globe screen's statistics strip (.data dynamic initialisers 0x4070F0-0x407194).
// esc480: the game reads these as CVec2 pairs (0xC5F81: kIcon1Sz.x * 0.5, `push 0x407148` = &kLabel1Pos).
static CVec2 kIcon5Pos(410.0f, 343.0f);     // 0x4070F0
static CVec2 kIcon5Sz(48.0f, 48.0f);        // 0x4070F8
static CVec2 kLabel2Pos(480.0f, 343.0f);    // 0x407110
static CVec2 kIcon6Pos(530.0f, 343.0f);     // 0x407118
static CVec2 kIcon6Sz(32.0f, 32.0f);        // 0x407120
static CVec2 kIcon1Pos(140.0f, 343.0f);     // 0x407128
static CVec2 kIcon1Sz(72.0f, 72.0f);        // 0x407130
static CVec2 kLabel1Pos(213.0f, 343.0f);    // 0x407148
static CVec2 kIcon2Pos(255.0f, 343.0f);     // 0x407150
static CVec2 kIcon2Sz(32.0f, 32.0f);        // 0x407158
static CVec2 kPivotRight(1.0f, 0.6f);                       // 0x407188
static CVec2 kPivotLeft(0.0f, 0.4f);                        // 0x407190
static CFeUVRect kUvSel[3] = { { CVec2(0.5f, 0.0f), CVec2(1.0f, 0.5f) },     // 0x407160
                               { CVec2(0.0f, 0.0f), CVec2(0.5f, 0.5f) },     // 0x4A32F0 / 0x407170
                               { CVec2(0.0f, 0.5f), CVec2(0.5f, 1.0f) } };   // 0x407178
static CFeUVRect kUvHalf  = { CVec2(0.5f, 0.5f), CVec2(1.0f, 1.0f) };        // 0x407100

#define FLD(T, off) (*(T *)((char *)this + (off)))

// Places an image sprite at anchor - pivot * size (an image of `texture`, uv rectangle uv, drawn by Draw2DImage).
static __forceinline void FeIconSprite(CFeSpriteDef *spr, struct CTexture *texture, const CVec2 &uv0,
                                       const CVec2 &uv1, const CVec2 &anchor, const CVec2 &size)
{
    CFeImageCtx *ctx = (CFeImageCtx *)((char *)spr + 0x20);   // TODO(merge): image sprites overlay CFeImageCtx on CFeSpriteDef from +0x20 (invSize..); needs a union member in include/frontend/feicons.h
    ctx->texture = texture;
    ctx->palette = 0;
    ctx->uv0 = uv0;
    ctx->uv1 = uv1;
    CVec4 white;
    white.w = white.z = white.y = white.x = 1.0f;
    CVec2 off = size * 0.5f;
    spr->pos = anchor - off;
    spr->size = size;
    spr->colour = white;
    spr->draw = (PFN_FeSpriteDraw)Draw2DImage;
}

// Lays out the number text `n` ("%d/" or "%d") in the font at (ax, 343), scaled 0.8 / size.
// The sprite is read from its slot again after the text conversion, as in the game (0xC6193).
static __forceinline void FeCountText(CFeSpriteDef *&slot, int n, const char *fmt, CB3GlobeComponent *self, int dstOff,
                                      const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, float height,
                                      float scaleY)
{
    char text[8];
    sprintf(text, fmt, n);
    unsigned short *dst = (unsigned short *)((char *)self + dstOff);   // the game forms the address after sprintf
    Utf8ToUnicodeChecked(text, dst, 6);
    CFeSpriteDef *spr = slot;
    spr->SetupFontText(height, g_font, anchor, pivot, colour, dst, (PFN_FeSpriteDraw)g_hudFontTextDraw);
    CVec2 scale;
    scale.x = 0.8f / spr->size.x;
    scale.y = scaleY / spr->size.y;
    spr->textScale = *(CFeTextScale *)&scale;
}

// The level reached in a profile level table (+0x386 events, +0x3CF vehicles); index -1 counts as finished (3).
// esc480: through an int-returning inline the game's `movsx eax,byte; cmp eax,3` (0xC5CDD) replaces our byte cmp.
static __forceinline int ProfileLevelAt(const SProfileRecord *profile, int base, int idx)
{
    return idx == -1 ? 3 : ((const signed char *)profile)[idx + base];
}

// FUNCTION: 0x000c5b20 ?Func_C5B20@CB3GlobeComponent@@QAE_NH@Z
// j1x MATCH (109 -> 0): the sprites are made invisible only when the last one was just built: 0xC656D leaves the
// function when it exists (a behaviour fix; the diff masks branch targets). History: (i4w 315 -> 109: the vehicle's in-region block reached by gotos from the letter switch (65), the white colour built before the position (22), FeCountText takes the slot by reference and reads the sprite again after the text conversion (34), text[8], FeIconSprite with two CVec2 uvs and the palette before them, the block slots as member accesses. Left: blk[6] stores its second uv and the white colour before the first uv, x before y in the last two scales). Older: 309 (w51h: FeCountText's buffer char text[16], was [24]: the frame is the game's 0x48 now (the 24-byte buffer straddled two 16-byte slots, 0x58); left: the game's uv (the blk[1] switch copy) sits at [esp+0x10] sharing with profile/i/temps and its white CVec4 at [esp+0x40] sharing with the TrackIdRegion name, ours uv + white share [esp+0x20] and the temps/text sit at 0x28/0x44 (uv as four scalars 587, FeIconSprite with scalar uv 577); the game lays the vehicle in-region block out of line after the uv switch (ours inline; direct-return / `out = x != 'A'` / early-return forms of VehicleOutOfRegion 311-412, if-arms swapped 399); earlier 316 (w6c: was 567: FeCountText sets textScale through a CVec2 temp (the game stores both halves through stack slots), the count-text dst address is formed after sprintf (this + offset, not a pointer argument), the vehicle region test is `VehicleOutOfRegion` with the not-in arm first: 567 -> 316); left: frame 0x58 vs 0x48 (an 8-byte slot between the event key buffer and the vehicle name buffer that the game lacks), the vehicle in-region block sits inline (game: out of line after the uv switch), SSE registers in the icon anchors) older notes: convention: game this=EBX with sel on the stack, ours receives this on the stack too (ret 8, frame 0x54 vs 0x48), which shifts every register; flow, call order and field stores follow the disassembly; tried: driver caller with and without FE_ALIGNED_FRAME; sprite blocks and the region lookup are written through helpers, not compared past the prologue; esc165: the region through EventTrackRegion (assets/trackregion.h, one name buffer per step) instead of a separate key buffer, 1288 -> 1224, best score 1224; the this=EBX entry is still the main cause; esc480: this=EBX solved by calling it from a plain export (HarnessEntry2) instead of the FE_ALIGNED_FRAME HarnessEntry (R7d, conv SAME), counts written as if/else on the region test with the m88 increment in both arms, ProfileLevelAt (int-returning: `movsx eax; cmp eax,3`), VehicleInRegion with `if (..) in = true` arms, parent read once at the top, m_layer re-read per Alloc, the uv switch before Alloc, icon/label anchors as the game's CVec2 statics (pos - size * 0.5f): 1150 -> 591; left: frame 0x58 vs 0x48 (name buffers 8 higher), the vehicle-region case blocks laid out in line (game: out of line after the uv switch), slot/regalloc in the sprite blocks; best score 591)
// Builds the globe screen's statistics strip for region `sel`: counts, per region, the events and vehicles of
// the profile that are finished (state 3), then creates the nine strip sprites (globe plate, two icons with
// "n/" and "m" counts, and the same for the totals).
bool CB3GlobeComponent::Func_C5B20(int sel)
{
    m_active = true;
    m_0B = false;
    SProfileRecord *profile;
    int parent = g_feTexDict.m_textureId;
    m_sprite = g_feTexDict.Alloc(parent, m_layer);
    if (!InitGlobeSprite(m_sprite)) {
        if (g_globeMesh) {
            g_scratchLock.busy = 2;
            g_globeMesh = 0;
        }
        g_feTexDict.Free(m_layer, m_sprite);
        m_sprite = 0;
    }
    m_58 = sel;
    m_5c = sel;
    m_54 = 0;
    m_60 = 0.0f;
    profile = g_profile;
    *((char *)&g_game + 0x2d09a) = 0;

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
            if (i == EventTrackRegion(id)) {
                FLD(int, 0x7c + i * 4)++;
                if (ProfileLevelAt(profile, 0x386, j) == 3) {
                    FLD(int, 0x70 + i * 4)++;
                    FLD(int, 0x88)++;
                }
            } else if (ProfileLevelAt(profile, 0x386, j) == 3) {
                FLD(int, 0x88)++;
            }
        }
        for (int j = 0; j < 100; j++) {
            FLD(int, 0x8c)++;
            // Region letter of the vehicle ID: U (US), E (EU) or A (AS).
            // i4w: gotos to one shared block, which the game lays out after the uv switch (231 -> 166).
            char name[13];
            CgsIDToString(g_vehicleIds[j], name);
            switch (i) {
            case 0: if (name[6] == 'U') goto inRegion; break;
            case 1: if (name[6] == 'E') goto inRegion; break;
            case 2: if (name[6] == 'A') goto inRegion; break;
            }
            if (ProfileLevelAt(profile, 0x3cf, j) == 3)
                FLD(int, 0x88)++;
            continue;
        inRegion:
            FLD(int, 0x7c + i * 4)++;
            if (ProfileLevelAt(profile, 0x3cf, j) == 3) {
                FLD(int, 0x70 + i * 4)++;
                FLD(int, 0x88)++;
            }
        }
    }

#define BLK ((CFeSpriteDef **)m_blk)    // i4w: member accesses, not a kept block pointer (125 -> 109)
    if (!BLK[0]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, m_layer + 1);
        CVec2 size(500.0f, 64.0f);
        CVec2 pivot(0.5f, 0.5f);
        CVec2 anchor(320.0f, 345.0f);
        BLK[0] = spr;
        int *kind = (int *)((char *)spr + 0x20);
        *kind = 7;
        spr->pos = anchor - pivot * size;
        spr->size = size;
        spr->colour = *(CVec4 *)g_feCameraTarget;
        spr->draw = (PFN_FeSpriteDraw)FeDrawListBar;
    }
    if (!BLK[1]) {
        CVec2 uv0, uv1;
        switch (sel) {
        case 0: uv0 = kUvSel[0].uv0; uv1 = kUvSel[0].uv1; break;
        case 1: uv0 = kUvSel[1].uv0; uv1 = kUvSel[1].uv1; break;
        case 2: uv0 = kUvSel[2].uv0; uv1 = kUvSel[2].uv1; break;
        }
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, m_layer + 2);
        BLK[1] = spr;
        FeIconSprite(spr, g_feTexture4645C8, uv0, uv1, kIcon1Pos, kIcon1Sz);
    }
    if (!BLK[2]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, m_layer + 2);
        BLK[2] = spr;
        FeIconSprite(spr, g_feTexture464504, CVec2(0.0f, 0.0f), CVec2(1.0f, 1.0f), kIcon2Pos, kIcon2Sz);
    }
    if (!BLK[3]) {
        BLK[3] = g_feTexDict.Alloc(parent, m_layer + 2);
        FeCountText(BLK[3], FLD(int, 0x70 + sel * 4), "%d/", this, 0x90, &kLabel1Pos, &kPivotRight,
                    (const CVec4 *)g_feCameraTarget, 36.0f, 0.8f);
    }
    if (!BLK[4]) {
        BLK[4] = g_feTexDict.Alloc(parent, m_layer + 2);
        FeCountText(BLK[4], FLD(int, 0x7c + sel * 4), "%d", this, 0x9c, &kLabel1Pos, &kPivotLeft,
                    &g_feFade.colour, 25.0f, 0.5f);
    }
    if (!BLK[5]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, m_layer + 2);
        BLK[5] = spr;
        FeIconSprite(spr, g_feTexture4645C8, kUvHalf.uv0, kUvHalf.uv1, kIcon5Pos, kIcon5Sz);
    }
    if (!BLK[6]) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(parent, m_layer + 2);
        BLK[6] = spr;
        FeIconSprite(spr, g_feTexture464504, CVec2(0.0f, 0.0f), CVec2(1.0f, 1.0f), kIcon6Pos, kIcon6Sz);
    }
    if (!BLK[7]) {
        BLK[7] = g_feTexDict.Alloc(parent, m_layer + 2);
        FeCountText(BLK[7], FLD(int, 0x88), "%d/", this, 0xa8, &kLabel2Pos, &kPivotRight,
                    (const CVec4 *)g_feCameraTarget, 36.0f, 0.8f);
    }
    if (!BLK[8]) {
        BLK[8] = g_feTexDict.Alloc(parent, m_layer + 2);
        FeCountText(BLK[8], FLD(int, 0x8c), "%d", this, 0xb4, &kLabel2Pos, &kPivotLeft,
                    &g_feFade.colour, 25.0f, 0.5f);
        // j1x: only a newly built strip starts invisible (0xC656D skips this too when the last sprite exists)
        CVec4 faded;
        faded.x = 1.0f;
        faded.y = 1.0f;
        faded.z = 1.0f;
        faded.w = 0.0f;
        for (int k = 0; k < 9; k++)
            BLK[k]->colour = faded;
    }
    return true;
}
#undef BLK

// FUNCTION: 0x000c6690
// Allocates the globe's sprite; when the globe mesh can't be built, frees it again.
bool CB3GlobeComponent::Show()
{
    int layer = m_layer;
    m_active = true;
    m_0B = false;
    m_sprite = g_feTexDict.Alloc(g_feTexDict.m_textureId, layer);
    if (!InitGlobeSprite(m_sprite)) {
        if (g_globeMesh) {
            g_scratchLock.busy = 2;
            g_globeMesh = 0;
        }
        g_feTexDict.Free(m_layer, m_sprite);
        m_sprite = 0;
    }
    m_58 = 3;
    m_5c = 3;
    m_54 = 8;
    m_60 = 0.0f;
    m_64 = 0.0f;
    return true;
}

// The globe sprite record as the update below sets it (a CSprite from +0x2C, see frontend/fe3d.h): the position at
// +0x20 and the four bytes at +0x34 (alpha/tint of the plate).
struct SGlobeVec3 { float x, y, z; };
struct SGlobeData                       // the record at sprite + 0x20, which the update passes on as a pointer
{
    SGlobeVec3 pos;                     // +0x00 (sprite +0x20)
    char       pad0C[0x16 - 0x0C];
    unsigned char b36;                  // +0x16 (sprite +0x36)
    char b37;                           // +0x17
};
struct SGlobeSprite
{
    char       pad00[0x34];             // position, angles and scale words (CSprite::SetAngles / SetScale)
    unsigned char b34, b35;             // +0x34
    CSprite *Sp() { return (CSprite *)this; }
};
typedef char CheckSize_SGlobeData[sizeof(SGlobeData) == 0x18 ? 1 : -1];

static const float kGlobePitch[3] = { 25.0f, 30.0f, 12.0f };      // 0x3967B4
static const float kGlobeYaw[3]   = { 245.0f, 0.0f, 95.0f };      // 0x3967C0
static CVec4 kGlobeCamA(_mm_set_ps(0.0f, 500.0f, -10.0f, 75.0f)); // 0x4070D0
static CVec4 kGlobeCamB(_mm_set_ps(0.0f, 101.0f, 0.0f, 0.0f));    // 0x4070E0

float FloorF(float x);                      // 0x0001AF40 (out-of-line Floor)

// Sets the colour of strip blocks 1..4: 1..3 `white`, 4 `tint`.
static __forceinline void SetStripColours4(void *const *blk, const CVec4 &white, const CVec4 &tint)
{
    ((CFeSpriteDef *)blk[1])->colour = white;
    ((CFeSpriteDef *)blk[2])->colour = white;
    ((CFeSpriteDef *)blk[3])->colour = white;
    ((CFeSpriteDef *)blk[4])->colour = tint;
}

// Sets the colour of all nine strip blocks: 4 and 8 `tint` (the dim count labels), the rest `white`.
static __forceinline void SetStripColours9(void *const *blk, const CVec4 &white, const CVec4 &tint)
{
    ((CFeSpriteDef *)blk[0])->colour = white;
    ((CFeSpriteDef *)blk[1])->colour = white;
    ((CFeSpriteDef *)blk[2])->colour = white;
    ((CFeSpriteDef *)blk[3])->colour = white;
    ((CFeSpriteDef *)blk[4])->colour = tint;
    ((CFeSpriteDef *)blk[5])->colour = white;
    ((CFeSpriteDef *)blk[6])->colour = white;
    ((CFeSpriteDef *)blk[7])->colour = white;
    ((CFeSpriteDef *)blk[8])->colour = tint;
}

// esc683: the globe cue through an inline candidate. Slot0 is an aligned frame; its direct calls took FindSound
// 0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.
static __forceinline void GlobeMoveCue()
{
    g_sfx.PlayGlobeHigh();
}

// w36b: the game has the turn state twice (states 3 and 4 are separate blocks of the jump table, with the same
// transition-done code and the other yaw blend), i.e. one helper expanded with a constant direction flag
// (the w33a rule: a `static __forceinline` helper with a bool parameter).
#define TG(g) ((SGlobeSprite *)(g)->m_sprite)
#define TGD(g) ((SGlobeData *)((char *)(g)->m_sprite + 0x20))
#define TGPOS(g) (*(CVec4 *)((char *)(g) + 0x10))
// The game calls CVec4::operator= (0x116A0) out of line in states 3 and 4: inline_depth(0) inside the helper keeps
// the operator a call while the helper itself inlines (esc254, moviegains.cpp CopyVec4).
#pragma inline_depth(0)
static inline void SetCamPos(CB3GlobeComponent *g, const CVec4 &v) { TGPOS(g) = v; }
#pragma inline_depth()
// The turn is done: snap to the new region (m_60 is cleared right after this in state 3, after the strip in state 4).
static __forceinline void TurnDoneSnap(CB3GlobeComponent *g, float &pitch, float &yaw)
{
    g->m_58 = g->m_5c;
    SetCamPos(g, kGlobeCamA);
    pitch = kGlobePitch[g->m_58];
    yaw = kGlobeYaw[g->m_58];
    { SGlobeData *d_ = TGD(g); const CVec4 &p_ = TGPOS(g); d_->pos.x = p_.x; d_->pos.y = p_.y; d_->pos.z = p_.z; }
    TG(g)->Sp()->SetAngles(pitch, yaw);
    TG(g)->b34 = 0xff;
    TG(g)->b35 = 0xff;
    { SGlobeData *d_ = TGD(g); d_->b37 = 0xff; d_->b36 = 0; }
    TG(g)->Sp()->SetScale(1.0f, 0.0f);
}

// Re-lays the strip's icons and counts for the new region and resets its colour.
static __forceinline void TurnDoneStrip(CB3GlobeComponent *g)
{
    {
        if (g->m_blk[1]) {
            CVec4 white;
            CVec2 uv1, uv0;
            switch (g->m_58) {
            case 0: uv0 = kUvSel[0].uv0; uv1 = kUvSel[0].uv1; break;
            case 1: uv0 = kUvSel[1].uv0; uv1 = kUvSel[1].uv1; break;
            case 2: uv0 = kUvSel[2].uv0; uv1 = kUvSel[2].uv1; break;
            }
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 0.0f;
            CVec2 pivot(0.5f, 0.5f);
            ((CFeSprite *)g->m_blk[1])->SetImage(&kIcon1Pos, &pivot, &kIcon1Sz, &white, g_feTexture4645C8, &uv0, &uv1, 0);
        }
        if (g->m_blk[2]) {
            CVec4 white;
            CVec2 uv1(1.0f, 1.0f), uv0(0.0f, 0.0f);
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 0.0f;
            CVec2 pivot(0.5f, 0.5f);
            ((CFeSprite *)g->m_blk[2])->SetImage(&kIcon2Pos, &pivot, &kIcon2Sz, &white, g_feTexture464504, &uv0, &uv1, 0);
        }
        if (g->m_blk[3]) {
            char text[6];               // m4x: under 8 bytes, as in the game's frame (a count of at most 173 and '/')
            sprintf(text, "%d/",*(int *)((char *)g + 0x70 + g->m_58 * 4));
            unsigned short *dst = (unsigned short *)((char *)g + 0x90);
            Utf8ToUnicodeChecked(text, dst, 6);
            CVec2 scale(0.8f, 0.8f);
            ((CFeSpriteDef *)g->m_blk[3])->SetupStyledTextB(0.0f, 0.0f, 36.0f, dst, &scale, &kLabel1Pos, &kPivotRight, 2, (const CVec4 *)g_feCameraTarget, g_font);
        }
        if (g->m_blk[4]) {
            char text[6];
            sprintf(text, "%d",*(int *)((char *)g + 0x7c + g->m_58 * 4));
            unsigned short *dst = (unsigned short *)((char *)g + 0x9c);
            Utf8ToUnicodeChecked(text, dst, 6);
            CVec2 scale(0.8f, 0.5f);
            ((CFeSpriteDef *)g->m_blk[4])->SetupStyledTextB(0.0f, 0.0f, 25.0f, dst, &scale, &kLabel1Pos, &kPivotLeft, 2, &g_feFade.colour, g_font);
        }
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 0.0f;
        SetStripColours4(g->m_blk, white, white);
    }
}

static __forceinline void TurnDoneEnd(CB3GlobeComponent *g)
{
    *(float *)((char *)g + 0x6c) = 0.0f;
    g->m_54 = 2;
    GlobeMoveCue();
}

// Turning: blend the pitch and yaw between the old and the new region, the shorter way round (`back`: state 4).
static __forceinline void TurnBlend(CB3GlobeComponent *g, bool back, float &pitch, float &yaw)
{
    float angle = g->m_60 * 720.0f;
    angle *= g_k3A1248;                 // m4x: a statement of its own keeps the game's order (720 first)
    float b = (Cos(angle) + 1.0f) * 0.5f;
    float inv = 1.0f - b;
    pitch = kGlobePitch[g->m_5c] * inv + kGlobePitch[g->m_58] * b;
    if (!back) {
        float from = kGlobeYaw[g->m_58];
        b *= from;                      // i6w: the old region's share in place, before the test (505 -> 499)
        if (kGlobeYaw[g->m_5c] > from)
            yaw = b + kGlobeYaw[g->m_5c] * inv;
        else
            yaw = (kGlobeYaw[g->m_5c] + 360.0f) * inv + b;
    } else {
        inv *= kGlobeYaw[g->m_5c];      // m5x: the new region's share in place, before the test (this arm matches)
        if (kGlobeYaw[g->m_58] > kGlobeYaw[g->m_5c])
            yaw = kGlobeYaw[g->m_58] * b + inv;
        else
            yaw = (kGlobeYaw[g->m_58] + 360.0f) * b + inv;
    }
    SetCamPos(g, kGlobeCamA);
    { SGlobeData *d_ = TGD(g); const CVec4 &p_ = TGPOS(g); d_->pos.x = p_.x; d_->pos.y = p_.y; d_->pos.z = p_.z; }
    TG(g)->Sp()->SetAngles(pitch, yaw);
    TG(g)->b34 = 0xff;
    TG(g)->b35 = 0xff;
    { SGlobeData *d_ = TGD(g); d_->b37 = 0xff; d_->b36 = 0; }
    TG(g)->Sp()->SetScale(1.0f, 0.0f);
    float c = ClampF(g->m_60 * 4.0f, 0.0f, 1.0f);
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f - c;
    CVec4 tint = g_feFade.colour;
    tint.w = white.w;
    SetStripColours4(g->m_blk, white, tint);
}
#undef TG
#undef TGD
#undef TGPOS

static __forceinline void SetGlobePos(CVec4 &p, float x, float y, float z)
{
    p.x = x;
    p.y = y;
    p.z = z;
}

// h9w 839 -> 748: state 2's `* -0.25f` and `* -0.75f` as statements of their own (else VC folds the sign into a
// subtraction), the opaque whites' four stores one by one. Tried on top: the same split of `c * 0.5f + 0.5f`, the angle
// steps in place, whites declared before the tints or per state. Left: the white / tint slots and the scratch registers.
// i2w 748 -> 505: pitch / yaw are one pair for the whole function (game [esp+0x10] / [esp+0xc] in every state), the strip
// fade of states 0 and 5/6 is stored by a copy in each (the game's shared tail is a jump into the second one), state 2
// computes its level step by step in `v`, every white is stored field by field, TurnBlend names `inv`; harness: FloorF
// (0x1AF40) is a COMDAT. Left: the shared tail itself (0xC79C6), the text / scale slots, the scratch-register order.
// FUNCTION: 0x000c6720 (NONMATCHING m17w 81 unchanged, scratch 6 (60 builds; build/agent_m17w/c6720_best.txt), NOT applied (equal arms, a volatile read, two borders). TurnBlend's
// forward arm is right with `one` inside every product and each statement in equal arms on `(int)g > 0`: `b = (b * one) * yaw[m_58]`; first arm `inv = yaw[m_5c] * (inv * one); b = (b * one) + inv; yaw = b;`; the back arm's share
// the same way. State 0: sprite into a local, border, the two stores, border, the copy. Left in the 6: the two index loads (m_5c, m_58) in the wrong order, registers right; a reference to pitch[m_5c] taken first gives the order but turns EAX / ECX (10).
// m14w 81 unchanged, 6 forms on m12w's 73: the old yaw read volatile in the test (to split it from the product) 86, all four reads volatile 75, the new yaw in a local 103. m12w 81 unchanged, 46 forms; scratch 73 without a border: forward arm `if ((int)g > 0) b *= yaw[m_58]; else b *= yaw[m_58];` (keeps its halves
// apart, 79) and its new pitch read volatile (pitch rows right, 73). Left there: `mulss b,[yaw]` in place, eax / ecx turned. m10w 81 unchanged, 15 forms of TurnBlend's forward arm: `b *=` straight from the table (as the back arm), either sum
// order, steps through inv / b, the test turned round, the pitch computed per arm: 99, VC joins the two halves; one sum after the test 303. m9w 87 -> 81, 55 builds: state 7 reads the sprite before it clears the timer. Not applied, 65 / 66: state 0
// the same with a BLOCK_BORDER between its two stores and the position copy (-9), and case 3 with TurnBlend's head written out and a
// BLOCK_BORDER after the first arm's `yaw = ..` (65; it keeps the forward arm's halves apart), or there `b *=` the old yaw read volatile
// (66, 1240 instructions as the game). Left then: b multiplied in place by the memory operand, as in the back arm. m5x 109 -> 87: TurnBlend's back arm multiplies the new region's share in place (no row
// left there), its forward arm reads the old yaw once, state 7 clears m_60 through a pointer. Left: VC joins `x * inv + b` of
// the forward arm's two halves, the game does not. Older: m4x 395 -> 109 (m2p's parameter order included; 91 with pi / 180 multiplied before 720 in TurnBlend, not the game's order): the Lerp result stored without a name (the game's fifth vector, frame 0x54),
// the position copied component by component in states 2, 3/4 and 5/6 (not in 0 and 7), the count texts in buffers under 8 bytes.
// Left: TurnBlend's
// forward arm (the old share multiplied in place in b's register), the m_60 store of states 0 and 7. Older: i6w 505 -> 395:the last LerpCall's result bound to a const reference before the position store, state 5/6's tint copied before the white fill, TurnBlend's old-region share in place, `x * 360` in a local; older: i2w 748 -> 505;older: w48j 895 -> 851 (865 from the first lever; then state 0's `m_60 * (2/3) * 180 + 180` reads 2/3 from .rdata 0x386EF4 as `g_k386EF4[0]` (harness rdata.nogl.cpp defines it; a literal 0.6666667f * 180.0f folds to 120.0f and the compiler then factors the sum as (x*K + 1) * 180) and splits `deg = m_60 * g_k386EF4[0] * 180.0f; rad = (deg + 180.0f) * g_k3A1248`: 872 for the line alone, 851 with the split; the same split at case 2's `(x * 180 + 180)` site measured 855, worse, not kept): `int parent = g_feTexDict.m_textureId;` is read at the top, before `if (!m_sprite)` (the game loads [0x557A34] into ECX ahead of `push edi; xor edi,edi; cmp eax,edi`); the late read had the position copy in the first states rotate its scratch registers (EDX/EAX/ECX instead of EAX/ECX/EDX): those rows now agree, what is left is the 8-byte-higher slot numbering ([esp+0x18]/[esp+0x14] where the game has [esp+0x10]/[esp+0xc]) and case 8's -100.0 (loaded first, stored after the dt multiply; only an AssignRef-style store lever moves it: not used); older w46b 1230 -> 895, insns 1227 -> 1230 (game 1240), skeleton 215 -> 106: (1) the SetupStyledTextB stand-in (harness slot0.cpp) takes `this` on the stack (CONV_STACK_THIS: conv SAME, 974 -> 877); (2) case 5/6's three alpha values are `float a = 1.0f; if (m_60 > 0.25f) a = 0; else if (m_60 > 0) a = ..` with m_60 re-read per compare (the game's loads are per block; a `float t = m_60` local with nested ternaries: 1058 -> 987), `deg = a * 180.0f` as its own statement (987 -> 974); (3) TurnDoneStrip: icon-1 uv1/uv0 have no default initialisers (the game stores none: 1230 -> 1186), `pivot` is declared in each arm after the white fill (1178 -> 1124), each SetImage arm has its own `white` and the final SetStripColours4 a fresh one (an address-escaped local is reloaded before every sprite colour store: 1124 -> 1068); (4) TurnBlend's `by = b * yaw[m_58]` shared by both yaw arms (1068 -> 1058); (5) AL 0xff idiom SOLVED: SGlobeData::b37 is a signed `char` while b34/b35/b36 are unsigned char: the game keeps 255 in AL for the three unsigned stores and the signed -1 for b37 stays an immediate (the compiler shares equal constants, and 255 != -1); score 877 -> 895 only because the scratch-register rotation now starts one register off, the instruction stream is 7 closer. Left: case 2's out-of-line else arm (game: after the case's colour code, jumping back into the v store), states 0 and 5/6's per-arm white / tint words 0 and 3 with the tail copying words 1, 2 (StripFade9 expanded in both arms with return: 1343, no cross-jump), registers. Older: w40b 1341 -> 1230(insns 1267 -> 1227, game 1240; skeleton 241 -> 215): states 0 and 5/6 end in ONE shared nine-colour store (`stripAlpha = ..; break;` out of the switch, then white/tint/SetStripColours9 once: the game's `jmp 0xc79c6` from state 0 into the tail state 5/6 falls into; 1341 -> 1251), and state 0's alpha is written straight into stripAlpha instead of a local `s` copied (the cos arithmetic then stays x87 as the game's: 1251 -> 1230). Tried, worse: white/tint as switch-level CVec4 locals filled per state (1300); case 2's `if (m_60 <= 0.6f) {B} else {A}` to put the game's far arm (+0x4b2, after the colour code) last (1266). Left: case 2's else arm is out of line in the game; the AL 0xff idiom; slots/registers. Older: w36b 2194 -> 1341, insns 987 -> 1267 (game 1240), skeleton diff 515 -> 241: states 3 and 4 are two separate blocks of the game's jump table (the draft's `case 3: case 4:` was one block with an `m_54 == 3` test): TurnDoneSnap / TurnDoneStrip / TurnDoneEnd / TurnBlend(back) TU-local forceinline helpers, with m_60 cleared right after the snap in state 3 and after the strip in state 4 (the game's two done blocks differ in that store, which is why the compiler does not cross-jump the whole block: with identical text it merged them, 1886); CVec4::operator= (0x116A0) out of line in both turn blocks through SetCamPos under #pragma inline_depth(0) (esc254, moviegains.cpp CopyVec4: 1968 -> 1886); left: the game keeps 0xff in AL for the b34/b35 stores of cases 8/0/1/3/4 (`a = b = 0xff` chains and separate stores both give immediates), cases 0 and 5/6 share the nine-colour store tail (jmp 0xc79c6) with the tint words 0 and 3 loaded before the jump and 1, 2 in the tail, ours expands it twice, scratch registers and slots; older: convention and frame match (this=ECX, ret 4, sub esp,0x54); state flow decoded from the whole disassembly but not yet scheduled like the game; tried: struct-copy of the position via a pointer to sprite+0x20, chained 0xff byte stores; f6c 2198 -> 2194: `angle *= g_k3A1248;` as its own statement at the turning blend (RULES f5); the same split at the other four Cos sites measured neutral one by one, not applied)
// Remaining differences seen: (1) the game keeps 0xff in AL for the 0x34/0x35 byte stores but stores 0x37 as an immediate; (2) the
// position copy uses ECX/EDX/ECX in the game (ours EDX/EAX/ECX); (3) case 8 loads -100.0 first and stores it after the dt multiply;
// (4) the Lerp (0x340E0) and CVec4::operator= (0x116A0) calls are out of line in states 3-6 but inlined (movaps) in states 0 and 7;
// the stand-in set (harness/frontend/widgets/C_vt_003AB530.slot0.cpp) expands the header inline Lerp.
// The globe widget's update: spin / fly-in / strip fade state machine.
// Slot 0 (update, dt on the stack): m_54 is the state. 8 = intro spin, 0 = fly in, 1 = strip appears, 2 = strip
// fade-in, 3 / 4 = turn to region m_5c (the two directions), 5 / 6 = fly out, 7 = parked.
void CB3GlobeComponent::Slot0(int arg)
{
    float dt = *(float *)&arg;
    int parent = g_feTexDict.m_textureId;
    if (!m_sprite) {
        m_sprite = g_feTexDict.Alloc(parent, m_layer);
        if (!InitGlobeSprite(m_sprite)) {
            if (g_globeMesh) {
                g_scratchLock.busy = 2;
                g_globeMesh = 0;
            }
            g_feTexDict.Free(m_layer, m_sprite);
            m_sprite = 0;
            return;
        }
    }
#define GS ((SGlobeSprite *)m_sprite)
#define POS FLD(CVec4, 0x10)                // TODO(merge): the camera position of the widget
#define GD ((SGlobeData *)((char *)m_sprite + 0x20))
#define COPY_POS() { SGlobeData *d_ = GD; d_->pos = *(SGlobeVec3 *)&POS; }
#define SET_B3637(a, b) { SGlobeData *d_ = GD; d_->b37 = (a); d_->b36 = (b); }
#define SPRITE_FLAGS() { GS->b34 = 0xff; GS->b35 = 0xff; SET_B3637(0xff, 0); }
    float pitch, yaw;                   // the globe's angles, one pair for every state
    switch (m_54) {
    case 8:
        m_60 = 0.0f;
        SetGlobePos(POS, -100.0f, 0.0f, 1000.0f);
        m_64 = dt * 20.0f + m_64;
        if (m_64 > 360.0f)
            m_64 = m_64 - 360.0f;
        COPY_POS();
        GS->Sp()->SetAngles(10.0f, m_64);
        GS->b34 = 0xff;
        GS->b35 = 0xff;
        SET_B3637(0xff, 0xff);
        GS->Sp()->SetScale(1.0f, 0.0f);
        return;
    case 0: {
        m_60 = m_60 + dt;
        POS = kGlobeCamA;
        pitch = kGlobePitch[m_58];
        yaw = kGlobeYaw[m_58];
        if (m_60 > 1.5f) {
            GlobeMoveCue();
            m_60 = 0.0f;
            m_54 = 1;
            COPY_POS();
            GS->Sp()->SetAngles(pitch, yaw);
            SPRITE_FLAGS();
            GS->Sp()->SetScale(1.0f, 0.0f);
            return;
        }
        float deg = m_60 * g_k386EF4[0] * 180.0f;
        float rad = (deg + 180.0f) * g_k3A1248;
        float stripAlpha = (Cos(rad) + 1.0f) * 0.5f;
        COPY_POS();
        GS->Sp()->SetAngles(pitch, yaw);
        GS->b34 = 0xff;
        GS->b35 = (unsigned char)(stripAlpha * 255.0f);
        SET_B3637(0xff, 0);
        GS->Sp()->SetScale(1.0f, 0.0f);
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = stripAlpha;
        CVec4 tint = g_feFade.colour;
        tint.w = stripAlpha;
        SetStripColours9(m_blk, white, tint);
        return;
    }
    case 1: {
        CVec4 tint = g_feFade.colour;
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        SetStripColours9(m_blk, white, tint);
        FLD(float, 0x6c) = 1.25f;
        m_54 = 2;
        return;
    }
    case 2: {
        float v;
        if (m_60 > 0.6f) {
            float x = (m_60 - 0.6f) * 1.6666666f;
            x -= (float)(int)FloorF(x);
            float deg = x * 360.0f;     // i6w: 499 -> 489
            v = Cos(deg * g_k3A1248);
            v *= 0.5f;
            v += 0.5f;
            v *= -0.25f;                    // h9w: its own statement, else VC folds the sign away (0xC6B29)
            v += 0.5f;
        } else {
            float x = m_60 * 1.6666666f;
            if (x > 0.0f) {
                x *= 180.0f;
                x += 180.0f;
                v = Cos(x * g_k3A1248);
                v += 1.0f;
                v *= 0.5f;
                v *= -0.75f;
                v += 1.0f;
            } else {
                v = 0.0f;
            }
        }
        if (FLD(float, 0x6c) < 0.25f) {
            CVec4 tint = g_feFade.colour;
            float fade = FLD(float, 0x6c) * 4.0f;
            CVec4 white;
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = fade;
            tint.w = fade;
            SetStripColours4(m_blk, white, tint);
        } else {
            CVec4 tint = g_feFade.colour;
            CVec4 white;
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 1.0f;
            SetStripColours4(m_blk, white, tint);
        }
        FLD(float, 0x6c) = FLD(float, 0x6c) + dt;
        m_60 = m_60 + dt;
        POS = kGlobeCamA;
        pitch = kGlobePitch[m_58];
        yaw = kGlobeYaw[m_58];
        { SGlobeData *d_ = GD; d_->pos.x = POS.x; d_->pos.y = POS.y; d_->pos.z = POS.z; }
        GS->Sp()->SetAngles(pitch, yaw);
        GS->b34 = 0xff;
        GS->b35 = 0xff;
        SET_B3637((unsigned char)m_58, (unsigned char)(v * 255.0f));
        GS->Sp()->SetScale(1.0f, 0.0f);
        return;
    }
    case 3:
        m_60 = m_60 + dt;
        if (m_60 > 0.25f) {
            TurnDoneSnap(this, pitch, yaw);
            m_60 = 0.0f;
            TurnDoneStrip(this);
            TurnDoneEnd(this);
            return;
        }
        TurnBlend(this, false, pitch, yaw);
        return;
    case 4:
        m_60 = m_60 + dt;
        if (m_60 > 0.25f) {
            TurnDoneSnap(this, pitch, yaw);
            TurnDoneStrip(this);
            m_60 = 0.0f;
            TurnDoneEnd(this);
            return;
        }
        TurnBlend(this, true, pitch, yaw);
        return;
    case 5:
    case 6: {
        m_60 = m_60 + dt;
        GS->Sp()->SetAngles(kGlobePitch[m_58], kGlobeYaw[m_58]);
        GS->b35 = 0xff;
        SET_B3637(0xff, 0);
        if (m_60 > 0.15f && m_54 == 5)
            m_54 = 6;
        if (m_60 > 0.25f) {
            m_60 = 0.0f;
            m_54 = 7;
            POS = kGlobeCamB;
            { SGlobeData *d_ = GD; const CVec4 &p_ = POS; d_->pos.x = p_.x; d_->pos.y = p_.y; d_->pos.z = p_.z; }
            GS->b34 = 0;
            // BEHAVIOUR FIX (0xC7828): the game pushes (x = 0 (EDI), y = 1.0f) here, not (1, 0)
            GS->Sp()->SetScale(0.0f, 1.0f);
            return;
        }
        float a = 1.0f;
        if (m_60 > 0.25f)
            a = 0.0f;
        else if (m_60 > 0.0f)
            a = 1.0f - m_60 * 4.0f;
        float bb = 1.0f;
        if (m_60 > 0.25f)
            bb = 0.0f;
        else if (m_60 > 0.15f)
            bb = 1.0f - (m_60 - 0.15f) * 10.000001f;
        float cc = 0.0f;
        if (m_60 > 0.25f)
            cc = 1.0f;
        else if (m_60 > 0.0f)
            cc = m_60 * 4.0f;
        float deg = a * 180.0f;
        float cs = Cos((deg + 180.0f) * g_k3A1248);
        POS = LerpCall(kGlobeCamA, kGlobeCamB, cc * cc);    // m4x: the temporary is the game's fourth vector slot
        COPY_POS();
        GS->b34 = (unsigned char)(bb * 255.0f);
        GS->Sp()->SetScale((cs + 1.0f) * 0.5f, 0.0f);
        float stripAlpha = 1.0f - m_60 * 3.3333333f;
        CVec4 tint = g_feFade.colour;
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = stripAlpha;
        tint.w = stripAlpha;
        SetStripColours9(m_blk, white, tint);
        return;
    }
    case 7:
        POS = kGlobeCamB;
        pitch = kGlobePitch[m_58];
        yaw = kGlobeYaw[m_58];
        {
            float *timer = &m_60;           // m5x: through a pointer, or the store sinks below the position copy (109 -> 107)
            CFeSpriteDef *sprite = m_sprite;    // m9w: read before the store, the game's order (87 -> 81)
            *timer = 0.0f;
            SGlobeData *data = (SGlobeData *)((char *)sprite + 0x20);
            data->pos = *(SGlobeVec3 *)&POS;
        }
        GS->Sp()->SetAngles(pitch, yaw);
        GS->b34 = 0;
        GS->b35 = 0xff;
        SET_B3637(0xff, 0);
        GS->Sp()->SetScale(0.0f, 1.0f);   // BEHAVIOUR FIX (0xC7AA2): (0, 1) as at 0xC7828, not (1, 0)
        return;
    default:
        m_60 = 0.0f;
        return;
    }
#undef GS
#undef POS
#undef COPY_POS
#undef SPRITE_FLAGS
#undef SET_B3637
#undef GD
}

// FUNCTION: 0x000c7c20
// Starts moving from the current position m_58 to `target`; m_54 is the transition kind (3 or 4
// for a step of one, 4 or 3 plus one otherwise, by direction).
void __fastcall CB3GlobeComponent::Func_C7C20(int target)
{
    int cur = m_58;
    m_60 = 0.0f;
    if (target > cur)
        m_54 = (target - cur == 1) ? 3 : 4;
    else
        m_54 = (cur - target == 1) ? 4 : 3;
    m_5c = target;
}

// FUNCTION: 0x000c7af0
// Release: frees the globe mesh lock and every sprite block the widget holds.
void CB3GlobeComponent::Release()
{
    CGlobeMesh *mesh = g_globeMesh;
    m_active = false;
    if (mesh) {
        g_scratchLock.busy = 2;
        g_globeMesh = 0;
    }
    g_feTexDict.Free(m_layer, m_sprite);
    m_sprite = 0;
    if (m_blk[0]) {
        g_feTexDict.Free(m_layer + 1, m_blk[0]);
        m_blk[0] = 0;
    }
    if (m_blk[1]) {
        g_feTexDict.Free(m_layer + 2, m_blk[1]);
        m_blk[1] = 0;
    }
    if (m_blk[2]) {
        g_feTexDict.Free(m_layer + 2, m_blk[2]);
        m_blk[2] = 0;
    }
    if (m_blk[3]) {
        g_feTexDict.Free(m_layer + 2, m_blk[3]);
        m_blk[3] = 0;
    }
    if (m_blk[4]) {
        g_feTexDict.Free(m_layer + 2, m_blk[4]);
        m_blk[4] = 0;
    }
    if (m_blk[5]) {
        g_feTexDict.Free(m_layer + 2, m_blk[5]);
        m_blk[5] = 0;
    }
    if (m_blk[6]) {
        g_feTexDict.Free(m_layer + 2, m_blk[6]);
        m_blk[6] = 0;
    }
    if (m_blk[7]) {
        g_feTexDict.Free(m_layer + 2, m_blk[7]);
        m_blk[7] = 0;
    }
    if (m_blk[8]) {
        g_feTexDict.Free(m_layer + 2, m_blk[8]);
        m_blk[8] = 0;
    }
}
