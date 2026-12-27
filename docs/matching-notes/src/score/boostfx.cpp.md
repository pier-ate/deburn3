# Matching notes: src/score/boostfx.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`static CVec4F s_flameColour[2] = {`
0x00415CC0 (dp1: with a constructor, by their block)

## 0x001797F0 CBoostBar::UpdateEffects

FUNCTION: 0x001797F0 ?UpdateEffects@CBoostBar@@
f20a 33 -> MATCH: (1) `float pending = m_pending; pending += dt; m_pending = pending;` (esc592's local form)
gives the game's load-member / add-register roles at all three adds (33 -> 2: the m_04 / m_08 adds followed
it); (2) the flag byte in AL: the flag is a `char` local tested twice, `if (held && m_flame == 0)` and
`if (held || m_self->m_boosting) .. else ..`; VC threads the second test away and lays the else arm out at
the end, so the older goto form is not needed (2 -> MATCH; a `bool` / `int` local 60 / 49).
History (before f20a): f19a 74 -> 33, see the f19a note below; w25a 103 -> 74: `step = dt * 2.0f` computed before the t block (not after it) puts the hoisted 2.0 in the game's XMM6 (more uses of it ranks it higher; 7 -> 6); load/declaration order of mph/lo/hi/dt: all 24 permutations tried, 74-76, none moves hi to XMM2 / mph to XMM3 / zero to XMM4; esc427 250 -> 103: the not-boosting flame arm is an `else if (!m_self->m_boosting) { ..; goto flame_done; }` (the game lays it out at the end and jumps back into the shared MaxF store tail; the `bool grow` form inlined it); left: XMM register numbering only (permuter); earlier: XMM allocation differs: game dt=xmm1 zero=xmm4 2.0=xmm6 mph=xmm3 lo=xmm5 hi=xmm2, ours zero=xmm3 2.0=xmm7 mph=xmm2 hi=xmm4; flag byte in AL vs DL; tried: clamp as two statements, local order x3, no bool temp)
f19a 74 -> 33 (236 instructions as the game): the game stores the stepped value to m_04 / m_08 BEFORE the
clamp (`addss; movss [ecx+4]; ..minss..; movss [ecx+4]`), so the two tail blocks are the same two-statement
form as the blocks above (`m_04 = m_04 + dt * 2.0f; m_04 = MinF(m_04, t);`), not `MinF(m_04 + step, t)`
(79 with a `step` local after the t block, 49 before it); `dt * 2.0f` written out in the four statements
(38) and mph read first (33) give the game's XMM homes (mph XMM3, lo XMM5, hi XMM2, zero XMM4, 2.0 XMM6).
Left: the flag byte in DL (game AL), and three adds where the game loads the member and adds the register
(`movss xmm2,[ecx+4]` reused from the compare, m_08 loaded above the branch, `m_pending + dt`) while ours
copies the register and adds the member. Lead, not kept (implausible): reading the flag as
`*(int *)(state + 0x1033) & 0xFF` gives all three adds (21, only AL/DL and m_pending left), so the operand
roles follow something early in the function, not the tail's source. Tried, no change (33): flag as bool /
unsigned char / `!= 0` / int local / struct member / state pointer local / forceinline accessors returning
bool, char, int, unsigned; `+=` forms; `dt * 2.0f + m_04`; `m_pending += dt`, `dt + m_pending`, a local.
Worse: `== true` (51), `float cur = m_04` locals (49), `dt *= 2.0f` (79), one `top` local for +0x13D4 (206).
Per-frame blur/flame animation of the boost bar (called from CBoostBar::Update): eases the
flame strength and the three blur blend factors (m_04, m_08, m_0c, m_10, m_20) from the boost
state and the car's speed (in mph).

f20a: the flag is tested twice (VC threads the second test away); as a char local it lives in AL.

`float pending = m_pending;`
f20a: read into a local, then stepped (esc592): the game loads the member and adds dt's register

## 0x00179FD0 SetupBoostFx

FUNCTION: 0x00179fd0 (esc302 MATCH: the neutral block writes the blur scales and the fade pair through
pointer locals (`scale`, `fade`, as ComputeBoostFx's head does), which keeps the stores in source order;
plain field stores let the scheduler hoist m_18 above m_10/m_14 (13-17))
Boost blur parameters for a racer: the live values while the racer is boosting (or its player
flow is in the right state), the neutral ones otherwise.

esc696: the game's 4-byte pad (`sub esp,0xc`) in the whole-program link: an 8-aligned object of its own
(deleted). ComputeBoostFx's alone leaves this function NEED-only, and its `and esp,-8` callers
(0x1A6A0, 0x1AD00, 0x20B30) did not align for it there (the harness driver's provider hid that).

`fx->m_58 = racer->progress.boostBar.m_08 * 0.399999976f + 0.5f;`
game 0x3B1844 = 0x3ECCCCCC (esc308)
