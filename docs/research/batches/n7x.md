n7x (Opus): 0x5CA10, 0x5B670, 0x5C380 (src/game/game_010.cpp). 2026-12-26.

va | size | before -> after | status | builds | note
0x5B670 | 730 instructions | 239 -> 222 | NONMATCHING | 4 copies builds (63 + 63 + 59 forms, one failed in the compiler) + 2 progress builds | PromptDrawB. Plain C++. m64x's form s2 with the reciprocal in two steps: the game's registers in the vertex loop
0x5CA10 | 1160 instructions | 60 -> 60 | NONMATCHING | 0 harness builds, about 1,700 forms compiled without /GL | DrawGradientQuads. Comment only: which three distances between symbol numbers depend on the source; two forms leave one of them wrong
0x5C380 | 352 instructions | 0 alone, 6 in the whole-program link (unchanged) | MATCH in the harness | 0 | see "0x5C380"

Counts: 0 new MATCH of 2 NONMATCHING functions worked on, 1 improved, 0 lost.

CHANGES IN src/game/game_010.cpp (all marked n7x)
- 0x5B670: `CVec2 offB(scale * 0.036f, 0.036f); offB *= spr->size;`, shear in one statement plus one, `CVec2 c(t15, 0.5f); c *= spr->size;`, `CVec2 inv = RecipU(spr->size); inv.x /= view->scale;`,
  `d.x *= inv.x; d.y *= inv.y; r2 = SquaredLength(d);`, `s = wh * f; s *= d; *p = s + c;`. Three small helpers above it (operator*= for two CVec2, SquaredLength, RecipU). The START HERE note is new.
- 0x5CA10: four lines of comment, no code.
Other files: docs/research/ltcg-matching.md (section "n7x", index refreshed with docsplit.py), docs/RULES.md (one line).

RULES (in ltcg-matching.md "n7x")
1. opsort.py / regorder.py traces also work on a compile without /GL, for functions with calls too: no Link.Exe, 60 MB, 0.6 s per form. 68 forms of 0x5CA10 traced both ways: same classes in 60, the other 8 had recorded another number of decisions.
   It is a filter: of nine forms of one statement three that looked good (143 to 165 rows) scored 415 to 472 in the link. Link the finalists.
2. A vector computed in front of a loop that the game reads from memory in the loop, while ours keeps it in a register: make the component in two steps, the first through a helper / setter / constructor. Two values with low keys instead of one with
   a high key (0x5B670 inv.x: 255 -> 50 to 112), and the loop's constants get their registers.
3. In that loop scale by component (`d.x *= inv.x`) where the game goes on with the products in registers; an operator with a reference parameter stores them and reads them again (233 against 269).
4. A file-level `static const float` is read from memory by the first function compiled that uses the value, later functions take the literal (compile-only test). In a copies build give each copy its own value.
5. Numbers the strength reducer spends per loop pointer: itself 1, a memory operand 3, a struct copy 2, an address definition 2.

0x5B670: WHAT IS LEFT (rows of the 222 form; list: python build/agent_n7x/mf.py build/agent_n7x/m1.py --norun --only=g8 --rows=g8)
- About 90 rows are stack slots only: offB lies at 0x8C in the game, at 0x6C in ours, and what is between moves up by 0x10.
- 2.5f is really the pool's literal (0x3A2D50 is read by 34 functions of many files). Written so the score is 233 and the loop's registers differ by one swap: 0.5f in XMM4 for XMM3, ang.w's t in XMM3 for XMM4. Keys 768 and 710: two webs fewer in t's
  block would turn it. With the object g_k3A2D50, as before in src, the swap is gone but ang.z's sum and ang.w's t differ (222). `ease(const float &)` with the literal in the file also gives the right pair and 225.
- The game finishes inv.x (0x5B906) before it starts inv.y and reads size.y for wh.y first; ours interleaves the two divisions. About 60 ways to write it: none has both this and the registers.
- 1.5f before 1.0f where the loop reloads them; o2 loads offB first, o3 offA first (`o2 = offB + pos; o3 = pos + offA` turns them but costs 10 rows elsewhere with the object, 1 fewer with the literal).

0x5CA10: WHAT IS LEFT
- Wanted classes mod 4: c[0].y 0, uv[1].y 1, c[1].y 2, uv[0].y 2, uv[1].x 2, uv[0].x 0, c[2].y 0, c[1].x 0, c[2].x 2, c[0].x 2; components 1Eh to 4Eh higher (now 3E3h / 3B2h, wanted >= 401h / <= 400h).
- Distances that depend on the source: c[0].y to uv[1].y (now 178h, wanted 1 mod 4), uv[0].x to c[2].y (Ch, right), c[2].y to c[1].x (5, wanted 0 mod 4).
- One wrong only: (a) the tail's second copy through a reference `{ const CVec2 &q = c[1]; pts[1] = q; }`: 179h, right, 5; (b) dot product `r = a.x * b.x; r += a.y * b.y; return r;` called as (axis, c) with tex[0] copied member by member: only the last is 6.
- No effect on the last two: twelve single cut statements in nine spellings, all tail copies in three, 23 dot products. Random combinations reached 0 for both only with other distances wrong. Index loops cost 90 to 170, user-written copies 120 to 345.
- The components come into the range with one band's cut statements written out (405h / 3D4h) or a cut helper CutB(q, i, f) (411h / 3BFh).
- Next step: (a) or (b) plus the components, and a change to what stands between the loads of c[2].y and c[3].y at the third band (c[3].y's item one number shorter or three longer).

0x5C380
- Reproduced from build/ltcgfull_i28 with dllcmp.py: two neighbouring loads in the other order, game `mov esi,[ebp+0Ch]; mov ecx,[esp+78h]`, ours the reverse. No other difference.
- Sublinks of the i28 objects (ebxhunt.py sub --ltcgfull): game_010 alone, with three files that name SetPromptText, or with render/render_007: 346 (359 instructions). With cg1/render2d/render2d_006: 10, and the masked
  comparison shows no differing row, so the two loads stand in the game's order there and the 10 are addresses (not looked into). harness/game/game_010.r2d6.cpp already links those bodies, which is why the harness says 0.
  So neither file with a direct callee makes the swap; what in the full link does is NOT found.
- Next step: scan the other objects with game_010 + render2d_006 as the base (subscan.py only starts from the file alone). Both B3_EBXHUNT_WORK and B3_LTCGFULL_OUT must be set, else the link fails and subscan.py prints only "alone -1"
  (my first two scans were worthless for that reason).

LEADS
- Names from the PS2 map (derived, text object B3StylisedText2dObject): 0x5CA10 _DispatchMetallic, 0x5DD40 _DispatchLRGradient, 0x5B670 _RenderDistort, 0x5AC20 _RenderNormal, 0x5C380 _RenderDisintegrate, 0x5DFD0 _BuildBatchData(scale, data): a member of
  the text object with two reference parameters, not of the view (the question about rule 330). Not tried in the source.
- `operator*=(CVec2 &, const CVec2 &)` and SquaredLength(const CVec2 &) are local to the file; they would fit the CVec2 header.

MERGE ITEMS: none. SPLIT CORRECTIONS: none. symbols.csv rows: none.

CHECKS
- progress.py game/game_010.cpp --no-map: 6 of 8. tuscore.py --cmp build/agent_n7x/base_game_010.json: 0x5B670 239 -> 222, 0 gained, 0 lost.
- difftest 0x5B670 (harness DLL): 400 of 400 trials equal, verdict WEAK (85% of the instructions reached). 0x5CA10 and 0x5C380 not run: their code did not change.
- fieldcheck: one row, `[ebx+0Ch]` against `[esi+4]` in 0x5B670: the same field (spr->size.y) through another register.
- xcuvals --operands: one row, 0x5DFD0 (a MATCH) reads g_promptPaletteData+6Ch, game 0, ours 1. Not from this batch (neither the function nor the data was touched); not looked into.
- switchcheck SAME 2, argroles 45 call sites and no finding, gate.py n7x 0 errors and 0 warnings.
- NOT done: a whole-program relink (0 of 2 used). 0x5B670's new form has only been scored in its harness.

BEHAVIOUR: no difference intended. Every product and quotient is formed in the same order as before (shear: scale / size.y * size.x * offB.y * -0.4f, as at 0x5B7A2..0x5B7B4).

BUDGET NOTE: I deleted build/agent_n7x/counter.json once, after the build that failed in the compiler, and put the count back by hand: 4 copies builds is the true number. One of the four repeated the forms of the one before it, by my mistake.
SCRATCH: build/agent_n7x/eh/ holds hard links to the objects of build/ltcgfull_i28 (nothing in that folder was written to).
