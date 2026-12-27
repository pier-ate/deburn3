// The light streaks behind a car's lamps (CStreak) and the trails that particles leave behind (CTrail); src/render/streaks.cpp
// and lensflare.cpp.
#ifndef RENDER_TRAILS_H
#define RENDER_TRAILS_H

#include "rw/rwcore.h"
#include "core/vec4.h"

enum ETrailBlend
{
    TRAILBLEND_ALPHA    = 0,            // src alpha, inverse src alpha
    TRAILBLEND_SUBTRACT = 1,            // src alpha, one, reverse subtract
    TRAILBLEND_ADD      = 2,            // src alpha, one
};

// One ribbon segment (0x30 bytes).
struct CStreakSegment
{
    float pos[3];                       // +0x00
    float time;                         // +0x0C
    float colour[3];                    // +0x10
    float alpha;                        // +0x1C
    float outer;                        // +0x20 inner + width/2
    float inner;                        // +0x24 width/2
    float u;                            // +0x28
    float v;                            // +0x2C
};

// A ring of segments.
struct CStreakList
{
    CStreakSegment *segs;               // +0x00
    int             count;              // +0x04
    int             next;               // +0x08 written backwards
    char            _padC[0x14 - 0xC];
    float           interval;           // +0x14 minimum time between segments
    float           lastTime;           // +0x18
};

// A streak's style (CStreak+0x3C).
struct CStreakStyle
{
    char  _pad00[0x50];
    float scaleA;                       // +0x50 colour scale of the first pair
    float scaleB;                       // +0x54 colour scale of the second
    float dirY;                         // +0x58 vertical squash of the direction
    bool  bright;                       // +0x5C clamps the colours at 1.99 instead of 1
    bool  f5D;                          // +0x5D drawn in the first pass too (CoronaFxDraw 0x17F7E0)
};

// A streak type (g_streakDefs, 0x004182A0, stride 0x80; read by CStreak::Init 0x35740).
struct CStreakDef
{
    const char   *name;                 // +0x00 the texture
    unsigned char spins;             // +0x04 (selects the mode in CStreak::Init)
    int           mode;                 // +0x08 0..3
    int           blend;                // +0x0C
    float         life;                  // +0x10
    float         peakFrac;                  // +0x14
    unsigned char colour[3][4];         // +0x18 three RGBA byte colours
    unsigned char brighter;                  // +0x24 (0 = quarter brightness, else half)
    float         startSize, peakSize, endSize, nearFadeStart, farLimit, nearFadeRange, farFadeRange;
    float         accelY, f48;
    float         cornerNormalZ;                  // +0x4C
    float         litColourScale, unlitColourScale;
    float         dirY;                  // +0x58
    unsigned char bright, f5D;             // +0x5C
    int           count0;               // +0x60 segments of the first ring
    int           count1;               // +0x64 segments of the second ring
    int           f68;
    float         maxPixelSize, minHalf, f74;        // +0x6C, +0x70, +0x74
    float         f78, f7C;             // +0x78
};
typedef char CheckSize_CStreakDef[sizeof(CStreakDef) == 0x80 ? 1 : -1];
extern CStreakDef g_streakDefs[];       // 0x004182A0

// A light streak (car light trails): two segment rings, the texture and blend mode, and the
// colours derived from its type. 0x34130 draws it (in EDI); 0x35A80 sets it up per frame.
struct CStreak
{
    CStreakList lists[2];               // +0x00, +0x1C
    void       *texture;                // +0x38 (D3D texture bound to stage 0)
    char        _pad3C[0xBC - 0x3C];
    float       time;                   // +0xBC
    char        _padC0[0xF8 - 0xC0];
    int         blend;                  // +0xF8 ETrailBlend

    bool AddSegment(const CVec4 &pos, const CVec4 &colour, float time, float inner, float width,
                    float u, float v, float alpha, bool force, bool second);    // 0x35C00

    // Fields inside _pad3C, for Update (0x35A80).
    CStreakStyle *&Style() { return *(CStreakStyle **)_pad3C; }                       // +0x3C
    CVec4 &ColourA() { return *(CVec4 *)(_pad3C + (0x70 - 0x3C)); }                   // +0x70
    CVec4 &ColourB() { return *(CVec4 *)(_pad3C + (0x80 - 0x3C)); }                   // +0x80
    float *Dir() { return (float *)(_pad3C + (0x90 - 0x3C)); }                        // +0x90
    void DrawList(CStreakList *list);                       // 0x34130 (this in EDI, list pushed, ret 4)
    void Init(int type);                                    // 0x35740 (this in ESI, type in EAX)
    void Update(const CVec4 &colour, const CVec4 &dir);     // 0x35A80 (this on the stack, colour=ECX, dir=EDX, ret 4)
};

// One point of a ribbon: position and velocity.
struct CTrailPoint
{
    CVec4 pos;                          // +0x00
    CVec4 vel;                          // +0x10
};

// Points are stored in groups of four with their birth times first (0x90 bytes).
struct CTrailGroup
{
    float       time[4];                // +0x00 (-9999 = unused)
    CTrailPoint points[4];              // +0x10
};

// A ring of points carved out of the shared trail memory.
struct CTrailRing
{
    CTrailGroup *groups;                // +0x00
    int          count;                 // +0x04 points (multiple of 4)
    int          next;                  // +0x08 next point to write
    float        life;                  // +0x0C point lifetime (from CTrailDef; also its share of the pool)
    float        lastTime;              // +0x10
};

// Tuning for one trail type (g_trailDefs, 0x00418EA0, stride 0x7C).
struct CTrailDef
{
    float colour[4][4];                 // +0x00
    float life[4];                      // +0x40 lifetime of each ring
    float gravity;                      // +0x50
    float drag;                         // +0x54
    float width;                        // +0x58 half the ribbon's width (DrawTrailRing)
    float length;                       // +0x5C seconds of the view's history that the ribbon covers
    int   points;                       // +0x60 points for the normal pool
    int   pointsBig;                    // +0x64 for the big pool (scaled by 2/3)
    const char *texture;                // +0x68 "fxspark"
    float f6C, f70;                     // +0x6C (0; floats: the start-up code 0x261360 stores them from the register of its 0.0f, q25x)
    float f74, f78;                     // +0x74 (1, 0.875)
};
typedef char CheckSize_CTrailDef[sizeof(CTrailDef) == 0x7C ? 1 : -1];

// Four rings sharing one point budget; `current` rotates through them.
struct CTrailPool
{
    CTrailRing ring[4];                 // +0x00
    int        current;                 // +0x50

    void Init(bool big, const CTrailDef *def);      // 0x36250 (this on the stack, big in AL, def in ECX, ret 4)
    void Clear();                                   // 0x363C0 (this on the stack, ret 4)
};

// One particle-trail emitter (owner+0x39DD0, set up by 0x17ED35).
struct __declspec(align(16)) CTrail
{
    CVec4            colour[4];         // +0x00 def colours * 128
    CTrailPool       pools[2];          // +0x40, +0x94
    const CTrailDef *def;               // +0xE8
    void            *texture;           // +0xEC the def's texture, set by the owner (0x17EE00)

    void Init(int type);                // 0x36450 (this in ESI, type in EAX)
    void AddPoint(const CVec4 &pos, const CVec4 &vel, float height, float time, bool big);   // 0x365D0
};

extern CTrailDef g_trailDefs[];         // 0x00418EA0
extern char g_trailMemory[];            // 0x0047A270
extern int  g_trailMemoryUsed;          // 0x003F7318 (bytes; starts at -1)

// The point memory of every trail, allocated once by AllocTrailMemory (0x0045D194).
extern void *g_trailBuffer;
// How many entries of g_trailDefs AllocTrailMemory walks (its loop ends at 0x4191EC).
enum { kNumTrailDefs = 6 };
void AllocTrailMemory();                // 0x380D0 (cdecl, no arguments)

void SetTrailBlend(const CStreak *style);       // 0x35D00 (style in EAX)
void ResetTrailBlend(const CStreak *style);     // 0x35EA0 (style in EAX)
void BeginTrails(bool passB, bool passA);           // 0x35F40 (cdecl)
void EndTrails();                                   // 0x36070

extern bool g_trailsPassB;              // 0x0045D190
extern bool g_trailsPassA;              // 0x0045D191

#endif
