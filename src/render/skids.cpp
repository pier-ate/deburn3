// skids (config/tu_split.csv tu 70, 0x3B0B0-0x3BFB0, .CRT$XCU segment 64).
// Skid marks: allocation, point laying, expiry and drawing (see include/render/skids.h).
#include "core/conv.h"
#include "core/ftoi.h"
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include <xtl.h>
#include <d3dx8math.h>
#include "rw/rwcore.h"
#include "render/skids.h"
#include "track/texdict.h"

extern CTexDict *g_hudTextures;         // 0x004D1FE0 (declared in hud/hudwidget.h)

// 0x003FBD10: skid points sit 8.5 cm above the contact point.
CVec4 g_skidLift = _mm_setr_ps(0.0f, 0.0854f, 0.0f, 0.0f);

// FUNCTION: 0x0003b0b0
inline void CSkidMgr::CopyPoint(CSkidPoint *dst, int to, const CSkidPoint *src, int from)
{
    dst[to] = src[from];
}

// FUNCTION: 0x0003b0e0
// Puts every skid on the free list with its two point slots, and empties the per-type lists.
bool CSkidMgr::Init()
{
    free.count = 0;
    for (int i = 0; i < SKID_MAX_SKIDS; i++) {
        free.Push(&skids[i]);
        skids[i].typeIndex = -1;
        skids[i].points = points[0][i];
        skids[i].backPoints = points[1][i];
    }
    for (int t = 0; t < SKID_NUM_TYPES; t++) {
        CSkidList &l = lists[t];
        l.count = 0;
        l.max = SKID_MAX_SKIDS;
        memset(l.skids, 0, sizeof(l.skids));
    }
    buffer = 0;
    if (m_21638 == -1)
        m_21638 = 0;
    return true;
}

// FUNCTION: 0x0003b180
// Frees the skids whose last point is older than their type's fade time.
void CSkidMgr::Update()
{
    for (int t = 0; t < SKID_NUM_TYPES; t++) {
        for (int i = 0; i < lists[t].count; i++) {
            CSkid *s = lists[t].skids[i];
            if (g_worldTime - s->time > s->type->fadeTime) {
                s->typeIndex = -1;
                lists[t].RemoveAt(i);
                free.Push(s);
                i--;
            }
        }
    }
}

// FUNCTION: 0x0003b240
// Takes a skid off the free list and appends it to its type's list.
CSkid *CSkidMgr::Alloc(int type)
{
    if (free.IsEmpty())
        return NULL;
    CSkid *s = free.Pop();
    s->type = &g_skidTypes[type];
    CSkidList &l = lists[type];
    s->time = -1.0f;
    s->flags = 0;
    s->numPoints = 0;
    l.Add(s);
    s->typeIndex = (char)type;
    return s;
}

// FUNCTION: 0x0003b2b0
// Draws every type's skids, then flips the point buffers.
void CSkidMgr::Render()
{
    // The game keeps `this` on the stack (ret 4); dead asm naming `this` does the same without
    // emitting code (docs/research/ltcg-conventions.md R2).
    CONV_STACK_THIS();
    BeginSkids();
    for (int t = 0; t < SKID_NUM_TYPES; t++) {
        CSkid **list = lists[t].skids;
        int n = lists[t].count;
        if (n > 0)
            DrawSkids(&g_skidTypes[t], list, n, t);
    }
    for (int i = 0; i < SKID_MAX_SKIDS; i++) {
        CSkid &s = skids[i];
        CSkidPoint *p = s.backPoints;
        s.backPoints = s.points;
        s.points = p;
    }
    int next = 1 - buffer;
    memcpy(points[next], points[buffer], sizeof(points[0]));
    buffer = next;
    EndSkids();
}

// CopyPoint is an inline the game calls out of line (its COMDAT copy heads the TU), so the
// caller treats it as clobbering every scratch register and spills `now` across it.
#pragma inline_depth(0)
// FUNCTION: 0x0003b350
// Adds a point to a wheel's skid, starting a new skid when there is none of this type, the
// last point is more than 1.5 frames old, or the skid is full. A full skid that is still being
// laid continues into the new one from its last point.
// h5b: a manager member taking the wheel's trail (like CScrapeMgr::AddPoint 0x44EF0): the caller 0x1807C0 adds
// 0x3A370 and pushes the manager last, after the vectors, at all three of its call sites.
void CSkidMgr::AddPoint(CSkidTrail *trail, int type, const CVec4 &pos, const CVec4 &normal,
                        const CMatrix *mat)
{
    float now = g_worldTime;
    if (trail->time == -1.0f || g_frameTime * 1.5f + trail->time < now || trail->skid->typeIndex != type ||
        trail->skid->numPoints == SKID_MAX_POINTS) {
        CSkid *s = Alloc(type);
        if (s == NULL)
            return;
        if (trail->skid != NULL && g_frameTime * 1.5f + trail->time >= now &&
            trail->skid->numPoints == SKID_MAX_POINTS) {
            const CSkidPoint *last = trail->skid->points;
            CopyPoint(s->points, s->numPoints, last, SKID_MAX_POINTS - 1);
            s->numPoints++;
            s->time = last[SKID_MAX_POINTS - 1].side.w;
            s->flags |= SKID_CONTINUED;
        }
        trail->skid = s;
    }
    trail->time = now;
    trail->skid->AddPoint(pos, mat, normal);
}
#pragma inline_depth()

// FUNCTION: 0x0003b430
// Appends a point (lifted off the road and moved into world space by mat), or moves the last
// point instead while the strip keeps going straight. The side vector is dir x normal.
bool CSkid::AddPoint(const CVec4 &pos, const CMatrix *mat, const CVec4 &normal)
{
    float now = g_worldTime;
    CVec4 p = Vec4Add(pos, g_skidLift);
    if (mat != NULL)
        p = TransformPoint(*mat, p);
    CVec4 side;
    if (numPoints) {
        unsigned long j = numPoints - 1;
        // matching: `last` read through a copy of the index (permuter_tier2_1104; points[j] directly: 1 regalloc)
        unsigned long lastIdx = j;
        CVec4 last = points[lastIdx].pos;
        CSkidPoint *pts = points;
        CVec4 dir = Vec4Sub(p, last);
        if (IsNearZero(dir))
            return false;
        dir.Normalise();
        side = Vec4Cross(dir, normal);
        if (numPoints == 1 && !(flags & SKID_CONTINUED)) {
            pts[0].side.x = side.x;
            pts[0].side.y = side.y;
            pts[0].side.z = side.z;
        } else {
            int k = numPoints - 2;
            CVec4 prev = pts[k].pos;
            CVec4 lastDir = Vec4Sub(last, prev);
            float d = dir.Dot(lastDir);
            if (d > lastDir.Length() * 0.9995f) {
                pts[j].pos = p;
                CopyXYZ(points[j].side, side);
                points[j].side.w = now;
                time = now;
                return true;
            }
        }
    }
    points[numPoints].pos = p;
    CopyXYZ(points[numPoints].side, side);
    points[numPoints].side.w = now;
    numPoints++;
    time = now;
    return true;
}

// FUNCTION: 0x0003b6b0
// Modulated texture and diffuse with alpha kill, alpha blending on, no specular or z-write,
// FVF xyz|diffuse|tex1, identity world transform.
void BeginSkids()
{
    g_rwXbStageTexture[0] = NULL;
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    RwXbSetStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    RwXbSetStageState(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_ENABLE);
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    RwXbSetStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    RwXbSetStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_SPECULARENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetVertexShader(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    RwXbSetPixelShader(0);

    __declspec(align(16)) D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    D3DDevice_SetTransform(D3DTS_WORLD, &identity);
}

// FUNCTION: 0x0003b920
// Back to normal alpha blending, alpha kill off.
void EndSkids()
{
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
}

// w49ak (123, unchanged): `int n = s->numPoints; if (n < 2) continue;` (the game's early movsx + `cmp ebx,2`, n spilled to [esp+0x3c] at once) gives
// the load but ranks n among the named slots (every slot below shifts by 4, s 0x18, n 0x10): 127; `(int)s->numPoints < 2` before the n-after-Begin
// form = no change (byte cmp kept). The game's slot pair (c spill 0x2c, halfWidth temp 0x30) is reversed in ours in every variant.
// FUNCTION: 0x0003ba10  (NONMATCHING h9b 88 -> 62 with the source unchanged: the harness links the real d3d8ltcg.lib (BeginSkids matches with -inlT58). Left: `or [esi+8],0x800` at Begin and the inner loop's head registers; an early `int n` before the `n < 2` test gives the game's head but 69. ~770 climber builds + 23 forms. h5b 123 -> 88 (a 330 s climb): the colour is packed before the side vector is scaled, `offset = side` and `offset = offset * halfWidth` assigned; w49aa 221 -> 123: (1) the side vector is `CVec4 offset; offset.v = s->points[j].side.v;` declared before the lerps and scaled in place (`offset *= halfWidth`): the game loads it with ONE movaps into XMM1 ahead of the colour maths and keeps it there (a `CVec4 offset = side` copy-constructs through four GPR moves and costs +50: 277); (2) left and right are one local `v` (`v = pos - offset` stored, then `v = pos + offset`): one vector slot fewer, frame 0x78 -> 0x68 = game; (3) the colour components are `unsigned char c0..c3` from FloatToInt with the Horner pack `(((c3 << 8 | c1) << 8 | c2) << 8) | c0` (the byte pack of esc430 note below now lines up: 183 -> 123); (4) `n = s->numPoints` read after Begin (the game's n is a compiler temp at [esp+0x3c], above the named slots; `int n` before the `n < 2` test ranks n first and shifts count/s/now one slot up: 127; no named n at all reloads it per point: 149). Left: the early movsx of numPoints (game loads it once before the test), the loop-head register split (game s in [esp+0x14] reloaded per point, ours EBX) and the c2 spill / halfWidth temp slots swapped (game 0x2c / 0x30). esc430: the four colour conversions are FloatToInt (core/ftoi.h, asm cvttss2si eax,[mem]): 267 -> 221, every lerp/store/cvttss2si now as the game. Left: the pack. The game builds it with bytes (`xor ebx,ebx; mov bh,al; mov bl,dl; movzx eax,byte [c2 spill]; movzx ecx,cl`, Horner order ((c3<<8|c1)<<8|c2)<<8|c0) = unsigned char components: `unsigned char cN = (unsigned char)FloatToInt(..)` + the Horner expression gives exactly those byte forms but schedules the pack after the halfWidth/offset block and spills c0 not c2 (232; colour before `left` changed nothing); int + D3DCOLOR_ARGB or int + explicit Horner masks: 221. p54: real d3d8ltcg.lib does not help here (its inlined SetFence stays inline, BeginSkids regresses) so the stand-ins stay; `volatile float f_i` per lerp gets cvttss2si [mem] but the game interleaves lerp/store/cvt with c0 in ECX, c1 in EDX, c2 spilled to [esp+0x2c], then byte-packs via bh/bl; the four colour conversions; the game stores each lerped component to a stack float and converts with `cvttss2si r,[mem]`, this build fuses (int) and the byte mask into x87 _ftol2 calls. State set-up, texture lookup, Begin/End and the push-buffer writes match)
// Draws one type's skids as immediate-mode triangle strips: per point, a left and a right vertex
// at +-width/2 along the side vector, fading colour and width with the point's age. typeIndex is
// unused (LTCG drops it; the caller still counts it, 0x3B2E7).
void DrawSkids(const CSkidType *type, CSkid **skids, int count, int typeIndex)
{
    static CVec4 s_unused;          // guard 0x00754B90; never read
    float now = g_worldTime;
    g_rwXbStageTexture[0] = g_hudTextures->Find(type->texName);
    switch (type->blend) {
    case 1:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    case 2:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    case 3:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_REVSUBTRACT);
        break;
    }
    RwXbFlushRenderStates();

    for (int i = 0; i < count; i++, skids++) {
        CSkid *s = *skids;
        if (s->numPoints < 2)
            continue;
        D3DDevice_Begin(D3DPT_TRIANGLESTRIP);
        int n = s->numPoints;
        for (int j = 0; j < n; j++) {
            float t = (now - s->points[j].side.w) / type->fadeTime;
            CVec4 offset;
            offset = s->points[j].side;
            CVec4 pos = s->points[j].pos;
            if (t > 1.0f)
                t = 1.0f;
            unsigned char c0 = (unsigned char)FloatToInt((type->endColour[0] - type->colour[0]) * t + type->colour[0]);
            unsigned char c1 = (unsigned char)FloatToInt((type->endColour[1] - type->colour[1]) * t + type->colour[1]);
            unsigned char c2 = (unsigned char)FloatToInt((type->endColour[2] - type->colour[2]) * t + type->colour[2]);
            unsigned char c3 = (unsigned char)FloatToInt((type->endColour[3] - type->colour[3]) * t + type->colour[3]);
            float halfWidth = ((type->endWidth - type->width) * t + type->width) * 0.5f;
            D3DCOLOR colour = (((c3 << 8 | c1) << 8 | c2) << 8) | c0;   // byte order as in the game
            offset = offset * halfWidth;
            CVec4 v = Vec4Sub(pos, offset);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, colour);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, (float)j, 0.0f);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,v.x, v.y, v.z, 1.0f);
            v = Vec4Add(pos, offset);
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, colour);
            D3DDevice_SetVertexData2f(D3DVSDE_TEXCOORD0, (float)j, 1.0f);
            D3DDevice_SetVertexData4f(D3DVSDE_POSITION,v.x, v.y, v.z, 1.0f);
        }
        D3DDevice_End();
    }
}
