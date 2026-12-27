# Matching notes: src/world/trafficaxle.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0019DC60 CTrafficAxle::Advance

FUNCTION: 0x0019dc60 (MATCH: the scripted lane read through driver->m_10c again in the branch, which keeps
Keeps the axle on its lane: while on the path, steps to the next point when the probe misses; when off
the path, searches back (up to 10 points) from the driver's position for the quad under the car.

## 0x0019DDF0 CTrafficAxle::Probe

FUNCTION: 0x0019ddf0 (MATCH i5v 9 -> 0: the harness's IntersectSegmentTriangle kept seg and v0; with its real body linked the
corners loaded b, d, a, c match, the one order of 24 that does. i4v 17 -> 9: the across sum and its first edge bound to
const references (one expression tree). h13c 25 -> 17: the upward offset bound to a const reference first. Left: the edge sums'
XMM homes and load order (1,384 climbed forms unchanged). h10c: 25 at best after 118 forms (the two probe ends through inlines x the edge sums); h5p 39 -> 25: seg, hit, pos declared in that order, corners loaded d,a,c,b, two edges named, the whole position written back from p. History; tried: pos/p/seg/normal/offset declaration orders, pointer order d,a,b,c and d,c,b,a, seg[1] first, in-place normal, p-copy removed, seg as two CVec4s, float t/u/v hoisted; suspect: XMM allocation of pos (game XMM3, ours XMM2) and the scalar operator*(float) temp slot 0xC vs ours 0x10; best score 74)
Intersects a vertical probe, 10 up to 10 down along m_dir, with the two triangles of the current
quad; on a hit, snaps the height and takes the quad's normal.

---- world_010.cpp until q2x (tools/filemerge.py) ----
v / s with the scale copied before its address is taken (vec4.h's operator*(float) form).

## 0x0019DFD0 CTrafficAxle::Follow

FUNCTION: 0x0019dfd0 (h5p 53 -> MATCH: both divides in one block with a named 2.0 each and the results stored through
`.v`; dir, point and base are reused for the later values (their slots are the game's); the scaled dir is stored before
the target is read; the exposed `along` is gone. History: f43j 67 -> 53: CONV_EXPOSE(along) (local-exposure sweep): with the Dot
result in an exposed variable (the game stores it at [esp+0xc] at 0x19E0B5 and reads it back for the splat)
`pos - tgt` and the *target load stay below the Dot call and the frame is the game's 0x48. Left: the slots are
permuted (game pos 0x40 / near 0x20 / rel + tgt 0x30, ours 0x20 / 0x30 / 0x40), the game reloads pos from its
slot for the subtraction and stores the two 2.0 splat copies to [esp+8] / [esp+0xc] before the first divide
(ours one slot). No change (53): the splat copy exposed in Div2Splat (near, far, both), both divides in one
expression, `pos.v = _mm_sub_ps(..)`, pos declared first, pos / near_ exposed; worse: function-scope hf / hn
floats passed by reference 66, far_ before near_ 83. w60g: the per-call depth toggles are now one wrapper region (FollowNormalise / FollowDot / FollowLength), identical score 67; esc629: the extra 0x10 is the post-subtraction `pos` getting its own slot because
ours schedules `pos - tgt` (and the *target load) above the Dot call; the game keeps one pos slot and stores tgt into
rel's slot after the call. No change (67, same code) from: pos through a CVec4 pointer, rel in a block with a raw
_mm_sub_ps, `#define tgt (*target)`, `const CVec4 &tgt`, an `extern inline` copy of Dot (still hoisted, so LTCG keeps
treating it as memory-pure); esc397 133 -> 67: the vector maths as header inlines (Vec4Add/Vec4Sub/operator*(float) and a DivSplat-style helper) at inline_depth() with inline_depth(0) before each out-of-line Normalise/Dot/Length (esc392), farSum named first: q1 now stays in BX and the point loads/adds follow the game. Left: frame 0x58 vs 0x48: ours computes `pos - tgt` (and loads *target) before the Dot call into its own slot, the game stores the m_pos copy first and subtracts after the call; the two 2.0 splat copies share one slot in ours (game: [esp+8] near, [esp+0xc] far, both stored before the first divide). Tried esc397: `pos -= tgt` (83: operator-= called out of line), the far divide inline in the Vec4Sub (67), function-scope halfFar/halfNear floats with raw _mm_div_ps (80); older: Vec4Add/DivBy inline helpers under the file-wide inline_depth(0), hand-expanded divide with float locals, sums-before-divisor order, __m128 vs CVec4 locals)
Slides the axle's position toward the lane centre line: projects it onto the quad's mid-line
(near edge midpoint to far edge midpoint) and re-places it at the original distance from
target along the direction from target to that projected point.

esc397: the vector maths are header inlines, the CVec4 member calls stay out of line.
