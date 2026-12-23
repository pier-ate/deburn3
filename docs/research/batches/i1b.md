i1b (Opus): render, fx, frontend/render
2 new MATCH, 2 improved, 0 lost in the harness. NO RELINK WAS RUN (free memory 1.3-2.0 GB in every check, limit 2.5 GB; another
agent's relink was running earlier): the link effect of all four changes is unknown.

va | status (harness old -> new) | link | attempts | note
0x3BA10 | MATCH, 62 -> 0 | not measured | ~900 | rule 1
0x49AD0 | MATCH, 39 -> 0 | not measured | ~310 | rule 2
0x43FC0 | NONMATCHING, 44 -> 29 | not measured, RISK | ~2,700 | convention now the game's, height in XMM5. Left: pos.y loaded once, pos.x through ESI
0x32930 | NONMATCHING, 203 -> 196 | not measured | ~100 | climb of order and parentheses; row copy slots and inv's stack slot still open
0x488A0 | NONMATCHING, 62 | - | ~580 | lerp / scale helpers, component floats, CVec2 differences, uv forms
0x4A470 | NONMATCHING, 120 | - | ~730 | best climb 118, not applied (build/agent_i1b/s3b.best)
0xF59B0 | NONMATCHING, 31 | - | ~250 (count not logged) | climb over order and operands
0xF5D50 | NONMATCHING, 130 | - | ~30 | see LEADS
0x459C0 | NONMATCHING, 196 | - | 80 | f20 / flag test / helper / comparison forms and their pairs; none lower
0x49FD0 | NONMATCHING, 6 | - | 295 | automatic climb
0x2DF00 | NONMATCHING, 13 | - | ~230 | automatic climb
0x35A80 | NONMATCHING, 4 | - | 34 | automatic climb, short
0x367C0 | NONMATCHING, 18 | - | 23 | automatic climb, short
0x40820 | not scorable | - | 0 | cause below
0x2F650, 0x17C170 | NONMATCHING, 74 / 92 | - | 0 | source, diff and game code read; no form built
0x32020, 0x3AAD0 | NONMATCHING, 184 / 101 | - | 0 | the climber's base copy did not compile (717 / 622 failed builds): says nothing about them
0x4A740, 0xF9CE0, 0x41EC0 | not attempted

0x40820 LoadWaterTextures, why it has no score: the harness driver never calls it, so /OPT:REF drops it. Its swizzle block is also
behind B3_MVP / B3_FINAL_DRAFTS, because the XG calls pull in xgraphicsltcg CIL objects and the link dies with LNK1000. Untried:
a driver call with xgraphicsltcg.lib BEFORE d3d8ltcg.lib in HARNESS-LINK (h9b's order), as harness/render/water.d3d.cpp.

RULES
1. A copy whose integer moves all go through ESI (EAX / ECX busy) is made while the element address of a LATER access is still
   needed: read the first member through a pointer local (`points[j].pos`) and the rest through the full member path
   (`s->points[j].side`), copy first. One local for all, or the full path for all, shares the address (0x3BA10 62 -> 3); which
   of the two gets the local decides base / index order (3 -> 0).
2. Long float set-ups: climb over statement order AND, per product, operand order and redundant parentheses, together
   (0x49AD0: orders alone had been swept twice at 39; 0 after 234 builds).
Each rule rests on ONE function. 0x32930 (203 -> 196) is weak support for rule 2. Both came out of large searches, so the
explanations are readings of the winning form, not separately tested.

LEADS
0xF5D50: `goto first; first:` between y and the first vertex scores 101 (not applied, not natural source): a block boundary there
  removes the later mismatches; the early `add esp,4` stays. The game puts the uv temp in t's slot (0x10), so t is probably in an
  inner scope or helper. Untried: a helper that owns t and p.
0x2F650: in the rule quads the game keeps y in XMM7 and computes sy*y in a copy of sy; ours multiplies in place.

FOR REVIEW / MERGE ITEMS
1. Relink the four changed files against the snapshot before landing. Look at 0x183140 FxGlassSpray: h8b measured XMM4 / XMM5 in
   0x43FC0 costing it 6 -> 79 in the link. If that shows, revert src/render/render_019.cpp alone; the others do not depend on it.
2. 0x49AD0 and 0x32930 now carry redundant parentheses that are there only for the match.

CHECKS
progress.py --force --no-map and tuscore --cmp on the four TUs: 2 gained, 2 better, 0 lost. websubst_check: 0 bad. switchcheck and
constset on the four functions: nothing. argroles: no call sites paired for them, so it tested nothing. Behaviour bugs: none found.

CHANGED FILES
src/render/skids.cpp
src/render/C_vt_003AB368.cpp
src/render/render_019.cpp
src/render/render_006.cpp
