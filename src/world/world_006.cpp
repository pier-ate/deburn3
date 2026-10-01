// Track bloom / static world TU (config/tu_split.csv tu 504, 0x19B1E0-0x19B440, .CRT$XCU
// segment 485; header blocks H1 H2 H3 H4).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include <stdlib.h>
#include <string.h>
#include "world/texanim.h"

// Hold count encoded in the name of frame `index` after the base name.
static inline char FrameHold(const CTexAnim *anim, int index)
{
    return (char)atol(anim->frames[index]->name + strlen(anim->frames[0]->name));
}

// FUNCTION: 0x0019b1e0  (NONMATCHING: the game re-reads owner->set after the tick stores and checks numActive twice; register allocation differs from there on)
void CTexAnimator::Update(CTexAnimOwner *owner)
{
    float now = g_worldTime;
    if (owner->set == 0)
        return;

    if (++g_texAnimTick == 2) {
        g_texAnimPhase++;
        g_texAnimTick = 0;
        if (g_texAnimPhase == 17)
            g_texAnimPhase = 0;
    }

    if (owner->set->numActive > 0) {
        for (int i = 0; i < owner->set->numActive; i++) {
            CTexAnim *anim = &owner->set->anims[owner->set->active[i]];
            char numFrames = anim->numFrames;
            if (numFrames > 1) {
                if (now > anim->delay + anim->lastTime) {
                    anim->lastTime = now;
                    if (anim->flags & TEXANIM_PINGPONG) {
                        char dir = anim->direction;
                        char cur = anim->current + dir;
                        anim->current = cur;
                        if (dir == 1 && cur >= numFrames - 1)
                            anim->direction = -1;
                        else if (dir == -1 && cur <= 0) {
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
                        if (next == 0) {
                            anim->delay = anim->period;
                            anim->hold = 1;
                        } else {
                            char hold = FrameHold(anim, next);
                            anim->delay = (float)(hold - anim->hold) * anim->period;
                            anim->hold = hold;
                        }
                    }
                }
            } else if (anim->flags & TEXANIM_TIMED) {
                float t = anim->period * now;
                float end = anim->delay + anim->lastTime;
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
