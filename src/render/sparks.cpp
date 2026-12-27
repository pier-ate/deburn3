// sparks (config/tu_split.csv tu 83, 0x44BF0-0x458C0, .CRT$XCU segment 77).
// Scrape trails (include/render/sparks.h): allocation, point laying, expiry and drawing. A copy of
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
#include "render/sparks.h"
#include "core/conv.h"
#include "cg1/twod.h"
#include "core/ftoi.h"

#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (declared in hud/hudwidget.h)

CScrapeType g_scrapeTypes[SCRAPE_NUM_TYPES];   // 16-aligned through the type (render/sparks.h, mvp_loop57)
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
// f37c 17 -> MATCH: the contact is copied into its own local that never escapes (`CVec4 lifted = pos;`), lifted in
// place (`lifted.y += 0.0254f;`) and its x, y, z copied into the new point with CopyXYZ. The in-place add gives the
// lifted y two uses (the store back and p.y), so it is computed as its own statement before the x copy: now lands in
// XMM1, x is held in XMM2 and stored after p.y. VC then drops the store back (the local is never read again and its
// address never leaves the function) and gives the dead local the scratch vector's slot. The same statements on the
// address-taken scratch `src` keep the store (11); `p.y = src.y + 0.0254f` in any spelling is forwarded into the
// p.y store and x is stored at once (17).
// Superseded notes (esc666 49 -> 17, every stack slot now the game's: (1) the new point is ONE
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
    CSkidPoint np;                      // PORT: np.pos.w is never written (the game's lifted copy leaves w unset too)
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

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50 (cdecl, outside LTCG)

// One vertex of the scrape strip (0x18 bytes) and the buffer 0x00754820 the strip is built in.
struct SScrapeVertex
{
    float        x, y, z;
    unsigned int colour;
    float        u, v;
};

// Start of the texture strip per trail variant (.rdata 0x00387E94) and the end of the last one (q37x: the game's table has the 1.0 too).
static const float s_scrapeV[5] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };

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

// HAND-ASM: the same a + (b - a) * t as core/vec4.h's Lerp with the reference parameters named in the asm (as
// math_001's and game_010's LerpDirect): DrawScrapes reads `a` (type->colour, offset 0) from type's own parameter
// slot ([ebp+0xc]) and spills only b's address (esc380 census: a=PARAM b=SLOT at 0x4567C).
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

// Built in every link since 2026-11-21 (was `#if B3_MVP || B3_FINAL_DRAFTS`, esc65; mvp_loop57: without it the
// skid/scrape trails are never drawn): at score 2 the real body gives CScrapeMgr::Render 0x44E70 its whole-program
// MATCH (test link 3,446 -> 3,449, 0 lost).
// f22a: 300 -> 2 with the body enabled in the harness (guard off, the driver's stand-in off: sparks 9/11, Render
// 0x44E70 MATCH with the real body, count=EDX as the game). Causes, in order: (1) the colour lerp is the inline-asm
// Lerp in its direct form (LerpDirect above; esc380 census a=PARAM b=SLOT): its ESI/EDI use is what keeps the
// constant 1 out of EDI (the esc44_parked "constant web" symptom), keeps `type` in its parameter slot (no
// CONV_STACK needed) and gives the game's frame (0xb4): 300 -> 111; (2) CScrapeType's colours are CVec4 members
// (a cast of float[4] spills a's address) and the width is LerpF: 99; no CONV_STACK(type): 53; (3) the offset is one
// expression `p->side * halfWidth * vOffset`: 40; (4) `float u` computed first, then v stored before u: 28; (5) the
// vertices are indexed, `&g_scrapeVerts[j * 2]` declared after p, not a walking pointer: 2.
// Left (2 regalloc rows): the point's address is [offset + list] in the game (`subss xmm2,[eax+edx+0x2c]`,
// `lea ebx,[eax+edx+0x10]`: base = the strength-reduced j * 0x20, index = drawList), ours [list + offset]; no
// change with a list local, `points + j`, `&j[points]`, a reference, an age local; reading side.w without p: 15.
// FUNCTION: 0x000453f0 (MATCH m4v 2 -> 0: the count tested in front of the loop. History: 2; m2b unchanged, 10 forms of ternary addresses and byte offsets; f22a score 2 when enabled, see above; older notes: p534 re-check with the real body enabled in the harness: 164 differing lines in DrawScrapes (count in ECX, the constant 1 in EDI so the loop mask is `and eax,edi`, type/list homes rotated, vertex pointer kept in EDX not ECX), and 0x44E70 Render and 0x450E0 AddPoint differ too; not pursued further) (enabling it costs the CScrapeMgr::Render 0x44E70 MATCH; p350 driver kept at research/parked/p350_sparks.drv.cpp) (NONMATCHING body is the same code instruction for instruction (render-state switch, strip build, colour packing with FloatToInt, draw call) but register allocation differs: the game has count in EDX with the constant 1 in ECX and 0 in EDI (guard test `mov al,[g]; mov ecx,1; test cl,al`), ours has count in ECX, 1 in EDI, 0 in EBX, so the Render call site (0x44E70) now reads `mov ecx,edi` where the game has `mov edx,edi`; type is reloaded from [ebp+0xc] each iteration in the game, kept in ESI here; tried: CONV_STACK on list/type, int total = count copy, FloatToInt pack helper, RwV3d copies, vector splat forms)
// l1t (2, unchanged; 20 more forms): the index through `const int &` 2, a ternary with equal arms on s or vtx 2 (on the list,
// t, type or n 19-111), the address as integer or byte-offset sums in either order 2, a byte offset stepped in the loop 95.
// f37c (2, unchanged; 37 more forms): the two SIB rows keep ours' [list + offset] with the point as CVec4 pairs
// (`&points[0].pos + j * 2`, a shared `k = j * 2`), `p = points; p += j`, a pointer to side with pos at [-1], an
// inlined CScrapeList member accessor (pointer or reference result), the list / the points / j held in a one-element
// array (the form that blocks forwarding in 0x3A840), `if (n >= 2) { .. }` instead of continue, the clamp as ?:, a
// bool for n < 2, a list local for the count. Worse: side.w read before p is declared 34, vtx declared before p 21,
// vOffset after the n test 18, a walking `it` copy of list 52, list[i] 109, a do-while j loop 232, unsigned j 173,
// `v[j * 2 + 1]` indexing 150, a list local used for both the read and p 112.
// Draws one type's trails as triangle strips of left/right vertex pairs, one strip per trail: the colour and
// width fade with the point's age, the sideways offset is lifted 2.54 cm. count in EDX, list and type pushed.
void DrawScrapes(CScrape **list, const CScrapeType *type, int count)
{
    static CVec4 s_unused;          // guard 0x00754B20; never read
    static SScrapeVertex g_scrapeVerts[32];     // 0x00754820 (q34x: static of this function, as its block in .bss says)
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
    if (count > 0)      // m4v: gives the inner loop the game's base / index order; the for tests the same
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
// The game has this table of the sparks' effects between the data of skids.cpp and hud_008.cpp, not in physics/corona.cpp (q31x), which reads it.
struct SFxSparkDef { const char *name; int m_04, m_08; float m[17]; };       // physics/corona.h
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
