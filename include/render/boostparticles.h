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

    CBoostParticleLook(float firstR, float firstG, float firstB, float firstA, float middleR, float middleG, float middleB, float middleA,
                       float lastR, float lastG, float lastB, float lastA,
                       float lifeTime, float peakShare, float size0, float size1, float size2, float fall)
    {
        first.x = firstR;  first.y = firstG;  first.z = firstB;  first.w = firstA;
        middle.x = middleR; middle.y = middleG; middle.z = middleB; middle.w = middleA;
        last.x = lastR;   last.y = lastG;   last.z = lastB;   last.w = lastA;
        life = lifeTime;
        peak = peakShare;
        firstSize = size0;
        middleSize = size1;
        lastSize = size2;
        gravity = fall;
    }
};

#endif
