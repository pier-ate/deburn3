# Matching notes: src/render/addshape.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

esc499: the game loads all three components before storing any (x through EBX, y/z through
XMM4/XMM3): the arguments of an inline setter, not three member copies.

## 0x0003C0D0 CShapeParticlePool::AddParticle

FUNCTION: 0x0003c0d0 ?AddParticle@CShapeParticlePool@@
esc613 MATCH (16 -> 0): spin written through `RwV3d *sp = &p->spin` (a `float *` slot on spin.z alone also
matched). History: (NONMATCHING esc499 114 -> 16, conv SAME: pos on the stack was R11 from the driver's EmitDebris (CVec4 dir/col, &col passed): the call now goes through an esc44 wrapper (SpawnShapeParticle) -> 82; pos/vel written through the inline SetV3(d, x, y, z) (all three loaded before any store: x via EBX, y/z via XMM4/XMM3, height XMM5) -> 20; spin memberwise -> 16; left: the spin z store/colour pointer load scheduled after the size store (4 moved rows); tried for it: SetV3 spin, size first, c before/after spin, size or start (all worse); esc515: `p->spin = spin` (23), a size local, `time += 4.0f`, a colour pointer local (all 16); earlier: LTCG passed pos on the stack, the game in EAX; esc228 declaration orders (stack colour/size/time first, then the register params in 6 orders): every stack-first order 114, the old order 116, pos stays on the stack in all: the body decides (the game copies pos.x via EBX and y/z via XMM4/XMM3, interleaved with the disc maths); height XMM4 vs the game's XMM5; esc387: p computed after disc (124) and the pos/vel copies before the vy maths (128) both leave pos on the stack; best score 114)
The body logic matches (bounce test, ring-buffer wrap).
Spawns one particle in the pool's ring buffer. `height` is the spawn height above the ground; if
the particle will hit the ground in time, the y position and velocity just after its first
bounce (restitution 0.6) are precomputed.

`RwV3d *sp = &p->spin;`
esc613: through a named sub-object pointer (esc610/esc612): spin.z no longer sinks

q8x: kParticleGravity (0x387464) and kParticleColourScale (0x3FBEE0) are defined in shapeparticles.cpp: both files are row 76 of
config/xcu/link_order.csv, one file in the game.
