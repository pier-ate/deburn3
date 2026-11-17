# w9c: Func_DE220 0xDE220 (main), Func_D8530 0xD8530 (backup), frontend/widgets/C_vt_003AB4D0.cpp

Result: 0 MATCH, 0 lost (tools/tuscore.py --cmp: 2 changed, 0 gained, 0 lost; 0xE0250 / 0xE1CA0 untouched, scores 30 / 20 as before).
Harness-only evidence; no full-link claim. About 112 tool calls.

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0xDE220 | 5249 | NONMATCHING | 1537 -> 387 | insns 965 -> 1072 (game 1073); frame slots now the game's |
| 0xD8530 | 4601 | NONMATCHING | 1401 -> 1248 | tail is the game's; no stores missing (checked) |

## 0xDE220 (Func_DE220, per-frame intro of the picker): what changed structurally

First check (w6b): no missing stores; the 108-instruction shortfall (965 vs 1073) was per-call constructions, see 1.

1. **Per-call SetImage locals.** The game builds pivot, size, pos and colour right before each of the 8 SetImage
   calls and homes them in per-call slots (case 4's two calls use different slots for them). A function-scope
   `pivot/size/pos` (the old draft) emits them once at the top. Now two `static __forceinline` helpers
   (SetBackdrop(spr, tex, uv0, uv1, a) and SetBackdropFade for the (1,1,1,fade) colour of case 4's second call), each with
   block locals. 1537 -> 1243.
2. **Declaration order inside the helper decides the store order before the call**: game = colour x,y,z,w (per
   component, ascending; a chained `a = b = c = d` stores right to left, w4a), size, pivot, pos. Declare
   `CVec4 colour` first, then `size`, `pivot`, `pos`. 503 -> 387.
3. **ZoomUV operator temporaries.** The game's odd double store/copy of the product (`[uv1]=xmm3; edx=[uv1]; [tmp]=edx;
   xmm0=[tmp]`) is each `c * s` being an rvalue temporary of its own expression (operator* local r -> hidden return
   copy T -> consumed by `c - T` / `T + c`): the product register is CSE'd but r/T are built twice. Source:
   `uv0 = c - c * s; uv1 = c * s + c;` (a named `half` local: 1167, `uv1 = c*s; uv0 = c - uv1; uv1 = uv1 + c`: 1243). 1243 -> 666.
4. **Frame order uv0 (0x10) < uv1 (0x18)**: with `c` read from uv1 itself, uv1 has more references than uv0 and takes the lower
   slot (w6a). Reading c from a separate function-scope `centre` local (the g_feIconUVs[0].uv1 * 0.5 half rectangle;
   uv0/uv1 are then write-only outputs) gives the game's order. 666 -> 503.

Tried and rejected: function-scope pivot/size/pos; named `half`; one `CFeUVRect uv` struct for uv0/uv1 (frame slot 0x38,
1036); one shared function-scope `CVec4 c` for every SetSpriteColour (frame 0x48 -> 0x58, 912); per-helper temp colour in
the first 11 blanking stores (898; the block-scope shared `c` there matches); `int texA/texB` before `centre` (476).

Left (387): (a) the game keeps the merged `jb; mov [esi+0x21C],N; pop..ret` tail in the EARLIER case (1 / 5 / 7) and
jumps back to it from the later one (2 / 6 / 8); ours merges the other way, so every later case body is a forward jmp
(the largest remaining block of rows, three places); (b) the first ZoomUV's r temporaries at 8/0xc where the game has
0x10/0x14 (slot sharing with uv0); (c) the `m_region * 8` index load is scheduled earlier in the game; (d) a few
`movaps t,c; mulss t,s` vs `movaps t,s; mulss t,c` register-role ties (case 3).

## 0xD8530 (Func_D8530, open the picker for a page)

- Store audit (this-field stores, game vs ours): equal except the `SUiItemList` fields at 0x294..0x2A0 which the
  game writes through `this` (ours through the `list` pointer): no missing or wrong stores.
- Tail: the game lays it out `if (kind == 0) { DA0B0; stores; switch (b) {0,2 / 1} } else { DAED0; E0CA0; 0x8E4 = 3;
  switch (b) with three separate arms }`; ours was `if (kind != 0) ..; if (kind == 0) switch else if-chain`. Rewritten as the
  game's: 1401 -> 1248.
- Left: the game pushes ESI/EDI after the first block's stores (`sub esp,0x58; ...; push esi; push edi`), ours at entry (the
  anyVeh/anyEvent byte slots follow); the PickAlloc inline expansions and the unrolled tile/bar loops (the game's bar loop
  addresses `[ecx-4]`, ours `[ecx]`; register pressure differs); not attempted further.

## New rule (proposed RULES.md line)

- (w9c) A by-value-returning operator used inside another expression is built twice when the expression repeats it: the
  game's `uv0 = c - c * s; uv1 = c * s + c` keeps one CSE'd multiply but stores r and its return copy T for each use
  (0xDE220 1243 -> 666; the named-local form `half = c * s` and the statement-split form both score worse). Per-call helper
  locals declared colour-first (`colour`, `size`, `pivot`, `pos`) reproduce the game's pre-call store order (503 -> 387). A source
  value that is both read (as `c`) and written (as output) takes the lower slot by reference count: read `c` from a separate
  local so the outputs rank by their own references (0xDE220 uv0 0x10 / uv1 0x18).

## Merge items

- None for shared headers. Candidate for a cheap batch agent: the same per-call helper form (block-scope SetImage locals,
  colour first) in the other SetImage callers of this TU (0xDC3E0 / 0xDB4E0 / 0xD6D20 region) if their diffs show the
  `pivot/size/pos` stores at function top.

## Files changed

- src/frontend/widgets/C_vt_003AB4D0.cpp only: ZoomUV, SetBackdrop, SetBackdropFade (new, static forceinline), Func_DE220 body,
  Func_D8530's kind/switch tail, both NONMATCHING annotations.
- No harness changes. Scratch build/agent_w9c removed.

## Follow-ups

- 0xDE220: the cross-jump direction (a) is the biggest remaining item; try permuter on a cut-down copy of cases 1/2 to learn
  what flips VC's tail merging, then apply to cases 5/6 and 7/8.
- 0xD8530: late ESI/EDI push + PickAlloc/loop pointer homes.

## proposed config/symbols.csv rows

None.
