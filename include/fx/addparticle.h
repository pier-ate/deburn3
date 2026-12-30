// CParticleType::AddParticle (0x35C00, src/render/streaks.cpp) as an inline function: the same body, for the two functions that contain it
// (0x184BE0 in fx/effectsmanager.cpp, 0x18AB50 in world/vehiclefire.cpp). Not in render/trails.h, which many files include.
#ifndef FX_ADDPARTICLE_H
#define FX_ADDPARTICLE_H

#include "render/trails.h"

static __forceinline bool StreakAddSegment(CParticleType *streak, const CVec4 &pos, const CVec4 &velocity, float segTime, float darkLight,
                                           float lightRange, float size, float opacity, float spin, bool force, bool second)
{
    CParticleRing *list = second ? &streak->lists[1] : &streak->lists[0];
    CParticle *seg = &list->segs[list->next];
    float *segVel = seg->vel;
    if (!force) {
        if (streak->time - seg->time < list->life)
            return false;
    }
    CVec4 vel;
    vel.v = velocity.v;
    seg->pos[0] = pos.x;
    seg->pos[1] = pos.y;
    seg->pos[2] = pos.z;
    seg->time = segTime;
    segVel[0] = vel.x;
    segVel[1] = vel.y;
    segVel[2] = vel.z;
    seg->spin = spin;
    seg->halfLightRange = lightRange * 0.5f;
    seg->midLight = darkLight + seg->halfLightRange;
    seg->size = size;
    seg->opacity = opacity;
    list->lastTime = segTime;
    if (!list->next)
        list->next = list->count;
    list->next--;
    return true;
}

#endif
