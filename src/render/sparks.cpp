// sparks (config/tu_split.csv tu 83, 0x44BF0-0x458C0, .CRT$XCU segment 77).
// Scrape trails (include/render/sparks.h): allocation, point laying, expiry and drawing. A copy of
// the skid-mark code (src/render/skids.cpp) for one type of 32 trails.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include <d3dx8math.h>
#include <string.h>
#include "rw/rwcore.h"
#include "render/sparks.h"
#include "core/conv.h"
#include "cg1/twod.h"
#include "core/ftoi.h"

extern CTexDict *g_hudTextures;         // 0x004D1FE0 (declared in hud/hudwidget.h)

CScrapeType g_scrapeTypes[SCRAPE_NUM_TYPES];   // 16-aligned through the type (render/sparks.h, mvp_loop57)
CRandom     g_scrapeRandom;

// FUNCTION: 0x00044bf0 ??0CScrapeMgr@@
// Sets up the scrape type (light grey, fading out over 15 s while narrowing from 1.75 to 1.5) and
// the free list, and seeds the trails' random generator.
CScrapeMgr::CScrapeMgr()
{
    CScrapeType &t = g_scrapeTypes[0];
    t.colour[0] = 0.78f;
    t.colour[1] = 0.78f;
    t.colour[2] = 0.78f;
    t.colour[3] = 0.86f;
    t.endColour[0] = 0.78f;
    t.endColour[1] = 0.78f;
    t.endColour[2] = 0.78f;
    t.endColour[3] = 0.625f;
    strcpy(t.texName, "fxscrape");
    t.texture = NULL;
    t.blend = 1;
    t.width = 1.75f;
    t.endWidth = 1.5f;
    t.fadeTime = 15.0f;
    free.Init(freeItems, SCRAPE_MAX_TRAILS);
    m_8B14 = -1;
    g_scrapeRandom.b = 0x02B9D6F8;
    g_scrapeRandom.a = 0xFD462907;
}

// FUNCTION: 0x00044cf0
// Puts every trail on the free list and empties the live list.
bool CScrapeMgr::Init()
{
    free.count = 0;
    for (int i = 0; i < SCRAPE_MAX_TRAILS; i++) {
        free.Push(&trails[i]);
        trails[i].typeIndex = -1;
    }
    for (int t = 0; t < SCRAPE_NUM_TYPES; t++) {
        CScrapeTrailList &l = lists[t];
        l.count = 0;
        l.max = SCRAPE_MAX_TRAILS;
        memset(l.items, 0, sizeof(l.items));
    }
    if (m_8B14 == -1)
        m_8B14 = 0;
    return true;
}

// FUNCTION: 0x00044d70
// Frees the trails that have faded out.
void CScrapeMgr::Update()
{
    for (int t = 0; t < SCRAPE_NUM_TYPES; t++) {
        for (int i = 0; i < lists[t].count; i++) {
            if (lists[t].items[i]->Update() == 1) {
                CScrape *s = lists[t].items[i];
                s->typeIndex = -1;
                lists[t].RemoveAt(i);
                free.Push(s);
                i--;
            }
        }
    }
}

// FUNCTION: 0x00044e10
// Takes a trail off the free list and appends it to its type's list.
CScrape *CScrapeMgr::Alloc(int type)
{
    if (free.IsEmpty())
        return NULL;
    CScrape *s = free.Pop();
    s->Reset(&g_scrapeTypes[type]);
    lists[type].Add(s);
    s->typeIndex = type;
    return s;
}

// FUNCTION: 0x00044e70
// Draws the live trails with the skids' render states, then swaps every trail's lists.
void CScrapeMgr::Render()
{
    g_scrapeTypes[0].texture = g_hudTextures->Find(g_scrapeTypes[0].texName);
    BeginSkids();
    for (int t = 0; t < SCRAPE_NUM_TYPES; t++) {
        int n = lists[t].count;
        if (n > 0) {
            CScrape **list = lists[t].items;
            DrawScrapes(list, &g_scrapeTypes[t], n);
            for (int i = 0; i < n; i++) {
                CScrape *s = *list++;
                s->buffer = 1 - s->buffer;
                s->drawList = &s->lists[s->buffer];
                s->list = &s->lists[1 - s->buffer];
            }
        }
    }
    EndScrapes();
}

// FUNCTION: 0x00044ef0
// Adds a point to this contact's trail, starting a new trail when there is none of this type, the
// last point is more than 1.5 frames old, or the trail is full. A full trail that is still being
// laid continues into the new one from its last point.
void CScrapeEmitter::AddPoint(CScrapeMgr *mgr, const CVec4 &pos, const CVec4 &normal, int type,
                              const CMatrix *mat)
{
    CONV_STACK(type);
    float now = g_worldTime;
    if (time == -1.0f || g_frameTime * 1.5f + time < now || scrape->typeIndex != type ||
        scrape->list->count == SCRAPE_MAX_POINTS) {
        CScrape *s = mgr->Alloc(type);
        if (s == NULL)
            return;
        if (scrape != NULL && g_frameTime * 1.5f + time >= now &&
            scrape->drawList->count == SCRAPE_MAX_POINTS) {
            const CScrapeList *last = scrape->drawList;
            s->list->Add(last->points[SCRAPE_MAX_POINTS - 1]);
            s->time = last->points[SCRAPE_MAX_POINTS - 1].side.w;
            s->flags |= SCRAPE_CONTINUED;
        }
        scrape = s;
    }
    time = now;
    scrape->AddPoint(pos, mat, normal);
}

// FUNCTION: 0x00044fe0
bool CScrape::Reset(const CScrapeType *t)
{
    type = t;
    lists[0].count = 0;
    time = -1.0f;
    buffer = 0;
    flags = 0;
    list = &lists[1];
    drawList = &lists[0];
    list->count = 0;
    variant = g_scrapeRandom.Int() & 3;
    return true;
}

// FUNCTION: 0x00045050
// Brings the list being filled up to date with the drawn one after a change (first and last
// point), and reports whether the trail has faded out.
int CScrape::Update()
{
    if (flags & (SCRAPE_CHANGED | SCRAPE_CONTINUED)) {
        list->count = drawList->count;
        list->points[list->count - 1] = drawList->points[list->count - 1];
        list->points[0] = drawList->points[0];
        flags &= ~(SCRAPE_CHANGED | SCRAPE_CONTINUED);
    }
    if (g_worldTime - time > type->fadeTime)
        return 1;
    return 0;
}

// FUNCTION: 0x000450e0  (NONMATCHING 17; esc666 49 -> 17, every stack slot now the game's: (1) the new point is ONE
// CSkidPoint local (pos 0x30, side 0x40: a struct local sits above the CVec4 locals and the call's result
// temporary; two CVec4 locals p/side sit below them); (2) `src` is one scratch CVec4 reused three times: the
// int copy of pos, the movaps copy handed to TransformPoint (`src.v = p.v`), then dir and the cross product
// (`src = Vec4Sub(..)`, `src = Vec4Cross(..)`). Named result local 55, reference-bound result 47, struct
// declared first 17 (same). Left: the first block's XMM homes (game now=XMM1, src.x held in XMM2 and stored
// AFTER p.y, y in XMM0; ours now=XMM0, x stored at once from XMM1): an inline (d, x, y, z) setter 17, x/y/z
// float locals 17, x local stored after y 27. Older: the game copies pos into a second local before lifting it and passes TransformPoint a fresh copy; local layout and scheduling differ; esc371: 81 -> 49: pos int-copied into `src`, p built x/y+0.0254/z from it (w never written: the game stores only x, y, z of its copy), TransformPoint given `CVec4(p.v)` (a movaps temp in src's dead slot; a named `CVec4 t = p` is a 4-int union copy: 89), `side.w = now` before the transform (frame 0x38 -> the game's 0x48); left: slot order (game src/temp 0x10, result 0x20, p 0x30, side 0x40; ours p 0x10, side 0x20) and now in XMM0 not XMM1; p declared before src: no change)
// f7a: the game holds x in XMM2 from its load (right after src.x's int store) to its store after p.y's, as a value
// with two uses would be (f4); tried: stores y,x,z (27) / y,z,x (28), locals x,y,z stored y,x,z (27), `y += K`
// local (27), now read after the y store (19), `src.x + 0.0f` / `* 1.0f` on x or x and z (folded: 17).
// Appends a point 2.54 cm above the contact (moved into world space by mat), or moves the last
// point instead while the trail keeps going straight. The side vector is dir x normal; its w is
// the time.
bool CScrape::AddPoint(const CVec4 &pos, const CMatrix *mat, const CVec4 &normal)
{
    float now = g_worldTime;
    flags |= SCRAPE_CHANGED;
    CVec4 src = pos;
    CSkidPoint np;                      // PORT: np.pos.w is never written (the game's lifted copy leaves w unset too)
    CVec4 &p = np.pos;
    p.x = src.x;
    p.y = src.y + 0.0254f;
    p.z = src.z;
    CVec4 &side = np.side;
    side.w = now;
    if (mat != NULL) {
        src.v = p.v;
        CopyXYZ(p, TransformPoint(*mat, src));
    }
    CScrapeList *l = list;
    int n = l->count;
    if (n != 0) {
        src = Vec4Sub(p, l->points[n - 1].pos);
        CVec4 &dir = src;
        if (LengthSq(dir) < 2.3283064e-10f)
            return false;
        dir.Normalise();
        src = Vec4Cross(dir, normal);
        CopyXYZ(side, src);
        if (n == 1 && !(flags & SCRAPE_CONTINUED)) {
            list->points[0].side = side;
        } else if (l->points[n - 1].side.Dot(side) > 0.99999f) {
            l->points[n - 1].pos = p;
            l->points[n - 1].side = side;
            time = now;
            return true;
        }
    }
    l = list;
    l->points[l->count].pos = p;
    l->points[l->count].side = side;
    l->count++;
    list->points[0].pos.w = (float)list->count;
    time = now;
    return true;
}

// FUNCTION: 0x00045310
// Back to normal alpha blending, alpha kill off.
void EndScrapes()
{
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
}

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50 (cdecl, outside LTCG)

// One vertex of the scrape strip (0x18 bytes) and the buffer 0x00754820 the strip is built in.
struct SScrapeVertex
{
    float        x, y, z;
    unsigned int colour;
    float        u, v;
};
extern SScrapeVertex g_scrapeVerts[];       // 0x00754820

// Start of the texture strip per trail variant (.rdata 0x00387E94, shared literal pool).
static const float s_scrapeV[4] = { 0.0f, 0.25f, 0.5f, 0.75f };

// ARGB from four float components: each is passed by value (the game spills them to stack slots and
// converts with cvttss2si [mem]); alpha is not masked.
static __forceinline unsigned int PackScrapeColour(float a, float r, float g, float b)
{
    unsigned int c = FloatToInt(a);
    c = (c << 8) | (FloatToInt(r) & 0xff);
    c = (c << 8) | (FloatToInt(g) & 0xff);
    c = (c << 8) | (FloatToInt(b) & 0xff);
    return c;
}

#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)   // MVP and final links (esc65) (mvp_loop57: without it the skid/scrape trails are never drawn, a trap; no fault in r4/r5 after the CScrapeType alignment fix)
// esc44_parked cause (not yet fixed): the constant 1 of the inlined RwXbSetRenderState dirty stores in the switch
// shares one constant web with the loop's `j & 1`; ours keeps it in EDI (live into the loop), so count takes ECX.
// The game keeps 1 in ECX for the switch only (`and eax,1` immediate in the loop), count in EDX. Probe: with the
// loop's mask read from a volatile, the guard became `mov al,[g]; mov ecx,1; test cl,al` as in the game and
// Render 0x44E70 MATCHED (sparks 9/11). `(unsigned)j % 2` folds back into the same web. Driver for the real body:
// research/parked/p350_sparks.drv.cpp, with RwXbDrawWithState in a .nogl.cpp stand-in.
// DISABLED-FUNCTION: 0x000453f0 (p534 re-check with the real body enabled in the harness: 164 differing lines in DrawScrapes (count in ECX, the constant 1 in EDI so the loop mask is `and eax,edi`, type/list homes rotated, vertex pointer kept in EDX not ECX), and 0x44E70 Render and 0x450E0 AddPoint differ too; not pursued further) (enabling it costs the CScrapeMgr::Render 0x44E70 MATCH; p350 driver kept at research/parked/p350_sparks.drv.cpp) (NONMATCHING body is the same code instruction for instruction (render-state switch, strip build, colour packing with FloatToInt, draw call) but register allocation differs: the game has count in EDX with the constant 1 in ECX and 0 in EDI (guard test `mov al,[g]; mov ecx,1; test cl,al`), ours has count in ECX, 1 in EDI, 0 in EBX, so the Render call site (0x44E70) now reads `mov ecx,edi` where the game has `mov edx,edi`; type is reloaded from [ebp+0xc] each iteration in the game, kept in ESI here; tried: CONV_STACK on list/type, int total = count copy, FloatToInt pack helper, RwV3d copies, vector splat forms)
// Draws one type's trails as triangle strips of left/right vertex pairs, one strip per trail: the colour and
// width fade with the point's age, the sideways offset is lifted 2.54 cm. count in EDX, list and type pushed.
void DrawScrapes(CScrape **list, const CScrapeType *type, int count)
{
    CONV_STACK(list);
    CONV_STACK(type);
    static CVec4 s_unused;          // guard 0x00754B20; never read
    float now = g_worldTime;
    g_2dBoundTexture = type->texture;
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
    for (int i = 0; i < count; i++, list++) {
        CScrape *s = *list;
        int n = s->drawList->count;
        float vOffset = s_scrapeV[s->variant];
        if (n < 2)
            continue;
        SScrapeVertex *vtx = g_scrapeVerts;
        for (int j = 0; j < n; j++) {
            CSkidPoint *p = &s->drawList->points[j];
            float t = (now - p->side.w) / type->fadeTime;
            if (t > 1.0f)
                t = 1.0f;
            CVec4 col;
            col.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(((const CVec4 *)type->endColour)->v, ((const CVec4 *)type->colour)->v),
                                          _mm_set1_ps(t)),
                               ((const CVec4 *)type->colour)->v);
            CVec4 c255 = col * 255.0f;
            float halfWidth = ((type->endWidth - type->width) * t + type->width) * 0.5f;
            CVec4 offset = p->side * halfWidth;
            offset = offset * vOffset;
            offset.y = offset.y + 0.0254f;
            CVec4 left;
            left.v = _mm_sub_ps(p->pos.v, offset.v);
            *(RwV3d *)&vtx->x = *(const RwV3d *)&left;
            vtx->u = (float)(j & 1);
            vtx->v = 0.0f;
            vtx->colour = PackScrapeColour(c255.w, c255.x, c255.y, c255.z);
            CVec4 right;
            right.v = _mm_add_ps(p->pos.v, offset.v);
            *(RwV3d *)&vtx[1].x = *(const RwV3d *)&right;
            vtx[1].u = (float)(j & 1);
            vtx[1].v = s_scrapeV[s->variant];
            vtx[1].colour = PackScrapeColour(c255.w, c255.x, c255.y, c255.z);
            vtx += 2;
        }
        RwXbDrawWithState(6, n * 2, (int)g_scrapeVerts, sizeof(SScrapeVertex));
    }
}
#endif
