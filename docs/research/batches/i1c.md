i1c: world, game modes, app, flow, profile, race, assets, track, cg1 fs/string/movie/timer
STATUS: finished. No new MATCH. 4 functions improved (483 -> 126 in the harness), 0 lost.

va | size | status | attempts | note
0x1B58E0 | 0x19E | NONMATCHING 177 -> 47 | ~4,300 generated | harness fault: XAPI counter and __allmul/__alldiv were /GL or naked bodies in the driver (new timer.xapi.nogl.cpp, support.lib); then ReadTicks inline, reference helpers on m_accum. Left: the game re-reads m_pending for the multiply and adds the high half in EDX
0x1C8F70 | 0x282 | NONMATCHING 111 -> 8 | ~2,400 generated | colour through a three-float struct, alpha stored through a reference. Left: one store ([out+0x38]) two instructions early
0x19D400 | -     | NONMATCHING 134 -> 26 | ~560 generated | corners b and c turned into weighted offsets in place, one operation per statement; also uncrossed their slots. Left: five scheduling rows in elements 3 to 6
0x156AB0 | -     | NONMATCHING 61 -> 45 | ~770 generated | rows 0/1 add row + product, rows 2/3 product + row
0x1B2F90 | 0x59  | NONMATCHING 36 | 1,188 generated | structure climb, nothing under 36
0x13D10  | -     | NONMATCHING 76 | 924 generated | CQuat::ToMatrix inline forms; best 75, not kept
0x19DDF0 | -     | NONMATCHING 17 | 1,299 generated | edge sums through structs / arrays / operators, nothing under 17
0x1F450  | -     | NONMATCHING 51 | 525 generated | per-case loop form, row helper, copy helper, zero type; nothing under 51
0x1C340  | -     | NONMATCHING 289 | 568 generated (runs of 97 and 471) | UnlockByKeys, loop heads and the 0x20 test together: 287 with g / c / i shared by both loops, not kept
0x1A2B20 | -     | NONMATCHING 29 | 115 generated | first model search in the second one's shape (count through this) with the other `this` uses varied: 29 at best
0x29140  | -     | NONMATCHING 18 | 159 generated | the two boost sums through structs, arrays, references, helpers: 18 at best
Source, diff and history read, no form built: 0x23DE0, 0x6D4C0, 0x167150, 0x1A3470, 0x1A3AE0, 0x2A720, 0x134D0, 0x18A170,
0x19F560, 0x1B33A0, 0x26C20, 0x166C90, 0x2B690, 0x1A6A30, 0x19FFA0, 0x19B890, 0x21790.
Not looked at: the rest of the pool (0x1A13F0, 0x1A4710, 0x1A20F0, 0x2C640, 0x25CC0, 0x6A130, 0x1EFE0, 0x6C410, 0x12AC0).
"Generated" counts climber and variant builds, which are not all distinct code.

LINK (one relink, build/relink/i1c, on ltcgfull_h20, the four changed units replaced, --score):
3,799 / 4,254, gained 0, lost 0. Link scores: 0x1B58E0 192 -> 51, 0x1C8F70 111 -> 8, 0x156AB0 96 -> 80, 0x19D400 134 -> 26.

RULES
1. A function that calls XAPI or 64-bit CRT helpers: check first that those stand-ins are native (.nogl.cpp, or support.lib for
   __allmul / __alldiv). LTCG sees the register use of a /GL stand-in. 0x1B58E0: the earlier forms were measured against such a
   driver; with native ones the old source scored 188, and the source then came down to 47.
2. A blend `a += (b-a)*u + (c-a)*v` on local copies: write it in place, one operation per statement (b -= a; c -= a; b *= u;
   c *= v; a += b; a += c). 0x19D400 134 -> 26. Statement order matters: adding b before scaling c 71, scaling b before subtracting
   from c 49, helpers taking b and c by value 167. The same steps in an inline over references give the same 26.
3. Three floats copied through a small struct are all loaded before the first store (0x1C8F70 111 -> 21); scalars, casts and
   arguments are not. A single store through a named reference then moves to the end (21 -> 8).
4. A counter read in an inline of its own frees the LARGE_INTEGER's slot (0x1B58E0 frame 0x10 -> 8); a field bumped through a reference
   helper fixed an EBX / EBP swap there (60 -> 47).
5. Operand order in unrolled matrix sums can differ per row: try all mixes, not only all-one-way (0x156AB0 61 -> 45, all swapped 109).
Rules 2 to 5 rest on one function each.

LEADS
0x19B890: f15b's diagnosis stands (JunctionAllClear must count as clobbering XMM0). 0x29140: only the copy into XMM1 is missing.
0x19F560: the game keeps the frame pointer and both counters in memory only.

CHECKS (after the last edit)
progress.py --force and tuscore.py --cmp against base_i: timer, movie_005, assets_003, worldstream, profile_001, and playercarrumble (its
harness includes worldstream.cpp) and water: 0 lost, no change outside the four functions. 0x1B5880 (Init) still MATCH with the
new driver. switchcheck, argroles, constset clean on the four units; annbind clean; websubst_check 16 replacements, 0 bad.

BEHAVIOUR: no bug found; the four rewrites compute the same values as before.
SPLIT CORRECTIONS: none. MERGE ITEMS: none. SYMBOLS: none.
CHANGED FILES: harness/cg1/timer/timer.xapi.nogl.cpp (new), harness/cg1/timer/timer.drv.cpp, src/cg1/timer/timer.cpp,
src/cg1/movie/movie_005.cpp, src/assets/assets_003.cpp, src/world/worldstream.cpp, src/profile/profile_001.cpp (note only).
