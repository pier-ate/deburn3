// The particles of the effects: smoke, fire, dust, glass and debris (CParticleType) and flying sparks (CTrailSparkType); src/render/streaks.cpp
// and trails.cpp. Some names of members, functions and globals keep older words: a "streak" is a type of particle, a "segment" one
// particle, drawn as a quad that faces the camera; a "trail" is a type of spark, a "point" one spark.
#ifndef RENDER_TRAILS_H
#define RENDER_TRAILS_H

#include <stddef.h>
#include "rw/rwcore.h"
#include "core/vec4.h"

enum ETrailBlend
{
    TRAILBLEND_ALPHA    = 0,            // src alpha, inverse src alpha
    TRAILBLEND_SUBTRACT = 1,            // src alpha, one, reverse subtract
    TRAILBLEND_ADD      = 2,            // src alpha, one
};

// How a particle is lit, as the type's settings say it (CParticleDef::mode).
enum EParticleLight
{
    PARTICLELIGHT_NONE       = 0,
    PARTICLELIGHT_SUN        = 1,         // by the angle to the sun
    PARTICLELIGHT_PER_CORNER = 2,         // each corner for itself, so that it looks round
    PARTICLELIGHT_FLICKER    = 3
};
// The same with the spinning, as CParticleType::DrawList uses it (CParticleType::mode).
enum EParticleMode
{
    PARTICLEMODE_PLAIN          = 0,
    PARTICLEMODE_SPIN           = 1,
    PARTICLEMODE_LIT            = 2,
    PARTICLEMODE_LIT_SPIN       = 3,
    PARTICLEMODE_LIT_PER_CORNER = 4,      // spins too
    PARTICLEMODE_FLICKER        = 5
};

// One particle (0x30 bytes); CParticleType::DrawList reads it.
struct CParticle
{
    float pos[3];                       // +0x00 where it began
    float time;                         // +0x0C when it began
    float vel[3];                       // +0x10
    float spin;                         // +0x1C turns per second
    float midLight;                     // +0x20 its brightness: the middle between the dark and the light side
    float halfLightRange;               // +0x24 half the difference between the two sides
    float size;                         // +0x28 times the type's
    float opacity;                      // +0x2C times the type's
};

// A ring of particles; the newest overwrites the oldest.
struct CParticleRing
{
    CParticle *segs;               // +0x00
    int             count;              // +0x04
    int             next;               // +0x08 written backwards
    char            pad0C[4];           // +0x0C nothing touches it
    float           m_10;               // +0x10 set to 1; nothing reads it
    float           life;               // +0x14 how long a particle lives; AddParticle does not overwrite a younger one
    float           lastTime;           // +0x18 when the newest began
};

// The settings of a type of particle (g_particleDefs, 0x004182A0, stride 0x80; read by CParticleType::Init 0x35740).
struct CParticleDef
{
    const char   *name;                 // +0x00 the texture
    unsigned char spins;             // +0x04
    int           mode;                 // +0x08 EParticleLight; with `spins` the mode of DrawList
    int           blend;                // +0x0C ETrailBlend
    float         life;                  // +0x10 seconds
    float         peakFrac;                  // +0x14 share of the life after which it has peakSize and colour[1]
    unsigned char colour[3][4];         // +0x18 RGBA at the start, the peak and the end
    unsigned char brighter;                  // +0x24 (0 = quarter brightness, else half)
    float         startSize, peakSize, endSize, nearFadeStart, farLimit, nearFadeRange, farFadeRange;
    float         accelY, f48;          // +0x44; f48: how much the wind sways it (CB3EffectsManager::Update)
    float         cornerNormalZ;                  // +0x4C
    float         unlitColourScale, litColourScale;     // +0x50 brightness of the side away from the sun and of the side in the sun
    float         dirY;                  // +0x58 factor on the vertical part of the direction from the sun (1 to 10: steeper)
    bool          bright;               // +0x5C clamps the light at 1.99 instead of 1
    bool          drawLookingBack;      // +0x5D also drawn when the player looks back (CoronaFxDraw 0x17F7E0); only the exhaust is not
    int           count0;               // +0x60 particles of the first ring
    int           count1;               // +0x64 particles of the second ring
    int           f68;                  // +0x68 no reader found
    float         maxPixelSize, minHalf, f74;        // +0x6C, +0x70, +0x74 (f74 only goes into the w of CParticleType::accel)
    float         f78, f7C;             // +0x78 f78 only goes into CParticleType::fF0, f7C has no reader
};
typedef char CheckSize_CStreakDef[sizeof(CParticleDef) == 0x80 ? 1 : -1];
extern CParticleDef g_particleDefs[];       // 0x004182A0

// One type of particle with all its live particles, 24 of them in g_effectsManager.particleTypes: 0, 1 debris; 2 gravel; 3 snow;
// 4 glass, 5 orange glass of an indicator; 6 steam; 7, 8 tyre smoke; 9 to 12 smoke, dust and dirt in several colours;
// 13 exhaust; 14, 15, 17, 18, 20, 22 smoke of an explosion; 16, 19 fire; 21 fire of an explosion; 23 flash of one.
// The second ring is for crashes: it is only drawn while the player of the view is crashing.
struct CParticleType
{
    CParticleRing lists[2];               // +0x00, +0x1C
    void       *texture;                // +0x38 (D3D texture bound to stage 0)
    const CParticleDef *def;              // +0x3C its settings
    CVec4       colour[3];              // +0x40 colours at the start, the peak and the end of a particle's life
    CVec4       darkLight;              // +0x70 light on the side away from the sun; 1 until the first Update
    CVec4       sunLight;               // +0x80 light on the side in the sun; 0 until the first Update
    float       dir[3];                 // +0x90 the direction from the sun, the way its light goes
    float       minHalf;                // +0x9C smallest half size that is still drawn
    CVec4       accel;                  // +0xA0 half the acceleration of a particle: rise or fall, and the wind
    int         mode;                   // +0xB0 EParticleMode
    float       life;                   // +0xB4 seconds
    float       peakFrac;               // +0xB8 share of the life after which the colour is colour[1]
    float       time;                   // +0xBC the world's time
    float       nearFadeRange, farFadeRange, nearFadeStart, farLimit;       // +0xC0
    float       maxPixelSize, startSize, peakSize, endSize;                 // +0xD0
    float       cornerNormalZ, cornerNormalXY;      // +0xE0 the normal of a corner in mode 4
    float       dirY;                   // +0xE8 factor on the vertical part of the direction from the sun
    char        _padEC[0xF0 - 0xEC];
    float       fF0;                    // +0xF0 the def's f78 times the life; no reader found
    float       fF4;                    // +0xF4 the life again; the effects' set-up copies it to CParticleRing::life
    int         blend;                  // +0xF8 ETrailBlend

    // darkLight: brightness of the dark side; lightRange: how much brighter the light side is
    bool AddParticle(const CVec4 &pos, const CVec4 &velocity, float time, float darkLight, float lightRange,
                    float size, float opacity, float spin, bool force, bool second);    // 0x35C00

    void DrawList(CParticleRing *list);                       // 0x34130 (this in EDI, list pushed, ret 4)
    void Init(int type);                                    // 0x35740 (this in ESI, type in EAX)
    void Update(const CVec4 &colour, const CVec4 &dir);     // 0x35A80 (this on the stack, colour=ECX, dir=EDX, ret 4)
};
typedef char CheckOfs_CStreak[(offsetof(CParticleType, darkLight) == 0x70 && offsetof(CParticleType, accel) == 0xA0 && offsetof(CParticleType, time) == 0xBC && offsetof(CParticleType, dirY) == 0xE8 && offsetof(CParticleType, blend) == 0xF8 && sizeof(CParticleType) == 0x100) ? 1 : -1];

// One spark: where it began and its velocity; the two w are for its bounce (CTrailSparkType::AddSpark).
struct CTrailSpark
{
    CVec4 pos;                          // +0x00
    CVec4 vel;                          // +0x10
};

// Sparks are stored in groups of four with their birth times first (0x90 bytes).
struct CTrailSparkGroup
{
    float       time[4];                // +0x00 (-9999 = unused)
    CTrailSpark points[4];              // +0x10
};

// A ring of sparks that live equally long, carved out of the shared trail memory.
struct CTrailSparkRing
{
    CTrailSparkGroup *groups;                // +0x00
    int          count;                 // +0x04 points (multiple of 4)
    int          next;                  // +0x08 next point to write
    float        life;                  // +0x0C point lifetime (from CTrailSparkDef; also its share of the pool)
    float        lastTime;              // +0x10
};

// The settings of one type of spark (g_trailSparkDefs, 0x00418EA0, stride 0x7C): 0 the usual ones; 1 to 5 red, orange, yellow,
// green and violet, for the pickups of the crash events.
struct CTrailSparkDef
{
    float colour[4][4];                 // +0x00
    float life[4];                      // +0x40 lifetime of each ring
    float gravity;                      // +0x50
    float restitution;                  // +0x54 the share of its vertical speed that a spark keeps when it bounces
    float width;                        // +0x58 half the width of the line it is drawn as (DrawTrailRing)
    float length;                       // +0x5C how long that line is: seconds of the view's history
    int   points;                       // +0x60 points for the normal pool
    int   pointsBig;                    // +0x64 for the big pool (scaled by 2/3)
    const char *texture;                // +0x68 "fxspark"
    float f6C, f70;                     // +0x6C (0; floats: the start-up code 0x261360 stores them from the register of its 0.0f)
    float f74, f78;                     // +0x74 (1, 0.875)
};
typedef char CheckSize_CTrailDef[sizeof(CTrailSparkDef) == 0x7C ? 1 : -1];

// Four rings sharing one budget of sparks; `current` rotates through them, so that the lives are mixed.
struct CTrailSparkPool
{
    CTrailSparkRing ring[4];                 // +0x00
    int        current;                 // +0x50

    void Init(bool big, const CTrailSparkDef *def);      // 0x36250 (this on the stack, big in AL, def in ECX, ret 4)
    void Clear();                                   // 0x363C0 (this on the stack, ret 4)
};

// One type of spark with all its live sparks (g_effectsManager has them at +0x39DD0). The second pool ("big") holds extra
// sparks that are only drawn while the player of the view is crashing.
struct __declspec(align(16)) CTrailSparkType
{
    CVec4            colour[4];         // +0x00 def colours * 128
    CTrailSparkPool       pools[2];          // +0x40, +0x94
    const CTrailSparkDef *def;               // +0xE8
    void            *texture;           // +0xEC the def's texture, set by the owner (0x17EE00)

    void Init(int type);                // 0x36450 (this in ESI, type in EAX)
    void AddSpark(const CVec4 &pos, const CVec4 &vel, float height, float time, bool big);   // 0x365D0
};

extern CTrailSparkDef g_trailSparkDefs[];         // 0x00418EA0
extern char g_trailMemory[];            // 0x0047A270
extern int  g_trailMemoryUsed;          // 0x003F7318 (bytes; starts at -1)

// The online library's allocator hook (cg1/lobbyclient.h), also used for the memory of the particles and sparks.
extern void *(*g_onlineAlloc)(int size, int flags);   // 0x007593D4

// Allocated once by AllocTrailMemory (0x0045D194); none of our code reads it.
extern void *g_trailBuffer;
// How many entries of g_trailSparkDefs AllocTrailMemory walks (its loop ends at 0x4191EC).
enum { kNumTrailDefs = 6 };
void AllocTrailMemory();                // 0x380D0 (cdecl, no arguments)

void SetTrailBlend(const CParticleType *style);       // 0x35D00 (style in EAX)
void ResetTrailBlend(const CParticleType *style);     // 0x35EA0 (style in EAX)
void BeginTrails(bool crashing, bool lookingBack);           // 0x35F40 (cdecl)
void EndTrails();                                   // 0x36070

extern bool g_trailsCrashing;              // 0x0045D190 the player of the view is crashing: draw the second rings and big pools too
extern bool g_trailsLookingBack;              // 0x0045D191 the camera looks back: skip the types without drawLookingBack

#endif
