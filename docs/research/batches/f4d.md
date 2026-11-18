# f4d: offline frontend near misses (flow_003 step machines, buddy list, track/vehicle view)

2026-11-18. 0 MATCH of 5 assigned, 0 lost. Notes only: no code change in src/, no harness change (one driver
experiment reverted), no call to any helper added or removed.

Scratch: build/agent_f4d/ (mkvar.py composes a tools/variants.py file from a spec of text replacements; the
spec files c1..c5, w1, w2, s1..s11 are the variants below). 96 variants built in all.

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x64BD0 | 2431 | 15 -> 15 | NONMATCHING | shared with 0x65BF0 | FlowStepA, same residue |
| 0x65BF0 | 1788 | 15 -> 15 | NONMATCHING | 26 variants | FlowStepC, the block all three share |
| 0x655A0 | 1566 | 15 -> 15 | NONMATCHING | shared with 0x65BF0 | FlowStepB, note updated |
| 0xBBB90 | 1874 | 9 -> 9 | NONMATCHING | 12 variants | CB3BuddyDisplayComponent::Func_BBB90 |
| 0x78DD0 | 1360 | 17 -> 17 | NONMATCHING | 58 variants + 1 driver build | CScreenView2A08::Func_78DD0 |

Per-TU tuscore --cmp against the start: flow_003 3/7, C_vt_003AB560 5/7, C_vt_003AC0F8 10/12, each "0 changed, 0
gained, 0 lost".

## 0x64BD0 / 0x65BF0 / 0x655A0: one shared cause, not reachable from source spelling

The three functions differ from the game only in the last unlock-movie block:
`idx = m_398; FlowBBegin(); arg = idx; if (idx < 2) idx = 1 - idx; FlowBFader(idx + 0x23); Setup(9, arg);`

- Game: idx ESI, arg EBX, and `lea edi,[esi+0x23]` BEFORE the fader's Start (this=ESI) call; the store
  `[g_frontEnd+0x240] = edi` after Start/Update.
- Ours: idx EBX, arg EDI, `add ebx,0x23` AFTER the two calls, right at the store.

So in our IL the sum is sunk to its single use, idx stays live across Start, and ESI (Start's `this`) is closed
to it. In the game's IL the sum is a value of its own, computed before the calls. That is the whole difference.

What the 26 variants show: the optimiser reduces every spelling of the three values to the same IL. Identical
code (15) from: idx as the function-scope `i`; `movie` (and `setup`) as function-scope variables shared with
case 0 (where `i` is ESI and `movie` EDI in the game, and ours matches); the fader block written out with a
named `int movie = i + 0x23` in front; a `const int &` fader parameter fed a temporary or a named local; an
`int &` flip helper; an `(unsigned)` sum; `if (arg < 2) i = 1 - arg`; and `i` overwritten after the sum
(`i = arg` with `Setup(9, i)`, or `i = 0`). Worse: arg copied before FlowBBegin 33; arg read from m_28 and idx
the copy 50; the flip on a `movie` copy with idx passed to Setup 50; two-armed `movie =` 64; a returning flip
helper or a ternary 66.

Not found: what keeps the sum out of the store in the game. Case 0's `movie` is a table load (it cannot sink
past a call) and matches, so the fader helper's shape is right for that case.

## 0xBBB90: register choice in the inlined name compare

New observation: ESI is the function's zero register and is re-made by `xor esi,esi` at the bottom of the page
loop, so inside the loop it is free scratch. The game uses it for m_scroll and then for the string offset
(`lea esi,[esp+0x38]; sub esi,eax`) and puts the name's character in DX; ours has m_scroll in EAX, the offset in
EDX and the character in SI. The same four-instruction row computation in front of the
`Utf8ToUnicode(name, m_nameB[i - m_scroll], 0x10)` call at 0xBC031 (EAX and EDX are that call's argument
registers) already matches in ours with m_scroll in ESI: the compare site behaves in the game as if EAX and EDX
were reserved the same way.

12 variants, none lower. Same code (9): the offset kept in the `b` parameter, `unsigned` or `const char *`
offset, no row local (`newPos = i - m_scroll`), name / saved pointer locals in front of the call. Worse: element
offset `a[off]` 39, int c/d 47, `b[k]` with an index beside the walked name 79-82, `*(b + (a - a0))` 96,
`b[a - a0]` 115.

## 0x78DD0: two separate frame facts (one corrects esc629)

The diff is the frame only: game `sub esp,0x28` with region at +0 and t at +4; ours `sub esp,0x30` with nothing
at +0, t at +4, region at +8, and 4 unused bytes at the top.

1. **Slot order.** With one block-scoped counter per track loop (`for (int t1 ..)` in the region loop,
   `for (int t2 ..)` in the else arm; either one or both) the counters share one slot behind region: region +4,
   t +8, the game's relative order. The score goes 17 -> 25 because every row is then 4 higher instead of only
   region's, so src keeps the function-scope `t` until the second fact is solved. This is the form to combine
   with any fix for it.
2. **The extra 8 bytes.** esc629 recorded that dropping the vehicle loop, its `text` store or its id copy gives
   "the game's 0x28". Those builds are not the game's frame: each also changes the function's convention to
   `this` on the stack (`push ebx; mov ebx,[esp+0x30]`, `ret 4`; the conv line reads `ours regs[eax]
   stack[+4]`), 4 pushes + 0x28. Every variant that keeps this=EBX has 0x30. Tried with this=EBX kept: text
   computed before the copy, IsLocked written out, a `continue` form, a list `Add(id, text)` member helper
   (68: the count is no longer re-read), SId2 struct / memcpy / local CgsID copies, `this` in the F macro
   instead of `p`, no `screen` local, a `mode` copy of the parameter, other constants at each store after the
   loop (so the 0 / 1 / 0x2CB register constants are not the extra slot), and with the region loop, the else
   arm, the text switch, the variant search or each Pick call's store removed. The driver passing a global as
   the game's caller 0x6C8B0 does (`mov eax,[0x463afc]; mov ebx,0x55bd98`): no change (reverted).

So the 8 bytes go with the register-`this` convention and not with a local of the body.

## Rules

No new matching rule. Two cautions worth a line each if the coordinator wants them in RULES.md:

- (f4d) A diagnostic variant that "fixes" a frame size must be checked for the same push count and the same conv
  line: 0x78DD0's 0x28 variants had `this` moved from EBX to the stack (esc629's lead was that artefact).
- (f4d) Two loops with their own block-scoped counters share one stack slot ranked behind a longer-lived
  spilled variable; one function-scope counter for both ranks in front of it (0x78DD0 region / t).

## Merge items

None.

## Files changed

- src/frontend/flow/flow_003.cpp (note above FlowStepB)
- src/frontend/widgets/C_vt_003AB560.cpp (note of 0xBBB90)
- src/frontend/screens/C_vt_003AC0F8.cpp (note of 0x78DD0)
- docs/research/batches/f4d.md

harness/frontend/screens/C_vt_003AC0F8.drv.cpp was edited for one build and restored to its text at the start
of the batch (it is one of the user's uncommitted files only under the name C_vt_003AC014; this is C_vt_003AC0F8).

## Follow-ups

- 0x78DD0: build the function as a non-member (or static member) taking the view pointer, with the two
  block-scoped counters. Needs include/frontend/p17_fe.h, the driver and the caller in flow_018.cpp, so it was
  outside this batch's fence. If the frame becomes 0x28 with this still in EBX, the t1/t2 form should finish it.
- 0x64BD0 / 0x655A0 / 0x65BF0: source renaming is exhausted (esc251, esc288, esc579, f4d). The open question
  is one fact about the compiler: what stops `x + K` from sinking past two calls to its single store. A small
  lab case (three ints, one fixed-register call) would answer it cheaper than more variants on these TUs.
- 0xBBB90: the open question is why the compare site treats EAX/EDX as taken. A lab case that inlines WStrCmp
  0x1B3150's two-pointer body after a register-argument call in the same loop may show it.
