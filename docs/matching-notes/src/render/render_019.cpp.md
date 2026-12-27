# Matching notes: src/render/render_019.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc499: the game loads each vector's components into registers (x integer, y/z SSE) before
storing them: an inline setter's arguments, as in AddParticle (0x3C0D0).
The fourth value (landY / landVelY, the float after the vector) is an argument too; written
through one float pointer (a separate `float &` for it scored 49 lines against 31).

## 0x00043FC0 CSparkPool::Add

FUNCTION: 0x00043fc0 ?Add@CSparkPool@@  (MATCH, i5b 29 -> 0: `pz` then `py` read into locals before the drop, the landing height from `pos.y - height` (not `py - height`), `pos.x` read last, inside the SetV3W call: one load of pos.y, pos in EAX, vel in EDI, height in XMM5. Older: i1b 44 -> 29: `pos.x` read first in the else arm and landY built in steps give the game's XMM registers (height XMM5); the block pointer is taken from next / 4 directly. Left: the game loads pos.y once and copies pos.x through ESI. ~2,700 builds. h8b 49 -> 44: the bounce arm in one expression with `pz` read first, as CTrail::AddPoint 0x365D0. With py and pz both locals every XMM register is the game's (height XMM5) but pos arrives in EBX and vel in EAX (74): 24 parameter orders, vel.y locals and struct copies do not move that. In the whole-program link this XMM4 / XMM5 costs FxGlassSpray183140 0x183140 its registers (6 -> 79). Older: esc499 216 -> 49, regs SAME (pos=EAX, vel=EDI, this/time on the stack): driver call through an esc44 wrapper (AddSpark; alone 221, regs[ebx]), then the copies as SetV3W(float *d, x, y, z, w) writing the vector and landY/landVelY (the game loads x via ESI, y/z via XMM before any store; SetV3 + separate landY 140, a `float &` for w 92 vs float* 57), then `half = gravity * 0.5f; half *= t; half *= t;` (one expression let gravity*t CSE with gt) 49; left: height XMM4 vs the game's XMM5 and the else arm's XMM numbering; a `float py = pos.y` (one load, as the game) swapped the homes (109); esc515: the same one-load form through a forceinline Land(d, x, y, z, h, b, t, g) helper gives the game's height=XMM5 but pos=EBX direct / vel=EAX->ESI (game pos EAX->ESI, vel EDI), also 109; ly/half statement orders 49-52; earlier: LTCG put the pool in EAX; the game passes it on the stack, pos in EAX; esc105: CONV_STACK_THIS puts the pool on the stack (225 -> 216), pos/vel still arrive on the stack where the game has pos=EAX, vel=EDI, height=XMM5; tried: driver without its align(16) temp (221, reverted); esc424: esc224 order Add(time, height, vel, pos) + CONV_STACK(time) (everything on the stack, 216), a second driver call site (216); the game's callers 0x1830E9/0x1834BD push pool then time and are themselves aligned frames)
Same first-bounce precomputation as CShapeParticlePool::AddParticle (0x3C0D0), with gravity and
restitution from the pool's config.

i5b: `pos.y - height`, not `py - height`: one load either way, but `pos` then arrives in EAX as in the game
