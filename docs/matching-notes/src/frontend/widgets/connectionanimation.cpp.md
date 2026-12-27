# Matching notes: src/frontend/widgets/connectionanimation.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000C2360 CB3ConnectionAnimationComponent::Init

esc645: the blend test reads the state through a reference. A plain `st == 1` (or `*sp == 1`,
`1 == st`, a bool local, a by-value predicate) lets VC propagate st == 1 into the then-block and fold
FE_B8_COL(st) to constant offsets; through `const int &` the compare stays opaque to that
propagation and the game's (st + 7) * 16 indexing survives.

## 0x000C24E0 FE_B8_STATE

FUNCTION: 0x000c24e0 ?Slot0@CB3ConnectionAnimationComponent@@UAEXH@Z (MATCH m5b 2 -> 0: the last loop's pp indexed from the counter. History: f6b 9 -> 2: the three lerp loops index the states (`FE_B8_STATE[i]`, i < 4) and walk only pp; a walked `sp` pointer is a source assignment that VC emits before the hoisted &zero, while the strength-reduced &STATE[i] is initialised after it as in the game. Left: the hoisted &zero temp is ECX, the game's EAX (2 rows; tried: i declared before pp, a new pp local, `int st` / `const CVec4 &from` / `const CVec4 *to` locals, `sp = &STATE[i]`, STATE[0] in a local, pp set above the if (21), pp += 2 in the body (4), Zero4() as the argument (89), walked sp + indexed sprites (18), `sp[i]` (75)). esc645 47 -> 9: the st == 1 fold is VC's equality propagation, cured by testing the state through IsLerpState(const int &) (see there; `st - 1 == 0` 20, `(short)st == 1` 16); left only the state==6 loop preheader: the game computes &zero into EAX and spills it before copying sp into ECX, ours copies sp first and builds &zero in EDX (tried: sp/pp order, CVec4 &/* views of zero, a branch-local or loop-local zero, new sp/pp locals, a const ref inside the loop: all 9; permuter 300 s: 9). Older notes: frame, structure, switch and all colour stores match; the game reloads *sp into ECX for the Max call (push ecx) so the case arms take EDX/EAX/ECX in rotation, we use EAX first; also the first lerp loop: the game keeps the state in ESI and computes (state+7)*16 at run time, we fold state==1 into constants (lea esi,[ebx+0x80]); tried: pointer-walk vs indexed, zero local sharing, local copy of *sp, int/unsigned state local in the lerp loop; esc343: the Max arg as `const int &b` in MaxOutOfLine (was a `short` copy: movsx; a plain int arg takes EAX) gives the game's `mov ecx,[edi]; push ecx` and the whole switch's EDX/EAX/ECX rotation (61 -> 47); the lerp loop still folds st == 1 (tried `*sp == 1` with *sp in the index: same; a one-case switch: 45 but `dec esi`, not kept); best score 47; esc380: vec4.h's stack-convention pin for the out-of-line Lerp (dead `__asm mov eax, a/b`) moved this function to 97: every local one slot lower (count [esp+0xc] vs the game's [esp+0x10]) on top of the st == 1 fold; `*sp == 1` with *sp in the index under the pin: 157; esc383: the pin is gone (out-of-line sites call LerpCall), back to 47; the st == 1 fold stays with `*sp == 1` in both (47), `switch (st) { case 1: }` (45: st loaded into ESI but `dec esi` and still folded), from/to references computed before the test (47))
f15a (2 kept, 24 more forms of the state==6 loop, all 2 unless noted): a new pointer for the loop, the blend factor /
the source colour / the state in a local, `i != 4`, unsigned i, i before pp, pp in the for header, `const CVec4 *z =
&zero` before the loop, a Lerp twin with pa declared first, a loop-local zero, a Cleared(zero) argument, from / to
reference locals, STATE[0] in a local; worse: chained zero stores 6, a walked sp 9 (either order), `zero = Zero4()`
79, a separate `if` instead of else-if 79, a switch on STATE[0] 151, `pp[0]->colour = pp[-1]->colour = Lerp()` 126,
indexed pp 41, a states pointer local 75. The &zero temp is dead after its spill, so EAX / ECX is a scratch tie.
Per-frame update: four sprite pairs follow a colour state machine (states 0..6 pick one of the
colour presets at +0x70, +0x10 apart; 5 and 6 also tint the second group of four pairs), stepping
every 0.2s; between steps the colours are lerped towards the next preset.
Field views of the update (offsets from the widget): sprites +0x10 (pairs; the second group of
four pairs starts at +0x30), colour states +0x50 (+0x60: their restart values), colour presets
+0x70 (16 bytes each), blend timer +0xe0.

## 0x000C28B0 CB3ConnectionAnimationComponent::Release

FUNCTION: 0x000c28b0 ?Release@CB3ConnectionAnimationComponent@@UAEXXZ (i4w 267 -> MATCH: FreeInline's null test in
the unlink; the class "esc640" had called source-invariant. spr[0] is read before the m_active store.)
Slot 1: frees the sprites (the first through the out-of-line FeFree, the rest inlined): the
first group on the widget's layer and the second group of eight on the one above it.
