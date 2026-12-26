// Track bloom / static world TU (config/tu_split.csv tu 504, 0x19B1E0-0x19B440, .CRT$XCU
// segment 485; header blocks H1 H2 H3 H4).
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

// Hold count encoded in the name of frame `index` after the base name.
static __forceinline char FrameHold(const CTexAnim *anim, int index)
{
    unsigned length = strlen(anim->frames[0]->name);
    const char *number = anim->frames[index]->name + length;
    return (char)atoi(number);
}

// The time at which an animation's next frame is due.
static __forceinline float DueTime(const CTexAnim *anim)
{
    float due = anim->delay;            // a local of the inline: fixes the operand order of the sum in the TIMED arm
    return due + anim->lastTime;
}

// FUNCTION: 0x0019b1e0
// h10c 2 -> 0: both due times through the inline DueTime. Older history (h9c 14 -> 2: the delay read into a local before the first compare settles ECX / EDX
// in both pingpong arms, and with it the plain hold-last order keeps all three tails. Left: the two operands of
// `anim->delay + anim->lastTime` in the TIMED arm load in the other order; writing that arm's sum delay-first there
// turns the registers back (about 1,300 forms of the two sums, the compare and the holds stop at 2). h5p 54 -> 14: FrameHold in three statements puts the atoi argument in EAX; the
// hold stored before the delay in the `direction == -1` arm stops the tail merge, so all three tails stay apart. Left:
// ECX / EDX exchanged for the two movsx in both pingpong arms (the looping arm is right), and that arm's hold store one
// place early (the game stores it last in all three). About 6000 generated forms: hold as int / char / signed char, casts,
// `steps` / `delay` locals, delay helpers by value and by reference, one hold variable, joined stores (86). Older, 54; esc666: the callee 0x243A41 is atoi (`jmp atol 0x2439E9`), not atol
// (neutral for the score, also as a non-/GL stand-in). 22 variants, none better than 54 except `s = name; s +=
// strlen(..)` in FrameHold (52, not kept): the hold store in each arm / scoped holds / `continue` (86: ours then
// merges the looping tail into the IDENTICAL pingpong else tail from the frames[] load on, 14 instructions the
// game keeps twice), inverted test 67, hold = 1 initialiser 137, the looping and/or pingpong block as
// __forceinline helpers 54, FrameHold as &name[strlen], strlen + name, size_t/int length local, base-name local,
// int result, non-const anim 54, char index 108, frame pointer local 191. Left as before: the atoi argument in
// EDX (game EAX, all three sites) and the merged looping tail. esc507 124 -> 54:pingpong written on anim->current/anim->direction with no
// cur/dir locals (the game's unthreaded else-if test and the join reload of current), the non-pingpong `hold` local
// set to 1 before the delay store and stored once, tick cleared before phase++; left: ours cross-jumps the
// non-pingpong FrameHold tail into the pingpong one (game keeps both copies; a naked atol stand-in and a swapped
// mulss operand were neutral), atol argument in EDX (game EAX). esc433: 292 -> 124: FrameHold __forceinline (the game inlines strlen and calls atol 0x243A41 directly at all three uses; `static inline` stayed out of line) and the driver escapes g_graphicsManager.m_texAnimTick/g_graphicsManager.m_texAnimPhase too (the owner->set reload and numActive double check now match, owner stays in EDX). Left: the pingpong block: the game re-reads anim->current (movsx edi,[esi+0x10]) at the join after the direction/hold stores, ours forwards the register; cur/dir register choice (bl/al vs al/dl). Earlier: the game re-reads owner->set after the tick stores and checks numActive twice; register allocation differs from there on)
// f9a (54 holds): ours merges the looping arm's tail into the pingpong `direction == -1` tail with the two movsx
// registers exchanged (`sub edx,ecx` serves both `hold - anim->hold` and `anim->hold - hold`); the game keeps its
// own copy. Same code from: `anim->period * (float)(..)` in the looping arm, in the pingpong arms, an int `steps`
// local, `delay = (float)(..); delay *= period`, a signed char hold.
void CTexAnimator::Update(CTexAnimOwner *owner)
{
    float now = g_worldTime;
    if (owner->set == 0)
        return;

    if (++g_graphicsManager.m_texAnimTick == 2) {
        g_graphicsManager.m_texAnimTick = 0;
        g_graphicsManager.m_texAnimPhase++;
        if (g_graphicsManager.m_texAnimPhase == 17)
            g_graphicsManager.m_texAnimPhase = 0;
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
            } else if (anim->flags & TEXANIM_TIMED) {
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
