h9c: world, game modes, core, flow, profile (Opus)

RESULT: 3 new harness MATCH (0x22F60, 0x189D50, 0xF7C20), 6 functions closer, 0 lost.
Every changed TU was rebuilt with progress.py --force --no-map (no DRIFT line) and compared with tuscore.py --cmp against
the scores saved before the first edit. A harness MATCH is per-function evidence only.

va       | size | status (old -> new)      | attempts | note
0x22F60  | 0x870 | MATCH (335 -> 0)        | ~3,500   | one inline setter (busy, value, owner, size) for every entry; equal-step runs are loops; one base local per user of buffer 1, each loaded from m_buffers[1]. 0 in the relink too.
0x189D50 | -    | MATCH (39 -> 0)          | ~60      | colour stores through a named pointer, `scaled` local, fade in two steps. Harness only: 84 in the relink (112 in the h7 snapshot), so the link has a context difference left.
0xF7C20  | 457 insns | MATCH (4 -> 0)      | mut      | the invariant `0.990099f / h` written at both uses, not as a local before the loop. Not relinked.
0x6B920  | -    | NONMATCHING (290 -> 36)  | ~150     | both copies of the end sequence written out, break at case ends, one shared fromMessage store. Scores 4 in the relink (281 in the snapshot): most of the 36 is a harness difference.
0x19B1E0 | 195 insns | NONMATCHING (14 -> 2) | ~1,300 | delay read into a local before the first compare; plain hold-last order. Left: operand order of one sum. 2 in the relink too.
0x12AC0  | 594 insns | NONMATCHING (328 -> 196) | ~1,400 | body declared before matrix, fadeOut derived from matrix: the two homes are the game's; flag bytes cleared by memset. 196 in the relink too.
0x1A2B20 | -    | NONMATCHING (454 -> 375) | ~400     | model table through one pointer local (`this` gets ESI), side offset in a named float. Left: EBX / EDI swapped between d and route, x87 side offset. 375 in the relink too.
0x18A170 | 496 insns | NONMATCHING (653 -> 596) | ~600 | generator derived at each use, count read before the streak index. 596 in the relink too.
0x6BC40  | -    | NONMATCHING (93)         | ~165     | AssignRef gives the jump target but 113
0x1A1E0  | -    | NONMATCHING (49)         | ~88      | 46 with y stored before x; the game stores x first, not used
0x17CBB0 | -    | NONMATCHING (29)         | ~135     | none better
0x13D10  | -    | NONMATCHING (100)        | ~1,100   | 86 reached in a scratch copy of core/matrix.h; merge item below
0x18B250 | 623 insns | NONMATCHING (140)   | ~75 + mut | 127 and 113 forms rejected, see "Forms not used"
0x1C340  | 485 insns | NONMATCHING (301)   | ~100 + mut | 281 with one counter cleared before the second memset; the game clears both after, not used
0x2A180  | 183 insns | NONMATCHING (129)   | mut      | 126 with m_58 read into a local early, not used
0x17C170 | -    | NONMATCHING (190)        | mut      | 189
0x1A20F0 | -    | NONMATCHING (148)        | mut      | 146, not used
0x66C40  | -    | NONMATCHING (34)         | orders + mut | no callee parameter order moves it; its harness leaves 7 globals undefined (list below), not tried
0x23DE0, 0x24400, 0x25CC0, 0x2A720, 0x1A3AE0, 0x1A3470, 0x19D400, 0x19B890, 0x64580, 0x1A4710, 0x19F560, 0x1A13F0
         |      | NONMATCHING (42, 27, 18, 40, 44, 52, 134, 15, 19, 648, 505, 716) | mut only | no usable one-step edit (19F560 504; 1A13F0's 655 is invalid, see below)
0xF6DC0  | 485 insns | NONMATCHING (2)     | 156 + mut | one commuted product; no form gives 0
0x134D0, 0x655A0, 0x65BF0, 0x64BD0, 0x6A130, 0x6AAC0
         |      | NONMATCHING (153, 15, 15, 15, 15, 17) | read only | no variants built
0x11900  |      | NONMATCHING (37)         | not attempted | mut.py cannot parse a HEADER_INLINE body
0xF29B0  | -    | NONMATCHING (234 -> 221) | mut + 6 | the sprite's colour read at each use; 211 with a `const float &` to an expression, not used. Not relinked.
0xF5D50, 0xF59B0 | | NONMATCHING (130, 134) | mut only | no better one-step edit
0xF7710, 0xF86A0 | | NONMATCHING | not attempted |

NEW RULES
1. Two locals each loaded from the same memory are different values for common-subexpression reuse, although they end up in
   one register. A shared base makes VC reuse `base + K` across groups (spills, bigger frame); copies `q = b1` do not help.
   Evidence: 0x22F60 with one base 300, with one base per group loaded from m_buffers[1] 2.
2. A long set-up of equal-size table entries is one inline setter plus loops. Test one uniform field order over the whole
   function before tuning entries one by one. Evidence: 0x22F60, 24 orders x 6 loop forms: busy/value/owner/size 300, value first
   305, busy/owner/size/value 388; per-entry tuning had stopped at 291 with eight different helpers.
3. When two pointers derived from one base sit in each other's registers, the number of uses decides. Moving one use to the
   other pointer flips them. Evidence: 0x12AC0 321 -> 198 (fadeOut from matrix instead of body), 0x1A2B20 454 -> 422.
4. A loop invariant written at each use instead of in a local before the loop gets another stack slot.
   Evidence: 0xF7C20 4 -> 0. The same edit changes nothing in 0xF6DC0.
5. Case ends: both copies written out with `break` keep the merged tail in the first switch (0x6B920 276 -> 51); one shared
   statement after an inner if chain gives a copy per arm (51 -> 36).
6. Stores through a named pointer to an array member keep an earlier scalar store in place (0x189D50 14 -> 0).
7. A field read into a local before an early compare can settle ECX / EDX much later (0x19B1E0 14 -> 2).

BEHAVIOUR
No behaviour difference from the game was found. Checked: 0x18A170 (the 0.0 at 0x18AAE5 is the `l <= 0.0f` test, present in
our source), 0x1A13F0 (fieldcheck's four floats are the same four constants loaded in another order), 0x1A4710 (its +8
field row is the same slot seen from another base register).

FORMS NOT USED
- 0x18B250: `e->trackData = e->splines; e->trackData += size;` 127, but it stores twice where the game stores once. A
  `return false;` before `e->mode = 0x17;` 113, which makes the store dead.
- mut.py hits that drop a store by writing to a local instead: 0x1A2B20 274, 0x1C340 241 and 221, 0x1A13F0 655, 0x18A170 591.
  mut.py should reject an edit that turns a member store into a store to a new local.
- 0x25CC0: `!= 0` in a ModeScores() helper 14 (h8p's note), wrong instructions.

MERGE ITEMS
- include/core/matrix.h, CQuat::ToMatrix: build/agent_h9c/f1.best holds the statement order that takes 0x13D10 from 100 to
  86. The header is shared by many TUs and none of them were checked.
- harness for 0x66C40 (flow_004): g_fe5501F4_, g_fe550886_, g_profile, g_sfx411BE4_, g_sfx411C15_, g_viewSlot4CFAD0_ and
  g_widgetMgr are undefined in its link.
- harness for 0x6B920 (flow_018): the relink scores 4 against the harness's 36; find the stand-in that differs first.

RELINK
One relink (h9c_1, on build/ltcgfull_h7): 0 lost against the snapshot in trafficmodels, world_001, flow_018 and boottask.
C_vt_003AAE48 and world_006 were compared with the harness scores only: 9/9 and 2. render_004 was not in it.
build/relink/h9c_1 is deleted.

CHANGED FILES
src/gamemodes/C_vt_003AAE48.cpp
src/world/world_001.cpp
src/world/world_006.cpp
src/world/trafficmodels.cpp
src/world/pickups.cpp (note only)
src/frontend/flow/flow_018.cpp
src/frontend/render/render_003.cpp
src/frontend/render/render_004.cpp
src/app/boottask.cpp
src/app/worldtime.cpp (note only)
src/app/app_001.cpp (note only)
src/fx/C_vt_003B122C.cpp (note only)
src/profile/profile_001.cpp (note only)
No header, harness, config or docs file was changed. No new symbols.csv rows.
