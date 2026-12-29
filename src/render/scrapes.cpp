// Scrape trails (include/render/scrapes.h): allocation, point laying, expiry and drawing. A copy of
// the skid-mark code (src/render/skids.cpp) for one type of 32 trails.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krScrapeLift = 0.0254f;                                     // the strip lies this far above the road

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include <xtl.h>
#include <d3dx8math.h>
#include <string.h>
#include "rw/rwcore.h"
#include "render/scrapes.h"
#include "render/skids.h"               // MARKBLEND_
#include "render/sparkpool.h"           // SFxSparkDef
#include "core/conv.h"
#include "cg1/twod.h"
#include "core/ftoi.h"

#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (declared in hud/hudwidget.h)

CScrapeType g_scrapeTypes[SCRAPE_NUM_TYPES];   // 16-aligned through the type (render/scrapes.h)
CRandom     g_scrapeRandom;

// FUNCTION: 0x00044bf0 ??0CScrapeMgr@@
// Sets up the scrape type (light grey, fading out over 15 s while narrowing from 1.75 to 1.5) and
// the free list, and seeds the trails' random generator.
CScrapeMgr::CScrapeMgr()
{
    CScrapeType &t = g_scrapeTypes[0];
    t.colour.x = 0.78f;
    t.colour.y = 0.78f;
    t.colour.z = 0.78f;
    t.colour.w = 0.86f;
    t.endColour.x = 0.78f;
    t.endColour.y = 0.78f;
    t.endColour.z = 0.78f;
    t.endColour.w = 0.625f;
    strcpy(t.texName, "fxscrape");
    t.texture = NULL;
    t.blend = MARKBLEND_ALPHA;
    t.width = 1.75f;
    t.endWidth = 1.5f;
    t.fadeTime = 15.0f;
    free.Init(freeItems, SCRAPE_MAX_TRAILS);
    m_prepareStage = -1;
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
    if (m_prepareStage == -1)
        m_prepareStage = 0;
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
void CScrapeMgr::AddPoint(CScrapeEmitter *emitter, const CVec4 &pos, const CVec4 &normal, int type,
                          const CMatrix *mat)
{
    CONV_STACK(type);
    float now = g_worldTime;
    if (emitter->time == -1.0f || g_frameTime * 1.5f + emitter->time < now || emitter->scrape->typeIndex != type ||
        emitter->scrape->list->count == SCRAPE_MAX_POINTS) {
        CScrape *s = Alloc(type);
        if (s == NULL)
            return;
        if (emitter->scrape != NULL && g_frameTime * 1.5f + emitter->time >= now &&
            emitter->scrape->drawList->count == SCRAPE_MAX_POINTS) {
            const CScrapeList *last = emitter->scrape->drawList;
            s->list->Add(last->points[SCRAPE_MAX_POINTS - 1]);
            s->time = last->points[SCRAPE_MAX_POINTS - 1].side.w;
            s->flags |= SCRAPE_CONTINUED;
        }
        emitter->scrape = s;
    }
    emitter->time = now;
    emitter->scrape->AddPoint(pos, mat, normal);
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

// FUNCTION: 0x000450e0
// Appends a point 2.54 cm above the contact (moved into world space by mat), or moves the last
// point instead while the trail keeps going straight. The side vector is dir x normal; its w is
// the time. `lifted` must stay a local of its own, and `src` one local for three uses.
bool CScrape::AddPoint(const CVec4 &pos, const CMatrix *mat, const CVec4 &normal)
{
    float now = g_worldTime;
    flags |= SCRAPE_CHANGED;
    CSkidPoint np;                      // PORT: np.pos.w is never written (nor in the game)
    CVec4 &p = np.pos;
    CVec4 lifted = pos;
    lifted.y += krScrapeLift;
    CopyXYZ(p, lifted);
    CVec4 src;                          // scratch: the transform's source, then dir and the cross product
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

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50

// One vertex of the scrape strip (0x18 bytes) and the buffer 0x00754820 the strip is built in.
struct SScrapeVertex
{
    float        x, y, z;
    unsigned int colour;
    float        u, v;
};

// The far edge of the texture per trail variant (0x00387E94); DrawScrapes multiplies the width by it too, so that a trail of
// variant 0 has none (nothing reads the 1.0).
static const float s_scrapeV[5] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };

// ARGB from four float components, which must be passed by value; alpha is not masked.
static __forceinline unsigned int PackScrapeColour(float alpha, float red, float green, float blue)
{
    unsigned int packed = FloatToInt(alpha);
    packed = (packed << 8) | (FloatToInt(red) & 0xff);
    packed = (packed << 8) | (FloatToInt(green) & 0xff);
    packed = (packed << 8) | (FloatToInt(blue) & 0xff);
    return packed;
}

// HAND-ASM: the same a + (b - a) * t as core/vec4.h's Lerp, with the reference parameters named in the asm (as in the
// LerpDirect of math/intersection and hud/stylisedtext2d). DrawScrapes needs this form.
static __forceinline CVec4 LerpDirect(const CVec4 &a, const CVec4 &b, float t)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm
    {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    return Lerp(a, b, t);
#endif
}

// FUNCTION: 0x000453f0
// Draws one type's trails as triangle strips of left/right vertex pairs, one strip per trail: the colour and
// width fade with the point's age. The 2.54 cm of `offset.y` are added on one side and taken off on the other.
void DrawScrapes(CScrape **list, const CScrapeType *type, int count)
{
    static CVec4 s_unused;          // never read; the game has it too (its guard is at 0x00754B20)
    static SScrapeVertex g_scrapeVerts[32];     // 0x00754820
    float now = g_worldTime;
    g_2dBoundTexture = type->texture;
    switch (type->blend) {
    case MARKBLEND_ALPHA:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    case MARKBLEND_ADD:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        break;
    case MARKBLEND_SUBTRACT:
        RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        RwXbSetRenderState(D3DRS_BLENDOP, D3DBLENDOP_REVSUBTRACT);
        break;
    }
    if (count > 0)      // ONLY-MATCHING: the for tests the same
    for (int i = 0; i < count; i++, list++) {
        CScrape *s = *list;
        int n = s->drawList->count;
        float vOffset = s_scrapeV[s->variant];
        if (n < 2)
            continue;
        for (int j = 0; j < n; j++) {
            CSkidPoint *p = &s->drawList->points[j];
            SScrapeVertex *vtx = &g_scrapeVerts[j * 2];
            float t = (now - p->side.w) / type->fadeTime;
            if (t > 1.0f)
                t = 1.0f;
            CVec4 col = LerpDirect(type->colour, type->endColour, t);
            CVec4 c255 = col * 255.0f;
            float halfWidth = LerpF(type->width, type->endWidth, t) * 0.5f;
            CVec4 offset = p->side * halfWidth * vOffset;
            offset.y = offset.y + krScrapeLift;
            CVec4 left;
            left.v = _mm_sub_ps(p->pos.v, offset.v);
            *(RwV3d *)&vtx->x = *(const RwV3d *)&left;
            float u = (float)(j & 1);
            vtx->v = 0.0f;
            vtx->u = u;
            vtx->colour = PackScrapeColour(c255.w, c255.x, c255.y, c255.z);
            CVec4 right;
            right.v = _mm_add_ps(p->pos.v, offset.v);
            *(RwV3d *)&vtx[1].x = *(const RwV3d *)&right;
            vtx[1].u = u;
            vtx[1].v = s_scrapeV[s->variant];
            vtx[1].colour = PackScrapeColour(c255.w, c255.x, c255.y, c255.z);
        }
        RwXbDrawWithState(6, n * 2, (int)g_scrapeVerts, sizeof(SScrapeVertex));
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// The kinds of sparks. fx/effectsmanager.cpp reads this table, but the game has it here.
SFxSparkDef g_fxSparkDefs[4] = {                         // 0x003EADE8
    { "fxpopcornspark", 900, 1, 3.0f, 0.012f, 1.9f, 0.8f, 0.4f, 1.0f, 0.7f, 0.2f, 0.05f, 0.5f, 1.0f, 1.0f, 1.0f,
      0.01f, 150.0f, -14.700001f, 0.25f },
    { "fxpopcorndebris", 900, 0, 4.0f, 0.011f, 0.07f, 0.06f, 0.02f, 1.0f, 0.07f, 0.06f, 0.02f, 0.5f, 1.0f, 1.0f, 1.0f,
      0.01f, 150.0f, -14.700001f, 0.2f },
    { "fxpopcorndebris", 300, 0, 4.0f, 0.0055f, 0.87f, 0.86f, 0.82f, 0.65f, 0.87f, 0.86f, 0.82f, 0.25f, 1.0f, 1.0f,
      1.0f, 0.01f, 150.0f, -24.5f, 0.5f },
    { "fxpopcorndebris", 900, 0, 4.0f, 0.014f, 0.13725491f, 0.13725491f, 0.13725491f, 0.8f, 0.13725491f, 0.13725491f,
      0.13725491f, 0.5f, 1.0f, 1.0f, 1.0f, 0.01f, 150.0f, -24.5f, 0.2f },
};
// ==== end of data ====
