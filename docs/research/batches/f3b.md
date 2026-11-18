# f3b: offline frontend widget near misses (2026-11-18)

Finishing round on four near misses of src/frontend/widgets. 1 MATCH / 4 attempted / 4 assigned, 0 lost
(tools/tuscore.py --cmp against a baseline of each of the four TUs: only 0xB6ED0 changed).

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0xB6ED0 | 190 | 6 -> 0 | MATCH | 132 variants | CFeTallySprite::Setup (widgets_002.cpp): all five tail stores through ONE typed pointer to the sprite's +0x20 block |
| 0xBA6A0 | 699 | 6 -> 6 | NONMATCHING | ~90 variants | CB3BackgroundComponent::Slot0: `xorps xmm1,xmm1` (game) vs `movaps xmm1,xmm0` (ours) after the LoadMovie / StreamReady join |
| 0xC21F0 | 363 | 6 -> 6 | NONMATCHING | 11 variants | CB3ChatDisplayComponent::Func_C21F0: cursor / g_fontSmall load order at the inner loop head |
| 0xED530 | 324 | 4 -> 4 | NONMATCHING | 24 variants | DrawFeIconRow: s at [esp+0x10] (game) vs [esp+0x20] |

## What worked

**0xB6ED0 (6 -> MATCH).** The remaining row was `mov [eax+0x20],edx` (the first caller word) emitted before
`xor cl,cl` where the game has it after. Statement order is not the lever: all 120 permutations of the five tail
statements (x, y, time, state, flags) on the old form score >= 6, and only the existing order scores 6. The lever is
the ACCESS PATH: the old source wrote x/y through an int-pair pointer and time / mode / kind through the sprite's own
members (`*(float *)&m_28`, `mode`, `kind`). Writing all five through one pointer to a struct that describes the
whole +0x20 block gives the game's order:

    STallyData *d = (STallyData *)&invSize;     // { int x, y; float time; unsigned char state, flags; }
    d->x = invX;  d->y = invY;  d->time = 0.0f;  d->state = 0;  d->flags = 0;

`bool` state/flags members match too. STallyData is TU-local (next to STallyAnim, which describes the same bytes for
the row play-out with a bitfield flag). No helper call was added or removed (the struct has no member functions).

## New matching rule (proposed RULES line)

- (f3b) A run of constant / parameter stores into one sub-block of an object whose only difference is the position
  of a zero-register set-up (`xor cl,cl`) among the stores: write EVERY store of the run through one pointer to a
  struct typed for that block, not some through a punned pointer and the rest through the owner's members
  (CFeTallySprite::Setup 0xB6ED0 6 -> MATCH; 120 statement-order permutations of the mixed form never got below 6).
  Extends esc573's "int-pair pointer" (8 -> 6) to the whole block.

## What did not move (details are in each FUNCTION note)

**0xBA6A0.** A 63-variant grid over which of the six m_fade accesses go through the reference local shows the
trade-off exactly: the game's field-first operand order in `f * g_fe_56FDCC` and `f + dt` needs BOTH the multiply
and the add through the reference, and the add through the reference is what merges the stored zero with the compare
zero (movaps instead of the second xorps). With the add plain the xorps is right and both operand orders are wrong
(8). Negative results worth keeping:
- A real `float` parameter (tested with a pinned thiscall helper `CBgF::Slot0F(float)` called from Slot0) does NOT
  give the field-first order with plain `m_fade += dt` (14), and the movaps appears there too. So the tree-wide
  `Slot0(int arg)` + `*(float *)&arg` declaration is not what causes these rows; no reason to change it.
- The zero's spelling (0, 0.0, static const, inline setter), a sub-struct pointer, the level in a local: all 6.

**0xC21F0.** Eleven more structural forms, all 6 or worse. The game's other FeWrapLine site in the same TU
(0xC2162, in MATCHing 0xC1ED0) loads the font first with the same source expression, so the order follows from the
loop-head context, not from the call expression. Note for readability: dropping the `from` copy (reading `cursor`
directly after the call) scores the same 6; not applied (no gain).

**0xED530.** Read with w6a's rule (highest IL reference count = lowest address) the game's frame says: s > at > an
unused 8-byte object > p, i.e. the game has a FOURTH stack object that is dead in the final code, and s is read more
often than at. Ours has three objects and bottom padding, with s below at in count. s stays at 0x20 even when it is
not the aligned object (t aligned, s plain: still 4 rows), so the alignment attribute is not what places it.
None of 24 forms produced the fourth object. CVec2 is `__declspec(align(8))`, so by-value helper parameters do not
compile (C2719).

## Merge items

- docs/RULES.md: the (f3b) line above.
- docs/research/ltcg-matching.md: optional short section "f3b: one typed pointer for a block of stores" with the
  0xB6ED0 evidence (120 permutations vs the access-path change).
- No shared header changed. Candidate for a header owner: CFeSpriteDef's +0x20..+0x2D bytes are used by the tally as
  { int, int, float time, byte state, byte flags } (STallyData / STallyAnim in widgets_002.cpp); a union member in
  include/frontend/feicons.h would remove the cast.
- No symbols.csv rows (no new addresses).

## Helper calls added or removed

None. (0xB6ED0's change adds a struct type only.)

## Files changed

- src/frontend/widgets/widgets_002.cpp: STallyData, CFeTallySprite::Setup body + note (MATCH).
- src/frontend/widgets/C_vt_003AB4F0.cpp, C_vt_003AB540.cpp, widgets_008.cpp: FUNCTION notes only.

## Follow-ups

- Apply the (f3b) rule to other sprite set-up functions whose diff is a single moved store next to a zero-register
  set-up (storescan.py --mode moved / intfloat rows in frontend TUs).
- 0xBA6A0: the open question is a source form that loads the field first in a commutative float op without a
  pointer/reference local; the grid shows the reference is the only known lever and it has the zero-merge side effect.
- 0xED530: find what the fourth (dead) stack object is; a slotrefs.py comparison cannot see it because it has no
  final references.
