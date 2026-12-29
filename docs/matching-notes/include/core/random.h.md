# Matching notes: include/core/random.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The integer step. Canonical form for EVERY copy of the generator step (inlined or not): the
rotate-add in one statement, then `a += b` as its own statement, then `b += a`. The game's 45
inlined copies on global generators all load `movsx [a+2]` first and add b last
((a<<16)+hi, then +b); the one-expression `(a<<16)+(a>>16)+b` is reassociated by VC7.1
into hi+((a<<16)+b) (b loaded first). On a register-homed `this` (0x15510, 0x48760) both
forms give the same code. A (short) cast on the high half changes nothing. See
docs/research/ltcg-matching.md "CRandom step".
RandPointInRange 0x0017E600 / RandVec4InRange 0x0017E6E0 (below): free functions in the game,
called directly (no member wrapper: esc179).

0x0017E600 (fx/effectsmanager.cpp, p103_phys): range->base + range->scale * (three steps scaled to [0,1)).
rng=ECX, return slot=EAX, range on the stack, ret 4. A free function, not a CRandom member (esc101): all 25
game call sites set up `mov ecx,rng` BEFORE `lea eax,[slot]`; a member function's hidden return slot comes
after `this` and was set up first at every site (ours 25/25 reversed). As a free function the return slot
is the first parameter and is set up last, as in the game.
__stdcall keeps the member's callee-pop `ret 4` (only range stays on the stack).

`CVec4 __stdcall RandPointInRange(CRandom *rng, const SFxRandRange *MATCH_VOLATILE range);`
MATCH_VOLATILE: range read from its slot late (esc104; plain loses MATCH 0x17E600)

`CVec4 __stdcall RandVec4InRange(CRandom *rng, const SFxRandRange *MATCH_VOLATILE range);`
MATCH_VOLATILE: as RandPointInRange (plain loses MATCH 0x17E6E0)


Call them directly, never through an inline wrapper (esc179). The game reads a temporary or assigned
result through the returned pointer (`call; movaps xmm,[eax]`, 28 of 31 sites); through an inlined
`return RandPointInRange(this, r);` wrapper the compiler knows the result sits in the slot and reads the
slot instead (0 of 31). Write `x = RandPointInRange(rng, &r);` (CVec4::operator= copies from [eax]) where the
game reads [eax], and `CVec4 x = RandPointInRange(rng, &r);` (built in place) where it reads the slot
(0x181F56, 0x189FCF, 0x18AE1D).
