h4l: front-end screens, continued (Opus escalation, 2026-12-22)

Result: 7 functions newly MATCH in the harness, 2 improved, 7 tried or read without a gain. 0 lost, no DRIFT line.

va | size | status (score before -> after) | forms tried | note
0x79590 | 744  | MATCH (51 -> 0)        | part 1 | h2l merge item A: SProfileRecord::IsTrackOpen is a member
0x9A3A0 | 1267 | MATCH (20 -> 0)        | part 1 | same
0x782F0 | 1178 | MATCH (48 -> 0)        | 2 form files | `g_feTextHeap += len`, own `need` local in case 5
0x72810 | 529  | MATCH (27 -> 0)        | 1 form file | no `held` local
0x89DC0 | 276  | MATCH (21 -> 0)        | 1 form file | state block whole before the fader block + the m_04 store in the game's place
0x81BB0 | 997  | MATCH (106 -> 0)       | about 120 | cases 19/21/22/24 set `text` and break to one copy after the switch; GoalBankText helper; sum order
0x769F0 | 662  | MATCH (100 -> 0)       | 12 | menu entries filled in by inlined setters (name, value, min, max, step)
0x82010 | 636  | NONMATCHING (54 -> 28) | about 60 + a 14 min climb | full member paths in the second loop, head order, both AssignRefs first
0x7F1E0 | 1816 | NONMATCHING (93 -> 87) | 17 | state stored before m_24 in case 6
0x85F70 | 1141 | NONMATCHING (17)       | 43 | annotation updated
0x759F0 | 949  | NONMATCHING (55)       | 24 | annotation updated
0xED6C0 | 476  | NONMATCHING (56)       | 12 | annotation updated
0x87F40 | 536  | NONMATCHING (25)       | 0  | diff and notes read only (60+ earlier forms in the docs)
0x76110 | 351  | NONMATCHING (36)       | 0  | diff and notes read only (frame `and esp,-16; sub esp,8` against `push ecx`)
0x78DD0 | 1360 | NONMATCHING (17)       | 0  | diff and notes read only (100+ earlier forms; dead frame dword)
0x8C920 | 1157 | NONMATCHING (85)       | 0  | diff and source read only (two unmerged calls of 0x8D490; third loop re-reads the list count)

NEW MATCHING RULES
1. Inlined setters. A run of member stores that VC schedules differently from the game can be one inlined setter call per
   object: each argument is evaluated before the object's first store. 0x769F0: name, value, min, max, step setters
   100 -> 0; the same stores written out in the caller, any order, 94-108; the setter with another store order 22-52.
   A setter with an `int` parameter also keeps a dword read of an int stored into a 16-bit field (InitList, 0x76B94).
   It is not general: setters for the cells / columns / hooks of 0x82010 are worse (67-219), 0xED6C0 is unchanged.
2. Set a variable and `break` to one use after the switch. For a tail shared by several cases, VC then merges the
   earlier identical code (a car look-up) too. 0x81BB0: 106 -> 19. Copies in every case, gotos and helpers: 97-274.
   The last case of the group can still need its own copy (case 25: with `break` 2, own copy 0).
3. A one-line inlined read helper (`GoalBankText(id)` = `g_textBank->strings[id]`) used at every assignment of a shared
   variable gives it another register: 0x81BB0 19 -> 8 (EAX to ECX, one instruction less). The last 8 was the masked
   operand order of a three-term sum (g_settingsCol0[0] + [1] + [2], not reversed); the harness prints it as "addresses
   map inconsistently".
4. `g_feTextHeap += len;` after `dst = g_feTextHeap;`, instead of `g_feTextHeap = dst + len;`, also matters for a
   VARIABLE length: the text pointer is spilled and reloaded as in the game (0x782F0 81 -> 8, then 0 with the FormatInt
   argument in its own local). The note near line 3186 of ltcg-matching.md says the rule only decides constant advances.
5. Reading a global flag and the member at every use, with no local copy, gives `this` the first callee-saved register
   (0x72810 27 -> 0; the operands of the compare the other way round give 1).
6. The inlined SetCurrentScreen state block (current screen, 55927F, timer, phase) goes whole BEFORE the fader block, not
   in the order the scheduler emits. In 0x89DC0 it only works with the later member store in its game position: 21 and
   28 for either change alone, 0 together.
7. h2l rule 2 (a member that never uses `this`) confirmed in the real header: 0x79590, 0x9A3A0.

BEHAVIOUR BUGS: none found.
SPLIT CORRECTIONS: none new (the source already notes that tu_split.csv cuts 0x769F0 at 0x76A10; it ends at 0x76C86).

LEADS / MERGE ITEMS
- Rule 4, untested: 0x73CE0 (src/frontend/screens/C_vt_003ABEBC.cpp:231, 397) and src/frontend/widgets/
  C_vt_003AB4B0.cpp:92 and :108 write `g_feTextHeap = x + n`.
- Rule 1, untested: other screens that fill CScreenItemI15 entries. SetIntItem, SetTimeItem, SetBoolItem and SetFuncItem
  are TU-local in screens_010.cpp; they could become members in include/frontend/screenmgr.h.
- 0x82010: left are the XMM2/XMM3 swap (zero / 0x3A35C4), EAX/ECX for EDX in the first two stores, one late m_2C store.

SYMBOLS: no new addresses. Existing config/symbols.csv rows whose notes are out of date (not edited):
  0x0001BCC0 is now SProfileRecord::IsTrackOpen (thiscall, `this` unused, ret 8); 0x00081BB0 says "not decompiled";
  0x00089DC0 says "nonmatching"; 0x00079590 says "not decompiled".
XDK functions newly used: none.

CHANGED FILES
include/game/savegame.h
src/profile/profile_001.cpp                        harness/profile/profile_001.drv.cpp
src/frontend/screens/C_vt_003AC0F8.cpp             harness/frontend/screens/C_vt_003AC0F8.drv.cpp
src/frontend/online/C_vt_003ABECC.cpp              harness/frontend/online/C_vt_003ABECC.drv.cpp
src/frontend/screens/C_vt_003ABFEC.cpp
src/frontend/screens/C_vt_003ABEDC.cpp
src/frontend/screens/screens_027.cpp
src/frontend/screens/screens_021.cpp
src/frontend/screens/screens_010.cpp
src/frontend/screens/screens_019.cpp
src/frontend/screens/C_vt_003ABEEC.cpp             (annotation only)
src/frontend/screens/screens_008.cpp               (annotation only)
src/frontend/widgets/widgets_009.cpp               (annotation only)

CHECKS
- progress.py --force --no-map on every changed TU, compared per function with a baseline saved before the edit: profile_001
  45/47, C_vt_003AC0F8 11/12, C_vt_003ABECC 9/14, C_vt_003ABFEC 4/4, C_vt_003ABEDC 1/1, screens_027 5/5, screens_021 9/10,
  screens_010 18/18, screens_019 18/19, C_vt_003ABEEC 9/10, screens_008 4/5, widgets_009 3/4. 0 lost, none worse.
- savegame.h users, sample: flow_003 3/7, gameobj 52/53, gamemodes_013 69/75, profiles 9/9, hud_008 4/6, loadscreen 42/44,
  savegame 14/14, C_vt_003AC0D8 4/4, widgets_007 7/17: 0 changed, 0 lost. The other users were not re-scored.
- grep IsTrackOpen in src, include, harness, port: only the member and its callers; no use in port/.
- PC port compile (portbuild.py --jobs 2, no --link): 546 of 546 TUs, 0 errors. After it only a number in a comment of
  screens_021.cpp changed.
- Not run (not allowed for this batch): ltcgfull.py, full progress.py. The seven matches are harness results only.
- Background jobs (the 0x82010 climb and the port compile) have both finished. Scratch: build/agent_h4l/.
