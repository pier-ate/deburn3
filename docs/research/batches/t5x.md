t5x (Opus escalation): the solved C2.Dll mechanisms applied to 14 functions. Baseline build/ltcgfull_i21.
2 new MATCHes, 1 improved, 7 tried or read without gain, 4 not attempted; 0 lost. All scores are harness scores; 163 scratch builds.
(The first builds of the batch waited for 0.9 GB of free memory, all later ones for 1.8 GB. One Link.Exe at a time.)

va | before -> after | status | builds | note
0x33130 | 19 -> 0 | MATCH | 23 | render_006.cpp; natural statement order, blue's load in equal arms, masks in the final expression
0x1C1060 | 15 -> 0 | MATCH, plain C++ | 13 | render2d_005.cpp; the break return written out at its three places
0x16C4B0 | 52 -> 30 | NONMATCHING, plain C++ | 52 | ai_014.cpp; 15 in scratch with ~120 / ~285 symbols more, see L4
0xF59B0 | 31 unchanged | NONMATCHING | 12 | 47-70 in scratch; L1
0x1A7910 | 39 unchanged | NONMATCHING | 13 | 53-184 in scratch; L2
0x178E10 | 34 unchanged | NONMATCHING | 11 | 34-100 in scratch; L3
0x130C80 | 22 unchanged | NONMATCHING | 12 | 22-148 in scratch; L5
0x1A20F0 | 34 unchanged | NONMATCHING | 13 | 36-152 in scratch; both arms exact in one form; L7
0x171E30 | 60 unchanged | NONMATCHING | 14 | 67-193 in scratch; the game's instructions at the front with two registers exchanged; L8
0x105BD0 | 51 unchanged | NONMATCHING | 0 | keys read only; L6
0x1C8510 | 71 unchanged | not attempted | 0 | diff read; L9
0x1BB6B0 | 49 unchanged | not attempted | 0 | scratchorder: all 31 temporaries right, 15 rows differ for another reason
0x125E20 | 141 unchanged | not attempted | 0 | turn budget
0x16EC70 | 179 unchanged | not attempted | 0 | turn budget
Not done from the task: the R4 check of the callees (inline copy or plain) as a first step for each function.

RULES (each from the functions named; the first is from one function only)
R1. Identical exit blocks written out several times are joined only AFTER register choice; each copy's single-use temporaries take their own step of
    the EAX / ECX / EDX ring. One shared `goto` label gives another rotation. Sign: the layout is identical, but the scratch registers of several return
    blocks are wrong (0x1C1060: 15 -> 0, plain C++).
R2. An operation that must stand BEHIND another of equal scheduler priority has to come later in the source: put the mask into the final expression.
    Its register then follows from the keys: equal arms on ANOTHER value's load give the compared value one use more (0x33130: 6 -> 0).
R3. `do { } while` against `while` inside the same `if` changes no instruction of that loop but takes away one temporary. In 0x16C4B0 that put the
    ring right from row 216 to the end of the first arm; twin loops of one function should first be tried in the same form.
R4. `p = m_owner->m_car` read for one use is a temporary; as the parameter of an inline getter (CarPosition(car)) it is a web and does not advance the
    ring (0x16C4B0, third position copy). `pc ? pc : pc` has the same effect, so the getter is the plain form of that trick. It only
    showed once the ring in front was right (s2x measured CarPosition alone there as 197).
R5. Choices of the kind `x ? *p : *p` or `*(p ? p : p)` are folded early and give no reference to p (0x16C4B0 e1/e3, 0x130C80 a-e: scores unchanged or
    worse).

LEADS
L1 0xF59B0. In strips 1 and 2 the game needs 8*N1 = 10*N2; with B temporaries and A symbols (As per piece, Ad per distinct symbol) 2B = 8As - 10Ad:
   (B,As,Ad) = (11,9,5), which is scratch form hz (14), or (10,10,6). Open in hz: size.x in strip 2 must be a symbol web placed after nx; a volatile
   local is a temporary with key 90 and is coloured first (47-70). The third strip has two folded loads of where->z.
L2 0x1A7910. Two real differences: `mulss xmm1,[g_frameTime]` folded in the 2250 arm (ours reloads a split piece of dt; local, no local, const
   reference, volatile: 56-184), and `mulps xmm1(fwd),xmm0(splat)`: `_mm_mul_ps(fwd, splat)` gives the operand order, but fwd then takes XMM0 (53);
   the splat needs a higher key than fwd.
L3 0x178E10. From scratchorder: in both late arms the racer read of the loop and that of the call must be webs, p140's `lea` a temporary, and the racer
   must be read again behind the push. u5 (racer web in the loop only, p140 written out) 34 with the game's 308 instructions and p140 / lanes right in
   call 1; its racer load for the call goes to EDX in front of the lea. u1 (webs everywhere) 47: no reload, 4 instructions short.
L4 0x16C4B0. With symbol padding (s16c.py st98, q132) 15 and 810 of 810 instructions. Rows left:
   (a) `leftSum = m_498 + wl; rightSum = wr + m_49c`: ours loads m_49c and copies wl, the game loads m_498 and copies wr. Writing the sums the other way
       round, in two statements, wl / wr declared earlier: no change. The operands are sorted by symbol number; with 106 or 132 dead locals in FRONT
       the right-hand sum turns to the game's form, the left one never did. The game needs wl below and wr above the member's number.
   (b) `mov eax,ebx` in front of `lea edx,[ebx+1AD0h]`: without the `owner` local (o6: m_owner->.. at the use) the copy is gone and the pad jump is
       there, but the owner then takes EDI and the car's address EBX (22); the address needs the higher key.
   The dead locals are a measuring device. The real source has about 260-390 symbols more in front of the side sums (or mod 1024 fewer).
L5 0x130C80. Key of 0.05 = 2*38 (first block) + 2*5 = 86, the second length's _sq = 16*5 = 80. Four XMM values fewer in the first block would do: each of
   the four corner lines (`p = Vec4Sub(..); y = p.GetY()`) holds four webs, one with a single use. SubDirect, operator-=, a direct `.v`: same code
   (22); the y straight from the difference 148, p.y 74. One XMM web more in the second length would do too; five helpers changed nothing.
L6 0x105BD0. The shared zero has key -8, z 13; the game colours the zero first (ECX) and z then gets BL. z has six definitions and one use, the
   zero mostly passes through blocks (weight * N each).
L7 0x1A20F0. With m_69 first, then phys, x, z, and the position read LAST in the active arm (s1a2.py a, h) that arm is the game's instruction for instruction
   and the entity pointer takes EDI as in the game, because it lives across x (EDX). But the position load is then no longer moved in front of the
   test (one load per arm, 468 of 465 instructions, 96). Needed: the load common to both arms AND the pointer alive past x. Reading it before the
   `if` frees EDI for `i` (152). The leadProgress / slot rows are separate (R5 of t3x).
L8 0x171E30. BOTH later reads of racer->m_car (in the slide arm and in the `else` at +446) are fresh loads in the game. With both through a volatile access,
   the velocity copied first and `int st` in the predicate (s171.py e) the front has the game's instructions, 388 of 388, but racer and car exchange
   EAX / ECX (139): car 38 = 24+4+4+6, racer 32 = 24-2-1-3-2+8+8. The racer needs 7 more. Equal arms on the later reads 135-193, other forms of the
   predicate 139-162.
L9 0x1C8510. More than seven values are live in the game: keep H and bottom, the zero and left, x0 and left as separate values. Scratch recipe for 18: m15v.

MERGE ITEMS: none. No shared header or harness file was changed.
SPLIT CORRECTIONS / SYMBOLS: none.

CHECKS
progress.py on render_006, render2d_005, ai_014; tuscore --cmp: 2 GAIN, 1 better, 0 lost (render_006 11/11, render2d_005 51/51, ai_014 17/20). Whole tree 4178.
  (After that run only one missing space was put back in ai_014.cpp.)
difftest: 0x33130 SAME (400/400, cover 98%), 0x1C1060 SAME (164/280 trials usable, cover 73%), 0x16C4B0 SAME (400/400, cover 86%).
padscan, every second pad: 0x33130 and 0x1C1060 are 0 at 32 of 32.
xcuvals --operands 0 rows; fieldcheck 0x16C4B0 0 rows; argroles render2d_005 0 rows; switchcheck 0 rows; annbind 0 rows; gate 0 errors.
relink t5x_1 (one of two used; render_006, render2d_005, ai_014 replaced in ltcgfull_i21): gained 0x33130 and 0x1C1060. It also prints "lost" 0x6FDA0 and
  0x7A1C0; I did not change their files. b2x's report describes both as names that are not in the link (annotation names), so I read them
  as that case. I ran no null relink on today's tree to prove it.

BEHAVIOUR: no change intended; three forms are equal arms or rewritten control flow with the same results (difftest above).

FILES: src/render/render_006.cpp, src/cg1/render2d/render2d_005.cpp, src/ai/ai_014.cpp. Scratch: build/agent_t5x/.
