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

extern CTexDict *g_hudTextures;         // 0x004D1FE0 (declared in hud/hudwidget.h)

CScrapeType g_scrapeTypes[SCRAPE_NUM_TYPES];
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

// FUNCTION: 0x00044fe0  (NONMATCHING: the RNG step now matches (canonical CRandom::Int); this build still keeps 0 in EDX for the zero stores and moves the time store later, the game stores immediates; tried: lists[1].count, lists+1 pointers, a random local, one int store for flags/buffer)
bool CScrape::Reset(const CScrapeType *t)
{
    type = t;
    lists[0].count = 0;
    time = -1.0f;
    buffer = 0;
    flags = 0;
    drawList = &lists[0];
    list = &lists[1];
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

// FUNCTION: 0x000450e0  (NONMATCHING: the game copies pos into a second local before lifting it and passes TransformPoint a fresh copy; local layout and scheduling differ)
// Appends a point 2.54 cm above the contact (moved into world space by mat), or moves the last
// point instead while the trail keeps going straight. The side vector is dir x normal; its w is
// the time.
bool CScrape::AddPoint(const CVec4 &pos, const CMatrix *mat, const CVec4 &normal)
{
    float now = g_worldTime;
    flags |= SCRAPE_CHANGED;
    CVec4 p = pos;
    p.y = p.y + 0.0254f;
    if (mat != NULL)
        CopyXYZ(p, TransformPoint(*mat, p));
    CVec4 side;
    side.w = now;
    CScrapeList *l = list;
    int n = l->count;
    if (n != 0) {
        CVec4 dir = Vec4Sub(p, l->points[n - 1].pos);
        if (LengthSq(dir) < 2.3283064e-10f)
            return false;
        dir.Normalise();
        CopyXYZ(side, Vec4Cross(dir, normal));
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
