// Animated textures of the track (0x0019B1E0). Frame textures are named
// "<base><n>"; the number after the base name (the first frame's name) is read with atoi and says at which
// tick of the run the frame comes.
#ifndef WORLD_TEXANIM_H
#define WORLD_TEXANIM_H

#include "world/entitymgr.h"

// A frame's texture; only its name is used here.
struct CAnimTexture
{
    char m_pad[0x48];
    char name[32];                      // +0x48
};

enum
{
    TEXANIM_PINGPONG = 1,               // run back and forth instead of wrapping
    TEXANIM_SCROLLS    = 2                // only with one frame: the texture scrolls instead (STATIC_MATERIAL_SCROLLS, world/staticworld.h)
};

// One animated texture and where it is in its run. A material of the static world (CStaticInstance, world/staticworld.h) is the same
// record. If its texture scrolls (TEXANIM_SCROLLS), `period` is the speed, `lastTime` how far it has scrolled and `delay` the step (0: smoothly).
struct CTexAnim                         // 0x28 bytes
{
    char           m_pad00[0x0C];
    CAnimTexture **frames;              // +0x0C
    char           current;             // +0x10
    char           numFrames;           // +0x11
    char           hold;                // +0x12 the number in the name of the frame that comes next
    char           direction;           // +0x13 +1 / -1 when ping-ponging
    float          period;              // +0x14 time per tick
    float          delay;               // +0x18 time to hold the current frame
    float          lastTime;            // +0x1C
    char           m_pad20[5];
    unsigned char  flags;               // +0x25 TEXANIM_*
    char           m_pad26[2];
};

// All animated textures of the track: the head of CStaticWorld (world/staticworld.h), whose `instances` are the anims here.
struct CTexAnimSet
{
    char      m_pad00[8];
    CTexAnim *anims;                    // +0x08
    char      m_pad0C[2];
    short     numActive;                // +0x0E
    short    *active;                   // +0x10 indices into anims
};

// The loader of the track's fixed part (CB3StaticTrack, world/statictrack.h): its data begins with this set.
struct CTexAnimOwner                    // world object +0x12ADB0
{
    bool         m_loaded;              // +0x00 this and the next as in CB3StaticTrack; not used here
    bool         m_relocated;           // +0x01
    char         pad02[2];
    CTexAnimSet *set;                   // +0x04
};

// Only the home of Update; it has no data.
class CTexAnimator
{
public:
    // Steps every animation; `this` is unused (called at 0x1AA7C3).
    void Update(CTexAnimOwner *owner);  // 0x0019B1E0
};

// g_frameTime / g_worldTime: include/world/entitymgr.h (the 0x60EA00 object).

#endif
