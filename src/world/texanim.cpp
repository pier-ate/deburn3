// The animated textures of the track (signs, screens): which frame each one shows now. Also the waves of the water.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include <stdlib.h>
#include <string.h>
#include "world/texanim.h"
#include "render/graphicsmgr.h"

// The number in the name of frame `index` after the base name: the tick at which the frame comes.
static __forceinline char FrameHold(const CTexAnim *anim, int index)
{
    unsigned length = strlen(anim->frames[0]->name);
    const char *number = anim->frames[index]->name + length;
    return (char)atoi(number);
}

// The time at which an animation's next frame is due.
static __forceinline float DueTime(const CTexAnim *anim)
{
    float due = anim->delay;            // must stay a local
    return due + anim->lastTime;
}

// FUNCTION: 0x0019b1e0
// Steps every active animation whose next frame is due. The number at the end of a frame's name says when it comes, in periods,
// so the difference of two such numbers is how long a frame stays. An animation runs in a loop or to and fro (PINGPONG).
// m_waterTick and m_waterFrame are not for these textures but for the water: every second call it takes the next of its 17 bump
// maps (SetWaterPassStates, render/trackmesh.cpp).
// The fields must stay read again at each use, and `hold` stored last.
void CTexAnimator::Update(CTexAnimOwner *owner)
{
    float now = g_worldTime;
    if (owner->set == 0)
        return;

    if (++g_graphicsManager.m_waterTick == 2) {
        g_graphicsManager.m_waterTick = 0;
        g_graphicsManager.m_waterFrame++;
        if (g_graphicsManager.m_waterFrame == 17)
            g_graphicsManager.m_waterFrame = 0;
    }

    if (owner->set->numActive > 0) {
        for (int i = 0; i < owner->set->numActive; i++) {
            CTexAnim *anim = &owner->set->anims[owner->set->active[i]];
            char numFrames = anim->numFrames;
            if (numFrames > 1) {
                if (now > DueTime(anim)) {
                    anim->lastTime = now;
                    if (anim->flags & TEXANIM_PINGPONG) {
                        anim->current += anim->direction;
                        if (anim->direction == 1 && anim->current >= numFrames - 1)
                            anim->direction = -1;
                        else if (anim->direction == -1 && anim->current <= 0) {
                            anim->direction = 1;
                            anim->hold = 1;
                        }
                        char next = (anim->current + 1) % numFrames;
                        if (anim->direction == -1) {
                            if (next == 0) {
                                anim->delay = anim->period;
                            } else {
                                char hold = FrameHold(anim, anim->current);
                                anim->delay = (float)(anim->hold - hold) * anim->period;
                                anim->hold = hold;
                            }
                        } else {
                            char hold = FrameHold(anim, next);
                            anim->delay = (float)(hold - anim->hold) * anim->period;
                            anim->hold = hold;
                        }
                    } else {
                        anim->current = (anim->current + 1) % numFrames;
                        char next = (anim->current + 1) % numFrames;
                        char hold;
                        if (next == 0) {
                            hold = 1;
                            anim->delay = anim->period;
                        } else {
                            hold = FrameHold(anim, next);
                            anim->delay = (float)(hold - anim->hold) * anim->period;
                        }
                        anim->hold = hold;
                    }
                }
            } else if (anim->flags & TEXANIM_SCROLLS) {
                float t = anim->period * now;
                float end = DueTime(anim);
                if (t >= end) {
                    if (anim->delay != 0.0f)
                        anim->lastTime = end;
                    else
                        anim->lastTime = t;
                }
            }
        }
    }
}
