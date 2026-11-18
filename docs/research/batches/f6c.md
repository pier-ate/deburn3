# f6c: two offline-frontend near misses + the g_k3A1248 statement lead

Fable escalation, 2026-11-19. Harness scores (tools/tuscore.py --save/--cmp per TU, each TU rebuilt with
`progress.py --no-map <tu>`); no ltcgfull, no permuter. 1 MATCH, 0 lost; 4 of 5 functions improved.

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x7B970 OpenClassMenu7B970 (screens_015.cpp) | 747 | 16 -> 0 | MATCH | ~115 variants | items 0-2 through their own `CMenuItem *` locals (`items`, `second`, `third`) |
| 0x84570 Func_84570 (C_vt_003ABED4.cpp) | 805 | 17 -> 4 | NONMATCHING | ~50 variants | stand-in value=ECX (17 -> 16), line break through a two-parameter inline append (16 -> 4); left: one ECX/EDX swap (4 `!r` rows) in the empty-row arm |
| 0xE8BC0 Func_E8BC0 (C_vt_003AB500.cpp) | 3361 | 405 -> 387 | NONMATCHING | 3 builds | `angle *= g_k3A1248;` as its own statement at both Cos sites (-10 pulse site, -8 g_feRowFadeB site) |
| 0xE3B70 DrawFeRowText (C_vt_003AB500.cpp) | 787 | 89 -> 89 | NONMATCHING | 1 build | the split is neutral (its diff is in the CVec2 grow/pos arithmetic after the Cos, not at the multiply); not kept |
| 0xC6720 CB3GlobeComponent::Slot0 (C_vt_003AB530.cpp) | 5025 | 2198 -> 2194 | NONMATCHING | 5 builds | split kept at the turning blend (`m_60 * 720`); the other four Cos sites measured neutral one by one, not kept |

## What worked

### 0x7B970: pointer locals per menu item move the Setup leas (16 -> MATCH)

The open problem since esc515/esc616/esc618 was the pair of leas for Setup's `&screen->list` / `screen->items`
arguments (registers swapped, emitted too early) and the `list.pos` copy register. Three steps:

1. `CMenuItem *items = screen->items;` used for item 0 and passed to Setup (the form of the matched twins
   0x85170 / 0x85440): the pos copy goes to AX, list to ECX, items to EAX as in the game, and item 0 stores
   highlight before enabled in plain source order, so esc616's `bool *` slots are gone (16 -> 14 -> 12).
2. `CMenuItem *third = &screen->items[2];` for item 2: the list lea lands in the game's place (12 -> 8).
3. `CMenuItem *second = &screen->items[1];` for item 1: the items lea lands too (8 -> MATCH).

Observations (harness variants, all on screens_015):
- The lea is where the pointer becomes register-resident: any `items[k]` access written after that point uses
  `[eax+..]`, earlier ones fold to `[esi+..]`. The game's later stores use ESI, so items 3-7 are
  `screen->items[k]` (64 masks of items[k] vs screen->items[k] for items 2-7: none better than all-screen).
- Each extra pointer LOCAL defined from `screen` moves the leas later; `items[1]` / `items + 1` (derived from the
  first pointer) does not (8). Every item through its own `&screen->items[k]` pointer also matches; pointers for
  items 3/4 without `second` do not (8).
- Neutral: count/pos through their own pointers, a CFeListPos* local (with or without passing it to Setup).

Follow-up for the same shape: 0x7BE00 C_vt_003ABEE4::Activate (52, esc618: "same list/items lea pair, same
cause"), not in this batch's TUs. Try `items` local + `&screen->items[k]`-style pointer locals for the first items.

### 0x84570 (17 -> 4)

- Harness: the IntToWStr stand-in (harness/frontend/screens/C_vt_003ABED4.widgets.cpp) rewritten in the shape of
  C_vt_003AB500.stubs.cpp's (dst stored to a sink first, a global shifted by value, value stored): dst=EAX,
  value=ECX like the game's 0x1B2EF0. The shift alone (`x >> value` into dst[0], esc411's attempt, re-tried on
  the esc514 COMDAT form) still sends all other arguments to the stack (30).
- Source: AppendLineBreak now forwards to a TU-local `static __forceinline void WStrCatInline(UTF16 *s, const
  UTF16 *src)` with g_lineBreak passed in. The game sets the source up before the destination copy
  (`mov ecx,0x3EAFE0; mov eax,edi`); the `src` local inside the helper gave the opposite order at both sites.
  A `UTF16 *d = s` copy after the src local gives the same 4; (src, s) parameter order and a for-header init do not.
- Left (4): in the empty-row arm the game reloads the row-slot pointer into EDX and line2 into ECX, ours the
  other way round. ~45 forms listed in the FUNCTION note did not move it.

### g_k3A1248 lead (RULES f5)

Measured per site, kept only where the score fell:
- 0xE8BC0: both `Cos(x * 360.0f * g_k3A1248)` sites gain (405 -> 395 -> 387).
- 0xC6720: 1 of 5 sites gains (`Cos(m_60 * 720.0f * g_k3A1248)`, -4); `(x * 180 + 180) * g_k3A1248` sites
  (a sum times the constant) and the `frac * 360 * k` site are neutral.
- 0xE3B70: neutral.
So the lever applies to `a * LITERAL * g_k3A1248` products, not reliably; it never cost anything here.

## Helper calls added / removed (for the full-link check)

- src/frontend/screens/C_vt_003ABED4.cpp: new TU-local `static __forceinline WStrCatInline` (expanded inline at
  AppendLineBreak's two sites in 0x84570; no out-of-line copy, no new call instruction; the calls to
  WStrCat 0x1B2E60 / WStrCpy / IntToWStr are unchanged).
- No other change adds or removes a call. screens_015 and the widget TUs only changed local variables.

## Rule candidates (merge items; RULES.md / ltcg-matching.md not edited)

- (f6) Menu set-up functions that pass `&screen->list, items` to CB3VSelectComponent::Setup 0xF0EA0: the two
  argument leas sit where the pointers become register-resident, and each `CMenuItem *` local defined from the
  screen (`items`, `second = &screen->items[1]`, `third = ..`) moves them one step later; an `items` local also
  fixes the pos-copy / list / items registers (0x7B970 16 -> MATCH; twins 0x85170, 0x85440). Lead: 0x7BE00.
- (f6) An inlined string append whose source is a global: pass the global as a parameter of the inline
  (`WStrCatInline(s, g_lineBreak)`), do not read it into a local inside the helper (0x84570 16 -> 4).
- (f6) IntToWStr stand-in for a TU whose only caller is aligned: the C_vt_003AB500.stubs.cpp shape gives
  value=ECX where the shift-count leaf (common/inttowstr_leaf.h) sends it to the stack (0x84570).
- (f6) The f5 `angle *= g_k3A1248;` split: gains on `a * literal * g_k3A1248` (0xE8BC0 -18, 0xC6720 -4), neutral
  on `(a * literal + literal) * g_k3A1248` and in 0xE3B70; measure per site.

## Files changed

- src/frontend/screens/screens_015.cpp (0x7B970 body + note)
- src/frontend/screens/C_vt_003ABED4.cpp (WStrCatInline helper, AppendLineBreak, 0x84570 note)
- harness/frontend/screens/C_vt_003ABED4.widgets.cpp (IntToWStr stand-in + g_iwSink)
- src/frontend/widgets/C_vt_003AB500.cpp (two angle statements in 0xE8BC0)
- src/frontend/widgets/C_vt_003AB530.cpp (one angle statement in 0xC6720 + note)

No shared header touched, no symbols.csv rows, no split corrections. Behaviour unchanged everywhere.
Per-TU tuscore --cmp against the start: ABED4 7/12 (0 lost), screens_015 1/1 (+1), AB500 48/61 (0 lost),
AB530 3/5 (0 lost). The coordinator still has to run the full progress / ltcgfull.

## Follow-ups

- 0x7BE00 (C_vt_003ABEE4.cpp) with the 0x7B970 recipe.
- 0x84570's last swap: untried are the driver side (how 0x84570's callers are set up) and a permuter run from the
  new score-4 base.
- Scratch: build/agent_f6c/ holds only the variant generator scripts and the start-score json files.
