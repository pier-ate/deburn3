// skids (config/tu_split.csv tu 70, 0x3B0B0-0x3BFB0, .CRT$XCU segment 64).
// Skid marks: allocation, point laying, expiry and drawing (see include/render/skids.h).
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
#include "core/conv.h"
#include "core/vec4init.h"
#include "core/ftoi.h"
#include <xtl.h>
#include <d3dx8math.h>
#include "rw/rwcore.h"
#include "render/skids.h"
#include "track/texdict.h"

// The file's own constants, in the game's order (row 73 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krSkidLift = 0.0854f;                                       // metres above the point of contact


#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (declared in hud/hudwidget.h)

// Skid points sit 8.5 cm above the contact point. (b4x) Static bytes in the game, no start-up code: core/vec4init.h.
CVec4F g_skidLift(0.0f, krSkidLift, 0.0f, 0.0f);             // 0x003FBD10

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

// FUNCTION: 0x0003ba10  (MATCH i1b, 62 -> 0: the position is copied through a pointer local and the side vector through the
// full member path; the colour components are unsigned chars from FloatToInt, packed before the side vector is scaled)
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
        int n = s->numPoints;
        if (n < 2)
            continue;
        D3DDevice_Begin(D3DPT_TRIANGLESTRIP);
        for (int j = 0; j < n; j++) {
            // Only the position goes through the local: that keeps its address apart from side's.
            const CSkidPoint *points = s->points;
            CVec4 pos = points[j].pos;
            CVec4 offset;
            offset = s->points[j].side;
            float t = (now - s->points[j].side.w) / type->fadeTime;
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
const char *g_vehicleMaterialDir = "../export/ValueDB/VehicleMaterial/"; // 0x003E7BBC (q27x: nothing reads these three)
const char *g_vehicleMaterialCfg = "../export/ValueDB/VehicleMaterial/default.cfg"; // 0x003E7BC0
int g_3E7BC4 = 60;                                       // 0x003E7BC4
CSkidType g_skidTypes[SKID_NUM_TYPES] = {                // 0x003E7BC8
    { "fxskid", 2, 0.25f, 0.0f, { 96.0f, 96.0f, 96.0f, 64.0f }, { 32.0f, 32.0f, 32.0f, 32.0f }, 0.3f },
    { "fxskid", 1, 0.25f, 0.25f, { 0.0f, 0.0f, 0.0f, 64.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, 15.0f },
    { "fxskid", 1, 0.15f, 0.15f, { 10.0f, 10.0f, 10.0f, 64.0f }, { 10.0f, 10.0f, 10.0f, 0.0f }, 15.0f },
    { "fxskid", 1, 0.25f, 0.25f, { 89.0f, 89.0f, 89.0f, 32.0f }, { 89.0f, 89.0f, 89.0f, 0.0f }, 15.0f },
    { { 0 }, 0, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, 0.0f },
};
// ==== end of data ====
