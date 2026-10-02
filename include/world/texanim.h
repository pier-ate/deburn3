// Animated world textures (wave 1, world_006, 0x0019B1E0). Frame textures are named
// "<base><n>"; the number after the base name (the first frame's name) is read with atol and gives
// how many ticks to hold. Names are placeholders.
#ifndef WORLD_TEXANIM_H
#define WORLD_TEXANIM_H

#include "debug/entitymgr.h"

struct CAnimTexture
{
    char m_pad[0x48];
    char name[32];                      // +0x48
};

enum
{
    TEXANIM_PINGPONG = 1,               // run back and forth instead of wrapping
    TEXANIM_TIMED    = 2                // single-frame entries: hold time from the period
};

struct CTexAnim                         // 0x28 bytes
{
    char           m_pad00[0x0C];
    CAnimTexture **frames;              // +0x0C
    char           current;             // +0x10
    char           numFrames;           // +0x11
    char           hold;                // +0x12 hold count of the current frame
    char           direction;           // +0x13 +1 / -1 when ping-ponging
    float          period;              // +0x14 time per tick
    float          delay;               // +0x18 time to hold the current frame
    float          lastTime;            // +0x1C
    char           m_pad20[5];
    unsigned char  flags;               // +0x25 TEXANIM_*
    char           m_pad26[2];
};

struct CTexAnimSet
{
    char      m_pad00[8];
    CTexAnim *anims;                    // +0x08
    char      m_pad0C[2];
    short     numActive;                // +0x0E
    short    *active;                   // +0x10 indices into anims
};

struct CTexAnimOwner                    // world object +0x12ADB0
{
    int          m_00;
    CTexAnimSet *set;                   // +0x04
};

class CTexAnimator
{
public:
    // `this` is unused: LTCG drops it and keeps thiscall's ret 4 (caller 0x1AA7C3 only pushes owner).
    void Update(CTexAnimOwner *owner);  // 0x0019B1E0
};

// g_frameTime / g_worldTime: include/debug/entitymgr.h (the 0x60EA00 object).
extern int   g_texAnimTick;             // 0x004D6664
extern int   g_texAnimPhase;            // 0x004D6660 (0..16)

#endif
