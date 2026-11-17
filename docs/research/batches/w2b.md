# w2b: C_vt_003AB4D0 / C_vt_003AB500 / C_vt_003AB538 (widgets)

Result: harness 3445 -> 3446 matched, 0 lost (progress.py per TU: AB538 6/13 -> 7/13, AB4D0 25/45 and AB500 48/61 unchanged).
Used: tryfn / variants.py / a per-function permuter (one at a time, 300-420 s). ~125 tool calls.

## Functions

| va | size | before -> after | status | note |
|---|---|---|---|---|
| 0xD1E10 | 526 | 13 -> 0 | MATCH | permuter lead, then reduced by hand (see below) |
| 0xE0250 | 482 | 30 -> 11 | NONMATCHING | `if (a) {tail} else {same tail}` in the second block (permuter dp); left: first block's `u * kPickScale` loads the constant before u |
| 0xE99A0 | 683 | 50 -> 11 | NONMATCHING | `int l1 = layer + 1;` hoisted before the loop, inner layers `l1 + 1` / `l1 + 2`; left: the +2/+3 arm order and edx/ecx names in the root free |
| 0xDF6E0 | 791 | 16 -> 16 (7 / 1 with a store hack, not kept) | NONMATCHING | see below |
| 0xE6200 | 287 | 14 -> 14 | NONMATCHING | permuter 300 s found nothing; analysis below |
| 0xE7640 | 619 | 75 -> 75 | NONMATCHING | permuter 420 s reached 51 only by re-reading `m_140[idx]` after SetRowType (behaviour change, rejected) |
| 0xE1CA0 | 622 | 20 -> 20 | NONMATCHING | permuter 300 s: 19 |
| 0xD0860 | 41 | 27 -> 27 | NONMATCHING | conv cause identified, needs a header edit (merge item 1) |
| 0xD0890 | 1255 | 10 -> 10 | NONMATCHING | not touched again (store order of the text-box pivot/pos, see its note) |
| 0xE9C50, 0xE68F0, 0xE7A70, 0xE84E0, 0xE5570 | | unchanged | not attempted beyond a scan | long notes already; E7A70's permuter run was queued but not read |

## What worked (rules for ltcg-matching.md / RULES.md)

1. **Explicit parentheses are part of the expression tree (0xD1E10 13 -> 0).** `(g_fe_5710B8 * 2.0f) + Raw<..>->size.y` and
   `float f = (g_fe_5710B8 * 2.0f);` matched, the same text without the parentheses scored 13 (same tokens, same
   statement order). The permuter's variants carry them from its pretty-printer; a hand rewrite that drops redundant
   parentheses loses the match. Keep the parentheses of a mixed float expression exactly as a variant that matched had them.
   Also in 0xD1E10: the box through the raw member `Raw<CFeSpriteDef *>(0x8C)->SetupTextBox(..)` (no `spr` local), size.y
   re-read through a function-scope `unsigned long off = 0x8C;` variable (not block-local), case 5 as the chained store
   `Raw<float>(0xF4) = y = g_fe_5710B8;`, case 6 `f = a*2; f += 5 * g_fe_5710B0;`, default `y += (n - 1) * g_k3A7964; y += 2.0f * (n - 1);`.
2. **A shared `layer + 1` kept as one named int stops VC folding `(layer+1)<<4` into the displacement (0xE99A0 50 -> 11).**
   The game computes `lea ecx,[edi+1]; shl ecx,4; lea edx,[ecx+edx+4]` for the first free; our `FreeSpriteLayer(p, layer + 1)`
   folded it to `[edx+ecx+0x14]`. Declaring `int l1 = layer + 1;` before the loop and using `l1`, `l1 + 1`, `l1 + 2` for
   the other layers gave the unfolded form (the first-free-only local `l1` inside the if did not, variant b_l1_inloop: 50).
3. **A literal slot offset lets VC hoist the next slot's test above the previous slot's store; an offset held in an int variable
   does not (0xDF6E0).** `int off20c = 0x20C; if (Raw<void*>(off20c)) {...}` keeps the `cmp [ecx+0x20c]` after the
   `mov [ecx+0x208],ebx` store like the game (permuter's `new_var`).
4. **A duplicated tail in an always-true `if (a) {T} else {T}` changes block layout/scheduling (0xE0250 30 -> 11).** Permuter dp mutation;
   `a` is `&this->m_40`, so no code for the test remains. Use only to approximate; it is not the original source.

## Findings without a fix

- **0xDF6E0:** the permuter's score-7 / score-1 form moves `Raw<void*>(0x208) = 0` out of its `if` (unconditional store of 0
  over a null: no visible change, but it writes where the game does not) and uses `int off20c`, `layer2 = layer10;` before
  the 0x218 free. The result equals the game except that its `je` lands on the store instead of past it (score 1). With the store
  inside its `if` (the game's form) the tail takes EBX (`lea eax,[ebx+edx]`, the zero register coalesced), 16. The faithful
  source stays at 16 (the hack is recorded in the annotation, not kept). A forceinline helper `DropPickBlock(void **slot, int layer)` is 172 (this arrives in EAX).
- **0xE6200 / 0xE7640 (same cause, two functions):** after `SetRowType` the game builds the string chain with EAX first
  (`mov eax,[g_textBank]; mov ecx,[eax+0xc]; mov edx,[ecx+ebp*4]`, `push edx`; then `mov eax,[0x571a54]`), ours rotates it
  (ECX, EDX, EAX). The matching 0xE4990 has ECX first only because its text index is a stack parameter reloaded into EAX
  between the loads, so EAX is "reserved". In 0xE6200 the index is in EBP in both. No source form found (permuter 300 s, nothing).
  0xE7640: the game loads `m_140[idx]` into EDX and spills it between `push 4` and `push 0xa`; ours holds it in EAX and spills
  after the arguments: the same "ours avoids/prefers a different first scratch register" family.
- **0xD0860 (merge item 1):** `convprobe` gives regs[edx ebx(fwd 0xd0890)] with four stack params: `this` = EBX
  pass-through, `textId` = EDX, a/b/flag/c on the stack. That is the shape of a `__fastcall` member (`this` = ECX unused,
  first argument = EDX, the rest on the stack) whose `this` LTCG moved to EBX. Not tried because the declaration is in
  `include/frontend/widgetmgr.h` (shared header, line 277 `void Func_D0860(int textId, int a, int b, bool flag, bool c);`):
  try `void __fastcall Func_D0860(...)` there (and the `__fastcall` on the definition in C_vt_003AB538.cpp line 66, the stand-in
  harness/frontend/screens/screens_019.kb.cpp, and the call at screens_019.cpp:572). Every register-order/CONV_STACK variant in its note
  never produced EDX alone.
- **0xE0250:** remaining row is the first block's `movss xmm0,[ebp-0x18]` (u) that the game schedules before `test ecx,ecx`
  of the inlined EventFirstId; the second block (same source text) already matches.
- **0xE84E0:** the diff is dominated by the frame (0x1c vs 0x14: two extra local slots in the game, cos result at [esp+0x14]); not attempted.
- Tooling: `python tools/variants.py` compares correctly with `tryfn` (same scores); a variant that MATCHes while the
  same-looking src scores 13 means the text differs in something the diff tool normalises away (here the parentheses): diff the
  two function texts character by character, not after whitespace normalisation of tokens only.
- The Bash tool `timeout` is milliseconds (230 = 230 ms: the call moved to the background); use 230000.

## Merge items

1. `include/frontend/widgetmgr.h:277` (header owner): try `__fastcall` on `CB3MessageBoxComponent::Func_D0860` (see above);
   keep harness/frontend/screens/screens_019.kb.cpp and the definition in sync; re-score 0x7F1E0 (screens_019) and 0xD0860.
2. None of the source changes touch shared headers.

## Files changed

- src/frontend/widgets/C_vt_003AB538.cpp (0xD1E10 body + annotation, now MATCH)
- src/frontend/widgets/C_vt_003AB4D0.cpp (0xE0250 tail; 0xDF6E0 annotation note only, body restored)
- src/frontend/widgets/C_vt_003AB500.cpp (0xE99A0 `l1`)
- build/agent_w2b/ (scratch: logs, variants files)

## Follow-ups

- 0xE7A70 (41): permuter was queued last in the chain and may still have been running when this was written; check
  build/permuter/frontend__widgets__C_vt_003AB500__0xe7a70/best.cpp (do not apply anything that changes widths or stores).
- 0xE1CA0 / 0xE9C50 / 0xD0890 / 0xE6200 are within 8-20 of a MATCH: a longer permuter run (900 s+, `--restart-orig 0.5`) is the cheap next step; look for parenthesised-expression and offset-variable forms (rules 1 and 3).
- Apply rules 1-3 across other widget TUs (grep for `Raw<..>(0x...)` slot sequences with a literal offset next to a store).

## Proposed config/symbols.csv rows

none.
