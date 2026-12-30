// Scrape trails: the light grey marks that the body of a car or a loose part leaves where it slides over the ground
// (texture "fxscrape"; src/render/scrapes.cpp). Only surfaces within 30 degrees of level get them, so walls do not. The same design as
// the skid marks (render/skids.h), cut down to one type and 32 trails: each trail owns two 16-point lists, adds
// points to one and draws the other, and they swap each time the marks are drawn.
//
// The manager lives inside the effects object at +0x5B9B0 (built by 0x17E8A0, initialised by 0x17EE00, updated by 0x17F290, drawn by
// 0x17F770, only while the view's player is crashing). FxRacerEffects 0x185360, FxSlidingCar 0x186030 and FxScrapeSparks 0x1868A0
// (fx/effectsmanager.cpp) add the points.
#ifndef RENDER_SCRAPES_H
#define RENDER_SCRAPES_H

#include "world/entitymgr.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "core/random.h"
#include "render/skids.h"               // CSkidPoint, BeginSkids
#include "track/texdict.h"

enum
{
    SCRAPE_MAX_POINTS = 16,
    SCRAPE_MAX_TRAILS = 32,
    SCRAPE_NUM_TYPES  = 1,
};

// The one scrape type (0x0054F1A0, 0x40 bytes), filled in by the manager's constructor.
// The 16-byte alignment must stand on the type: on the variable alone it gets lost, and DrawScrapes needs it.
struct __declspec(align(16)) CScrapeType
{
    CVec4     colour;                   // +0x00 RGBA (0-1; x = red .. w = alpha) when new
    CVec4     endColour;                // +0x10 RGBA when faded
    char      texName[12];              // +0x20 "fxscrape"
    CGtTexture *texture;                  // +0x2C looked up every frame by Render
    int       blend;                    // +0x30 EMarkBlend (render/skids.h)
    float     width;                    // +0x34
    float     endWidth;                 // +0x38
    float     fadeTime;                 // +0x3C seconds from the last point until the trail is freed
};

extern CScrapeType g_scrapeTypes[SCRAPE_NUM_TYPES];     // 0x0054F1A0 (16-aligned: DrawScrapes uses movaps)
extern CRandom     g_scrapeRandom;                      // 0x00460768

// One list of points (0x210 bytes). The first point's pos.w holds the point count as a float;
// DrawScrapes does not read it.
struct __declspec(align(16)) CScrapeList
{
    int        count;                   // +0x000
    CSkidPoint points[SCRAPE_MAX_POINTS];   // +0x010

    void Add(const CSkidPoint &p)
    {
        points[count].pos = p.pos;
        points[count].side = p.side;
        count++;
    }
};

enum
{
    SCRAPE_CHANGED   = 0x01,            // a point was added or moved this frame
    SCRAPE_CONTINUED = 0x02,            // the first point was copied from a full trail
};

// One trail (0x450 bytes).
struct __declspec(align(16)) CScrape
{
    int                variant;         // +0x000 random 0-3: quarters of the texture and of the width it gets (0: not seen)
    float              time;            // +0x004 time of the last point (-1 when new)
    int                typeIndex;       // +0x008 (-1 when free)
    const CScrapeType *type;            // +0x00C
    short              flags;           // +0x010 SCRAPE_*
    short              buffer;          // +0x012 which list is drawn
    CScrapeList        lists[2];        // +0x020
    CScrapeList       *drawList;        // +0x440 lists[buffer]
    CScrapeList       *list;            // +0x444 lists[1 - buffer]: points are added here

    bool Reset(const CScrapeType *t);                                       // 0x44FE0 (this EAX, t ECX)
    int  Update();                                                          // 0x45050 (this EAX)
    bool AddPoint(const CVec4 &pos, const CMatrix *mat, const CVec4 &normal);   // 0x450E0
};

// The trails of one type that are on the track now, still growing or already fading (0x88 bytes).
struct CScrapeTrailList
{
    CScrape *items[SCRAPE_MAX_TRAILS];  // +0x00
    int      count;                     // +0x80
    int      max;                       // +0x84

    void Add(CScrape *s) { items[count] = s; count++; }
    // Removes entry i, moving the last entry into its place.
    void RemoveAt(int i)
    {
        if (i == count - 1) {
            items[i] = 0;
        } else {
            items[i] = items[count - 1];
            items[count - 1] = 0;
        }
        count--;
    }
};

// A stack of free trails.
struct CScrapeStack
{
    CScrape **items;
    int       count;
    int       max;

    void     Init(CScrape **storage, int size) { max = size; items = storage; }
    bool     IsEmpty() const { return count == 0; }
    void     Push(CScrape *s) { items[count] = s; count++; }
    CScrape *Pop() { count--; return items[count]; }
};

struct CScrapeEmitter;

// All scrapes that car bodies and loose parts leave on the ground: part of the effects manager, like the skid marks of the tyres (render/skids.h).
struct CScrapeMgr
{
    CScrape          trails[SCRAPE_MAX_TRAILS];         // +0x0000
    CScrapeStack     free;                              // +0x8A00
    CScrape         *freeItems[SCRAPE_MAX_TRAILS];      // +0x8A0C
    CScrapeTrailList lists[SCRAPE_NUM_TYPES];           // +0x8A8C
    int              m_prepareStage;                            // +0x8B14 (-1 until Init)

    CScrapeMgr();                       // 0x44BF0 (this in EAX)
    bool     Init();                    // 0x44CF0 (this in EDX)
    void     Update();                  // 0x44D70 (this in EBX)
    CScrape *Alloc(int type);           // 0x44E10 (this in ESI, type in EBX)
    void     Render();                  // 0x44E70 (this in EBX)
    // 0x44EF0: this in EDX, emitter in EDI, the rest on the stack (ret 0x10). Must stay a member of the
    // manager, not of the emitter, for 0x186030.
    void     AddPoint(CScrapeEmitter *emitter, const CVec4 &pos, const CVec4 &normal, int type, const CMatrix *mat);
};

// What a car (CCarFields::m_scrapeEmitter) or a loose part (m_trailScrape, vehicle/looseobjects.h) remembers of the mark it is laying.
struct CScrapeEmitter
{
    char     _pad00[0x10];              // +0x00 a car's: the last place it scraped (a CVec4), kept by fx/effectsmanager.cpp
    CScrape *scrape;                    // +0x10 the trail being laid
    float    time;                      // +0x14 when the last point was added (-1: none)
};

void EndScrapes();                                                          // 0x45310
void DrawScrapes(CScrape **list, const CScrapeType *type, int count);       // 0x453F0 (count in EDX)

#endif
