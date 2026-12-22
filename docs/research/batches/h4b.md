# h4b: physics/corona, fourth pass (continuation of h1b, h2b, h3b) + 0x184590 / 0x185360 in the whole-program link

Harness: 34/54 at the start (build/agent_h4b/corona.base.json), 34/54 at the end, 5 improved, 0 lost.
With merge items 1 and 2 (measured in scratch only): 36/54 (0x186030 and 0x182920 match).
Whole-program: 0x184590 and 0x185360 now match in a relink of build/ltcgfull_h2 (see the section below).
Scores are tuscore.py scores in the corona harness. Form counts marked ~ are rounded.

va | size | status (old -> new) | attempts | note
0x184590 | - | MATCH (harness), whole-program 87 -> MATCH | 26 forms | FxJoltLarge stores the amount first; second symbol and /OPT:ICF removed
0x185360 | - | MATCH (harness), whole-program 83 -> MATCH | 15 forms | same change
0x186030 | - | NONMATCHING 22 -> 6 | ~40 forms | one-expression generator step (FxRandAt); MATCH with merge item 1
0x182CB0 | - | NONMATCHING 183 -> 12 | 63 forms | one shared velocity vector (144), A/C ranges filled after B (62), half before q (12); left: the c.y store and the load of c two rows early
0x1868A0 | - | NONMATCHING 138 -> 117 | ~35 forms | separate off/at vectors, Func_187E40 call in both arms; 12 with merge item 1; left there: push eax / lea edx early around AddPoint
0x1834E0 | - | NONMATCHING 174 -> 126 | ~40 forms | idx -= idx / 4 * 4, scale written before base for rE and rP; left: start in ESI where the game has pos, XMM register of 1.0f / 0.001f, a dead r.y^4 store (all 14 forms dropped it)
0x181130 | - | NONMATCHING 226 -> 191 | ~45 forms | one vector for point and direction in loop 2 (frame = game), count0 read before count1; left: count as a stack byte in loop 1, slot order
0x182920 | - | NONMATCHING 22 | parameter-order sweep | MATCH with merge item 2
0x184BE0 | - | NONMATCHING 210 | 15 forms, 2 of them did not compile | best 209 (p.y before p.x), not applied; frame 0x124, game 0x134
0x17F360, 0x181780, 0x181610, 0x17E8A0 | - | NONMATCHING 75, 54, 77, 85 | 0 (diffs read only) | no new form tried
0x180EE0, 0x187E40, 0x181A80, 0x17FB10, 0x1807C0, 0x1871E0 | - | not-attempted, 62, 160, 301, 319, 358, 539 | 0 (frame sizes read only) | call budget; 0x17FB10 was named in the task and is still open
0x183140, 0x17FFF0, 0x17E490 | - | not-attempted, 6, 8, 14 | 0 | 0x17FFF0 unchanged under merge item 2

Frame sizes, ours / game: 0x181A80 0x1A4 / 0x194, 0x17FB10 0xE4 / 0xF4, 0x1807C0 0x94 / 0x84, 0x1871E0 0x2B4 / 0x2E4,
0x187E40 and 0x180EE0 equal. The first four are candidates for rule 5.

## 0x184590 / 0x185360 (coordinator's question)
- Cause: the store order in the inlined FxJoltLarge. With `largeAmount = amount` BEFORE `largeTime` / `largeFade`, VC keeps the
  two clamped tails apart; with it last (h3b's form) they merge. The emitted store order is the same as before (the game's).
  Why VC then does not merge was not established.
- Removed: g_k384028 (source and corona.rdata.nogl.cpp), the `limit` parameter, /OPT:ICF in corona.drv.cpp.
- The constant is NOT shown to be native data, and h3b's two-symbol reading is wrong: with both arms reading the one non-/GL object
  g_k384028 the tails merge just the same (87). No config/data_native.csv row is needed. 0x384028 is read from 9 places in 6
  functions (0x17F60, the one at 0x1178EA, 0x11FC60, 0x183EF0, 0x184590, 0x185360); it sits among unreferenced
  float constants, as the pooled -3.0f at 0x3879E4 does.
- Other forms, all still merged, 0x184590 score (0x185360 where run): own `return;` in either or both arms 87 (83), switch 87 (83), arms
  inverted 90 (86), two ifs 201 (487), clamp on `amount` 87 (83), clamp as a guard return 87-90 (83-86), float & level 101 (97), limit
  as literal / static const / const & 87, double compare 117, player as char / const int & / unsigned 99 / 87 / 87,
  FxJolt written out in arm A / B 87 / 93.
- Harness with the literal and the old order gives 87 / 83, the ltcgfull_h2 scores, so this case can be tested without a relink.
- Relink (tools/relink.py --dir build/ltcgfull_h2, B3_LTCGFULL_ROOT_ORDER=1, --score):
    null relink        3631 -> 3629: 0x155CB0 and 0x1654F0 lost
    with corona.cpp    3631 -> 3632: 0x184590, 0x185360, 0x1B64E0 gained; the same 0x155CB0 and 0x1654F0 lost
  Against the null relink: 3 gained, 0 lost. The null relink does not reproduce the snapshot; why was not checked (audio_021.cpp and
  race_001.cpp, their files, were edited in the shared tree before this session). 0x1B64E0 is in another TU: treat it as
  link-order dependent until a full run confirms it.
  The relinked corona.cpp also contains the five improved functions. The merge items are not in it.

## New rules
Each is supported only by the cases named.
1. Two expansions of one inlined body whose identical tails the game keeps and ours merges: try the ORDER OF THE STORES in the body
   before looking for a second symbol (FxJoltLarge, 0x184590 87 -> 0, 0x185360 83 -> 0). The emitted code can be the same either way.
2. Value forwarding stops in a long function: VC then re-reads a just stored generator word from memory. The switch depends on the
   whole function's expression count and reaches the last steps first. 0x186030: plain FX_RAND re-reads only at the last of 12 steps,
   the game from step 8; added expressions move the switch earlier. 0x185360 and 0x184BE0 (longer) re-read at every step. The threshold
   was not measured. The step as one expression `a = (a << 16) + (a >> 16) + b` gives the re-read form directly.
3. A callee's parameter order, and which object is `this`, shows in the lea / push / add order at its call sites
   (0x44EF0, 0x365D0: merge items 1 and 2).
4. `x -= x / 4 * 4` on the variable itself gives `neg; lea [eax+ecx*4]`, one-expression forms `shl; sub` (0x1834E0). A call written
   in both arms and tail-merged moved `push ebx` behind `mov eax,edi` (0x1868A0).
5. A frame 0x10 off the game's can be one CVec4 local too many or too few across blocks. 0x182CB0: v1 and v2 in nested blocks as one
   variable, 0x154 -> 0x144. 0x181130: p / q as one variable in loop 2, 0x104 -> 0x114 (it GREW), in both loops 0xF4. The direction
   is not predictable: try it per block.
6. The order of two later products can decide the XMM registers of the block before them: 0x182CB0 62 -> 12 from `half` before `q`.

## Behaviour differences found
None in the functions worked on. The functions listed as not attempted were not checked.

## Merge items (not applied; include/ and other TUs are not mine)
1. 0x44EF0 AddPoint is a member of CScrapeMgr, not CScrapeEmitter:
   void CScrapeMgr::AddPoint(CScrapeEmitter *emitter, const CVec4 &pos, const CVec4 &normal, int type, const CMatrix *mat)
   - include/render/sparks.h        <- build/agent_h4b/inc/render/sparks.h
   - src/render/sparks.cpp          <- build/agent_h4b/merge/sparks.cpp
   - harness/render/sparks.drv.cpp  <- build/agent_h4b/merge/sparks.drv.cpp
   - harness/physics/corona.p407.cpp <- build/agent_h4b/merge/corona.p407.cpp (mine, but it needs the header change)
   - src/physics/corona.cpp: body of the FxScrapeAddPoint wrapper: mgr->AddPoint(e, pos, normal, type, mat);
   Measured: 0x186030 6 -> MATCH, 0x1868A0 117 -> 12, 0 lost in corona; sparks 10/11 as before (0x44EF0 MATCH, 0x453F0 2).
2. 0x365D0 CTrail::AddPoint takes `big` last:
   void AddPoint(const CVec4 &pos, const CVec4 &vel, float height, float time, bool big)
   The call sites fix pos < vel < time and big after time; height's place is not determined.
   - include/render/trails.h:158, src/render/render_007.cpp:903, harness/render/render_007.drv.cpp:95,98,99
     (copies in build/agent_h4b/inc and merge/)
   - harness/physics/corona.fx17ff.cpp:27: signature only. The copy in merge/ has a scratch-only absolute #include.
   - src/physics/corona.cpp, three calls:
     0x17FFF0 trail->AddPoint(p, v, h, fx->m_time, false)
     0x182CB0 ->AddPoint(p1, v, height, f->m_poolArg, big)
     0x182920 ->AddPoint(pos, vel, h, fx->m_time, count > n)
   Measured: 0x182920 22 -> MATCH, 0x17FFF0 unchanged at 8, 0 lost; render_007 unchanged (12/15, 0x365D0 68).
   0x182CB0 scored 12 with this overlay and without it.
   The merge copies may predate other agents' edits: diff them against the current files first.
   Neither item was checked in a whole-program link.
3. src/game/game_004.cpp CInput::JoltLarge 0x17F60 still stores the amount last and clamps `amount`. It matches; the same order as
   FxJoltLarge was not tried there.
4. Untested lead: 0x3B350 CSkidTrail::AddPoint (callee of 0x1807C0) may be a CSkidMgr member in the same way as item 1.

## Split corrections, symbols.csv rows
None.

## Files changed
src/physics/corona.cpp
harness/physics/corona.drv.cpp
harness/physics/corona.rdata.nogl.cpp
