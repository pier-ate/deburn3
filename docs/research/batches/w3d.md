# w3d: near-miss finishers (w1/w2 leftovers)

Result: 0 new harness MATCH, 2 near-miss improvements (0x1C5500 7 -> 2, 0xD0890 10 -> 7), no MATCH lost (per-TU matched
counts unchanged: audio_015 42/48, C_vt_003A93D0 11/15, render2d_005 35/51, AB538 7/13, AB4D0 25/45, AB500 48/61).
~120 tool calls. Permuter: 540 s per function (not the 900 s suggested: the budget was tool calls), one at a time via
build/agent_w3d/chain.sh (159E80, 1C5500, E9C50, D0890, E0250, E99A0); 14B3D0 ran 900 s separately.

| va | size | before -> after | status | what was done |
|---|---|---|---|---|
| 0x14B3D0 | 547 | 2 -> 2 | NONMATCHING | permuter 900 s `--restart-orig 0.5`: no gain (4900 variants). Left rows: ours hoists 5.5 (0x544) into XMM2 at entry, the game hoists 15.0 (0x53C) and loads 5.5 later; the store ORDER in the output already equals the game's, only the choice of the three entry-hoisted constants differs (55 / 15 / 0.6 in the game, 55 / 5.5 / 0.6 in ours) |
| 0x159E80 FlowShotSetup | 424 | 2 -> 2 | NONMATCHING | permuter 540 s: no gain. By hand: d0 before c4 gives 4 (the scheduler then loads the byte `one1` early into CL and idx late; the game loads idx early into ECX and the byte late into AL while storing d0 first); `int slot = idx;` local before the m_look copy (4, the load sinks to its store), `{ v->m_d0 = one1; }` block (4) |
| 0x1C5500 DrawFeCaptionTextB | 690 | 7 -> 2 | NONMATCHING | permuter found: `CVec2 shadow; shadow = size * style->shadow;` (declared then assigned), `Set2DTexture(ctx->font->texture)` with no `font` local, no `y1` local (`shadow.y + outline.y` written inside the first draw). All three are plausible source and are kept (the no-op `outline.x = outline.x` the permuter added is NOT). Left: size.y's operand order only (game `movss xmm0,[spr+0xc]; mulss [ctx+0x14]`, ours reversed). By hand: `spr_0->size * ctx->scale` flips size.x instead (19), per-field `size.x = ..; size.y = ..` 99, `CVec2 size; size = ..` 49 |
| 0x1C2BC0 Draw2DTextBoxA | 461 | 16 -> 16 | NONMATCHING | by hand only (no permuter run). text before size/font in the declarations gives the game's first rows (text loaded first, font in ECX) but then the `align` load (`mov eax,[esi+0x10]`) is hoisted above the font loads: 35-40; `align` declared after lineH/last: 107. Left: the game computes `ctx->flags & 3` late (after `mulss [esi+4]` of scale2.x/y) |
| 0xE9C50 | 200 | 8 -> 8 | NONMATCHING | permuter 540 s: no gain. `j < 2` again gives 18 (tail loads i/k in the other order), so the `j - 1 < 1` form stays |
| 0xD0890 | 1255 | 10 -> 7 | NONMATCHING | permuter: the text-box block nested as `if (mode != 5) { if (mode != 6) {..} }` and `tpos.y` assigned after `tpos.x` (stores now x, x, y as the game). Kept; left: the label's text store before the font store (a swap in MsgBoxFontText: 185 again, as noted by esc590) |
| 0xE6200 | 287 | 14 -> 14 | NONMATCHING | read only: after SetRowType the game takes EAX, ECX, EDX for the `g_textBank->strings[textId]` chain (`mov eax,[g]; mov ecx,[eax+0xc]; mov edx,[ecx+ebp*4]`) and EAX for g_fe_571A54; ours ECX, EDX, EAX / ECX. Pure allocation order; nothing tried beyond the old notes (no permuter slot) |
| 0xE99A0 Release | 683 | 11 -> 11 | NONMATCHING | by hand: `l = l1 + 1; if (..) l = l1 + 2` 31 (hoists the sum), inverted `if (type != 0 \|\| (j != 2 && j != 4)) ... else ...` and the inverted ternary both 11 (VC lays out the `j == 4` test as `jne else` + then-inline whatever the source form; the game has `je then` + else inline + then out of line), so the layout is not selected by the condition's written shape. Second row-group (last inlined free, `mov edx,[esi]; mov ecx,[edx+0x10]` vs the game reusing ECX) unexamined |
| 0xE1CA0 | 622 | 20 -> 20 | NONMATCHING | by hand: m_08/m_count/m_0c stores in the game's post-join order (08, count, 0c): 28 (reverted). Remaining ESI/EDI swap of count/list not attempted again (esc412/esc544 notes) |
| 0xE0250 | 482 | 30 -> 30 | NONMATCHING | by hand: no `start` local + `u *= k` 36; `PickReveal` forceinline helper (`ClampF(t,0,0.8) * kPickScale`) 30 (the SECOND block's u*k then already matches the game: only the first block's u*k and `q.x + w` remain), `float qx = q.x; CVec2(qx + w, ..)` and `CVec2(w + q.x, ..)` 30. The w2b duplicated-tail form (best.cpp in build/permuter/frontend__widgets__C_vt_003AB4D0__0xe0250) differs from the source ONLY by no `start` local (g_fePickStart read twice), `u *= kPickScale`, and an always-true `if (a) {T} else {T}` around the tail; it scores 11 with just the first-block u*k left. A permuter run from this tree was started by the chain (see "Still running") |

## What worked
- 0x1C5500: removing named intermediates the compiler was re-deriving (the y1 and font locals) and declaring the CVec2 before assigning
  it took 7 -> 2; the permuter's `introduce_temp` / `inline_local` mutators found it in ~540 s.
- 0xD0890: statement order of the last three stores into one pushed argument struct (x, x, y) and nesting two ifs instead of `&&`.

## Findings (candidate rules, for the header owner to file)
- Operand order of a commutative `mulss`: for `ctx->scale * spr->size` VC loads the SECOND operand as the register and folds the first
  as memory for one component and the reverse for the other (0x1C5500 x vs y); swapping the operands flips the other component.
  No source form tried gives the game's both-components pattern; the product is a returned CVec2 (`mov edx,[esp+0x18]; mov [esp+0x10],edx`
  copy), so field-by-field forms lose the frame (99).
- Block layout of `type == 0 && (j == 2 || j == 4)` (0xE99A0): four written forms (if/else, default-then-override, inverted
  if/else, inverted ternary) give two layouts only, `jne else`+then-inline (the 11 score) or the hoisted-sum form (31). Not selected by the shape.
- Entry-hoisted float constants (0x14B3D0): which three constants the scheduler hoists to XMM0/2/3 at entry is not set by store order
  (the output store order already equals the game's).

## Merge items
- None for headers. The `outline.x = outline.x` no-op and cast removals in the permuter's best.cpp files were deliberately not applied.

## Files changed
- src/cg1/render2d/render2d_005.cpp (DrawFeCaptionTextB body + annotation)
- src/frontend/widgets/C_vt_003AB538.cpp (Func_D0890 text-box block + annotation)
- All other edits were reverted to the starting text (C_vt_003A93D0.cpp, C_vt_003AB4D0.cpp, C_vt_003AB500.cpp, render2d_005's Draw2DTextBoxA are unchanged).
- Scratch: build/agent_w3d/ (chain.sh, perm_*.log, chain.done); build/w3d_before.json.

## Still running
- build/agent_w3d/chain.sh was still in its last two steps (permuter 540 s on 0xE0250 and then 0xE99A0) when the report was written
  (the tool to stop it was denied/unavailable to this agent). It never applies results: best.cpp only, under
  build/permuter/frontend__widgets__C_vt_003AB4D0__0xe0250 and ..._003AB500__0xe99a0. Check `build/agent_w3d/chain.done` for "all done";
  a score < 11 in best.diff.txt of either would be a lead (compare with src, do not paste blindly).

## Follow-ups
- 0x1C5500 at 2 and 0x159E80 at 2 and 0x14B3D0 at 2 are each a single scheduling/allocation choice; all three had a 540-900 s permuter
  with no gain. Next lever is probably structural (a different helper boundary), not statement order.
- 0xE0250: re-test the duplicated-tail structure as a plausible source form (e.g. the second block's tail reached from the PickE0740 arm
  as its own copy) now that `PickReveal` shows the second block's u*k is fixed by itself.
