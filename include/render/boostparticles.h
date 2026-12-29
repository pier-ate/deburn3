// The look of the boost bar's particles. src/render/hudboostbar.cpp has two: kFlameSparks 0x003FCB10, the sparks that fly off the
// end of the flame to the right, drawn under it, and kBurstSmoke 0x003FCB60, the dark smoke when a segment is lost.
// DrawBoostFlameParticles 0x4A740 draws by them.
#ifndef RENDER_BOOSTPARTICLES_H
#define RENDER_BOOSTPARTICLES_H

#include "core/vec4init.h"

// How a flame particle looks during its life: colour and size go from the first value to the middle one, then to the last.
struct CBoostParticleLook
{
    CVec4 first;                        // +0x00 colour at the start of the life
    CVec4 middle;                       // +0x10 .. at the peak
    CVec4 last;                         // +0x20 .. at the end
    float life;                         // +0x30 seconds
    float peak;                         // +0x34 share of the life
    float firstSize;                    // +0x38 from the centre to a corner, in pixels of the 360 x 28 flame strip
    float middleSize;                   // +0x3C
    float lastSize;                     // +0x40
    float gravity;                      // +0x44 bar heights per second squared; both looks have a negative one: the particles rise

    CBoostParticleLook(float r0, float g0, float b0, float a0, float r1, float g1, float b1, float a1, float r2, float g2, float b2, float a2,
                       float lifeTime, float peakShare, float size0, float size1, float size2, float fall)
    {
        first.x = r0;  first.y = g0;  first.z = b0;  first.w = a0;
        middle.x = r1; middle.y = g1; middle.z = b1; middle.w = a1;
        last.x = r2;   last.y = g2;   last.z = b2;   last.w = a2;
        life = lifeTime;
        peak = peakShare;
        firstSize = size0;
        middleSize = size1;
        lastSize = size2;
        gravity = fall;
    }
};

#endif
