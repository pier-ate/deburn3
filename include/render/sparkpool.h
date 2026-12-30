// Sparks: points that fly in an arc and bounce once on the road. The effects manager has four pools of them at +0x1890
// (CB3EffectsManager::sparks, fx/effectsmanager.h), filled by src/fx/effectsmanager.cpp.
#ifndef RENDER_SPARKPOOL_H
#define RENDER_SPARKPOOL_H

#include <xtl.h>
#include "rw/rwcore.h"
#include "core/vec4.h"

enum ESparkBlend
{
    SPARKBLEND_ALPHA = 0,
    SPARKBLEND_ADD   = 1
};

// The settings of one pool (g_fxSparkDefs, 0x50 bytes each): 0 sparks, 1 debris, 2 bits of glass, 3 dark grit.
struct SFxSparkDef
{
    const char *name;               // +0x00 the texture
    int         count;              // +0x04 300 or 900, but nothing uses it: every pool holds kMaxSparks
    int         blendMode;          // +0x08 ESparkBlend
    float       life;               // +0x0C seconds a spark is drawn for
    float       size;               // +0x10
    float       colA[4];            // +0x14 colour at the start and
    float       colB[4];            // +0x24 at the end; 1 = full, but the red of the sparks starts at 1.9
    float       pad34[4];           // +0x34 nothing reads it; 1, 1, 1 and 0.01 in all four
    float       fadeDistance;         // +0x44 the z at which a spark has faded away: meant as a distance, but the world's z is taken
    float       gravity;            // +0x48 (negative: y up)
    float       restitution;        // +0x4C share of the speed that is left after the bounce
};
typedef char CheckSize_SFxSparkDef[sizeof(SFxSparkDef) == 0x50 ? 1 : -1];

// One spark: where it started and how it goes on after the bounce.
struct CSpark                       // 0x20 bytes
{
    RwV3d pos;                      // +0x00
    float landY;                    // +0x0C: height at the start of the path after the first bounce, worked back (or the start y)
    RwV3d vel;                      // +0x10
    float landVelY;                 // +0x1C .. and its vertical speed there
};

// Four sparks with their start times.
struct CSparkBlock                  // 0x90 bytes
{
    float  startTime[4];            // +0x00
    CSpark spark[4];                // +0x10
};

// The ring that is filled has 400 sparks (100 blocks); the pool has room for 400 blocks, and DrawSparkList goes through all of them.
// (It looks as if one 400 should have been the other. The start times of the 300 blocks that are never filled stay 0, so in the first
// seconds of a race those sparks count as alive, at the world's origin.)
enum { kMaxSparks = 400, kSparkBlocks = 400 };

// All sparks of one kind. A spark is written once, when it is made: DrawSparkList works out from its start, each time it draws,
// where it is now. When the ring is full, the oldest spark is written over.
struct CSparkPool
{
    char          _pad0[0x10];
    CSparkBlock   blocks[kSparkBlocks];     // +0x0010
    const SFxSparkDef *config;              // +0xE110
    void         *texture;                  // +0xE114: bound to stage 3 while drawing
    char          _padE118[0xE11C - 0xE118];
    float         fadeDistance;               // +0xE11C the four from its settings
    DWORD         pointSize;                // +0xE120 (float bits, for D3DRS_POINTSIZE)
    int           next;                     // +0xE124 the next spark to write
    int           count;                    // +0xE128 from its settings, not used
    int           blendMode;                // +0xE12C: ESparkBlend
    CVec4         colourA;                  // +0xE130 colour at the start and
    CVec4         colourB;                  // +0xE140 at the end of a spark's life: the settings' times 255, not limited

    // 0x43FC0: pos EAX, vel EDI, height XMM5; this and time on the stack (ret 8).
    void Add(const RwV3d &pos, const RwV3d &vel, float height, float time);
};

void DrawSparkList(CSparkPool *pool);   // 0x44170 (pool in EBX): writes the push buffer directly
void DrawSparks(CSparkPool *pool);      // 0x44860 (cdecl)
void EndSparks();                       // 0x44A20

// The usual D3D idiom for float render states.
inline DWORD FtoDW(float f) { return *(DWORD *)&f; }

#endif
