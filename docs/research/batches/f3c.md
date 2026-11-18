# f3c: offline front-end near misses

2 MATCH of 5 assigned (5 attempted), 0 lost. Measured per TU with `tools/progress.py <tu>` and
`tools/tuscore.py --save/--cmp` (before files in build/agent_f3c/). No ltcgfull, no permuter.

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x89A20 C_vt_003ABF7C::Slot0 | 585 | 7 -> 0 | MATCH | 13 | the up and down moves share ONE `m_68 = m_0c; return` tail |
| 0xF68E0 CFeSprite::SetText | 597 | 6 -> 0 | MATCH | 6 | the two reciprocals stored through one `float *inv = &t->invX` pointer |
| 0xF2010 InitFeGlyphUvs | 290 | 6 -> 6 | NONMATCHING | 10 | prologue `push esi` one row late; nothing moved it |
| 0x84CF0 ApplySoundtrackFlags | 216 | 8 -> 8 | NONMATCHING | 19 | screen/mode ECX/EAX tie in the tail; nothing moved it |
| 0x84B10 SelectSoundtrack | 140 | 4 -> 4 | NONMATCHING | 3 | the game's dead spill of m_9B8; a never-read copy is deleted |

TU totals: screens_027 3/5 -> 4/5, render_004 0/6 -> 1/6, render_001 2/5 (unchanged), C_vt_003ABED4 7/12 (unchanged).

## What worked

### 0x89A20: one shared tail behind `a && Prev() || b && Next()`

The only difference was in the down-move arm: the game has `inc edx; mov [eax+0xc], dx; movzx edx, dx;
mov [eax+0x68], edx`, ours had `movzx ecx, dx` before the word store and stored ECX. esc324/esc573 classed it as
a scheduler/regalloc tie. The up-move arm (inlined CFeListPos::Prev + `m_68 = m_0c`) always matched, and a
Next helper with its own `m_68 = m_0c; return` tail gave exactly the row-local code (7).

The source that matches has one tail for both moves:

    CFeListPos *list = (CFeListPos *)&view->m_0c;
    if ((pad[0x28] && ChoiceListPrev(list)) || (pad[0x34] && ChoiceListNext(list))) {
        view->m_68 = view->m_0c;
        return;
    }

The compiler duplicates the small `store; pop; ret` tail into both arms (the game has two copies, at 0x89B78 and
0x89BA1). The reload of m_0c is then a real load at the merge point while the arms are optimised, and the stored
row is forwarded into it only after the duplication, which leaves the zero extension after the word store in
the same register. Also tried and equal to the old 7: `<` polarity in the helper, `else if` between the arms,
the list pointer form without a helper. Worse (18-20): `l->pos = p + 1`, `++l->pos`, `m_0c++` in line,
`row += 1` (all give `lea ecx, [edx+1]` or a CSE with the compare's row + 1). A bool `moved` set by the two
helpers and tested once also matches (not kept: the `||` form is shorter).

Helper calls: adds a TU-local `static inline ChoiceListNext` (CFeListPos::Next 0xCBDC0's body, as
ChoiceListPrev already does for Prev). It is expanded in line: no call to 0xCBDC0 or 0xCBDA0 is added or
removed (the game's Slot0 calls neither).

### 0xF68E0: a pair pointer for the two reciprocals

Left from esc684: the game stores text (`mov [ebx+0x20], esi`) before the two divss and loads `lea ecx, [one]`
after them; ours had the lea first and the text store after the divisions. With

    t->text = text;
    float *inv = &t->invX;
    inv[0] = 1.0f / sx;
    inv[1] = 1.0f / height;
    t->invWidth = invW;

the block comes out in the game's order. This is the storescan "named pointer for the member" lever
(RULES esc612/esc613, f2 "two stores through ONE slot pointer"), here for two float stores next to an int store.
No better: text stored before Place or through `this` (19), after the float stores (10-11), a named
`CVec2 size` passed to Place and read back (6). No helper call added or removed.

## What did not work

- 0xF2010 (game `xor eax,eax; push esi; xor ecx,ecx`, ours `xor eax,eax; xor ecx,ecx; push esi`): the esc631
  dead-tuple lever through constructors does not apply: rects of a local type with an empty inline constructor
  (both, either, declared before or after i) leave 6. Also 6: dst pointers taken before the loads, const CVec2
  references to the four tables. A plain `for` peels the loop (10 rows, hundreds of extra instructions in the
  variant build). esc633 already had AssignRef on i / i++ / the stores at 6. Still open: what puts the
  strength-reduced dst index's init below the push.
- 0x84CF0: 19 forms, listed in the FUNCTION note; none changed which of screen/mode gets EAX. The thiscall-ECX
  idea (the tail as an inline member of a screen subclass) does not move it either.
- 0x84B10: the game stores m_9B8 to the dead argument slot [esp+0x10] and never reads it. A copy into a
  one-pointer struct local, or a local whose address goes into an unused pointer, is deleted before code
  generation (20, as with no local).

## Rule (for docs/RULES.md and ltcg-matching.md; merge item)

- (f3c) **Two arms that end in the same statement: write the statement once.** When an `if (a && f())` arm and
  the following `if (b && g())` arm both end in the same store-and-return, and one of them matches while the
  other has a value extended or loaded one row early into a fresh register, write
  `if ((a && f()) || (b && g())) { tail; return; }`. VC7.1 duplicates the tail per arm after the arms are
  optimised, and forwards a stored value into the tail's reload only then. Evidence: Slot0 0x89A20 7 -> MATCH
  (game tails at 0x89B78 and 0x89BA1; tools/variants.py rows shared_or / shared_bool MATCH, else_if 7).
- (f3c) The pair-pointer store form (`float *inv = &t->invX; inv[0] = ..; inv[1] = ..;`) also fixes an INT store
  that sank below the float computations and an address `lea` that rose above them: SetText 0xF68E0 6 -> MATCH.

## Merge items

- docs/RULES.md: one (f3c) line from the rule above.
- docs/research/ltcg-matching.md: a short "f3c" section with the two cases (run tools/docsplit.py after).
- PROGRESS.md: f3c 2 MATCH, 0 lost.
- Full link: nothing here adds or removes a call to an out-of-line helper. ChoiceListNext is a new TU-local
  `static inline` in screens_027.cpp and is expanded in line in the harness build; check in ltcgfull that
  0x89A20 still has no call (the name is local to the TU, so it cannot collide with the CFeListPos::Next
  0xCBDC0 definition in frontend/widgets/C_vt_003AB5C0.cpp).
- No symbols.csv rows, no split corrections, no shared-header changes.

## Files changed

- src/frontend/screens/screens_027.cpp (Slot0 0x89A20: shared tail, ChoiceListNext helper, note)
- src/frontend/render/render_004.cpp (SetText 0xF68E0: pair pointer, note)
- src/frontend/render/render_001.cpp (note of 0xF2010 only)
- src/frontend/screens/C_vt_003ABED4.cpp (notes of 0x84B10 and 0x84CF0 only)

Scratch: build/agent_f3c/ (genvar.py builds a tools/variants.py file from a line range of the src function and a
file of alternatives; the *_alts.txt files hold every form tried). No harness file was touched.

## Follow-ups

- Look for other functions with two adjacent arms ending in identical `store; return` tails where one arm
  differs by an early movzx/load (the up/down, left/right list moves of the front-end screens are the likely
  ones: screens that inline CFeListPos::Prev and Next and then copy the row).
- 0x84B10: find a second example of a never-read spill of a re-read member before spending more on it.
