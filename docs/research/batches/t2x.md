t2x (Opus escalation, wave i): which value gets which register, and when a constant is kept in one. STATUS: finished (turn budget)

va | before -> after | status | builds | note
0x21790 | 11 -> 0 | MATCH in the harness, in src; NOT in the link (17 -> 6) | 11 | plain C++: g_defaultDevice stored by an inline member that stores `this`
0x15F10 | 34 -> 0 | MATCH in the harness AND in the link, in src | 2 | plain C++: g_profile stored by an inline member that stores `this`
0xF59B0 | 31 (src unchanged), 14 in scratch | NONMATCHING | 21 (4 of them did not compile) | traced; cause known, no form found (below)
0x1CC910 | 17 (unchanged) | NONMATCHING | 0 | traced; the needed key order is known (below)
0x33130 | 19 (src unchanged), 6 in scratch z1 | NONMATCHING | 0 | traced, all registers explained; z1's last row (`and edx,0xff`) is instruction order: t1x's subject
0x130C80, 0x125E20, 0x1A7910, 0x13DE10, 0x5F0A0 | unchanged | not attempted | 0 | turn budget. Nothing is known about them from this batch

Part A is solved. Part B has the mechanism and a tool that reproduces the compiler's choice, but NO new match.

MECHANISM (C2.Dll 13.10.3077, base 0x10700000; read and traced only)
 1. Webs. One web = one value with its definitions and uses. 0x1077E132 makes ONE web per distinct constant and function (symbol kind
    0xD, hash table 0x10882050). Its key is the integer value, or for an address the symbol-INSTANCE pointer (operand+0x18).
    Constant webs span basic blocks; BLOCK_BORDER does not split them.
 2. Saving (web+0x40, 0x10782473): per block 2^byte[block+0xA6] * (use costs - definition costs). Use 0x107801C0, definition 0x1078002F.
      ordinary web: use 2, definition 2
      constant web: 1 for a store to a global, [reg+disp] or [reg+index]; 0 for a store to a plain [reg], a move to a register, a compare;
                    definition 1
    Saving <= 0: no register (0x107896AE). So ONE store of a constant stays an immediate and TWO share a register.
    Exception 0x10789715: saving + definition cost > 0 and a wished register is free: saving becomes 1, the web is coloured next. This is
    how 0x15F10's constant got EBX.
 3. Undo 0x10785300: a register that holds only constants, total saving <= 2, is given back and its uses are immediates again.
 4. Key (web+0x0C): sum over blocks of weight * N * (raw saving there); minus weight * N for a block the web only passes through.
    N = webs alive in the block.
 5. Order (0x10782B26, 0x1078482F): key descending; tie: first definition earlier in the code; tie again: higher web number.
 6. Register (0x107833F2): lowest cost among the free ones, ties in the order EAX ECX EDX ESI EDI EBX EBP / XMM0..XMM7.
    cost[r] = wishes of uncoloured neighbours for r, + 100 * saving of a neighbour that can only take r, - own wishes for r.
    No free register: split or spill, 0x10722CBB.
 Evidence: tools/regorder.py's model of 4 to 6 against the traced compiler, keys / registers in agreement:
      0x21790  8 of 8   / 6 of 6        0x15F10  38 of 38 / 31 of 31      0x33130  37 of 37 / 28 of 28
      0x1CC910 40 of 40 / 33 of 33      0xF59B0 (hz) 30 of 30 / 27 of 27
    It was only tried on these five functions and the toys. Spilling (0x125E20) was not studied beyond finding the address.

RULE R1: `this` of an INLINED MEMBER FUNCTION is another symbol instance, so another constant, than a plain `&g_obj`. `g_dev.MakeDefault()` with
  `{ g_defaultDevice = this; }` or `g_dev.Get()` returning this gives a second web. Two address immediates in the game where ours keeps one
  register = write one of the two stores as an inline member. Toys (build/agent_t2x/toya.py, toyb.py, toyc.py, 34 forms): only these member forms and
  another member offset separate; casts, references, pointer parameters, static getters, const pointers, array elements, struct copies,
  volatile, equal arms and placement new all give one web. tools/test_regorder.py --build repeats the core case.
  Scan for more candidates (build/agent_t2x/immstore.py: open functions with another NUMBER of stored address immediates than ours): 3 rows,
  0x32020 (game has 1 more, 0x41710 at 0x322C7), 0x105BD0, 0x1A20F0 (ours have more). None is the R1 pattern with certainty; not tried.

LEADS
 0x1CC910 (XMM1/XMM2 exchanged): zero must be coloured before 1000.0. Now zero has key 7 and 1000.0 key 10. Zero needs a key above 10, or
   1000.0 at most 6. One more counted use of the zero in a block with 2 live webs gives +4 (= 11); one fewer block that it only passes
   through gives +1 to +3. Not tried.
 0xF59B0 (from m16r's hz, 14): in the second strip size.x and nx both have key 80 and size.x wins because it is defined first (position 203
   against 201). nx has to come first.
   - nx written as `0.0f; nx -= size.x` or `0.0f - size.x`, ny too: no change (14).
   - volatile read of size.x into a local: no gain; it raises size.x, the wrong direction.
   - volatile read of nx for the second strip: the size.x / nx pair is right, but size.y, 1.0 and the two products rotate (49-57).
   - size exposed to asm (CONV_EXPOSE): size is read again at each use, worse.
   Needed: nx ahead of size.x without a higher key than size.y's. The third strip's sy (separate loads, `mulss xmm1,xmm2` order) is a second,
   independent difference that every form kept.
 0x21790 in the link: `mov eax,[g_411DC0]` comes before `mov [ebx+0x2E1F8],3`; in the game after it. AssignRef(state, 3) was neutral in the
   harness and left the link at 6, so it was NOT put in src.

TOOL
 tools/regorder.py 0x<va> [--src COPY] [--cls xmm|gpr|all] [--blocks] [--costs] [--save F | --load F]; --case FILE --sym S for a toy.
   Prints webs in colouring order with key, saving, positions, free registers, costs, wishes and the chosen register, and checks its model
   against the compiler (exit 1 on disagreement). It needs s1x's tools/c2dbg.py and tools/slotorder.py: land them together.
 tools/test_regorder.py: 4 model tests; --build adds a toy build and trace. 5 of 5 pass.

MERGE ITEMS
 a. docs/RULES.md, one line: "Two address immediates in the game, one register in ours: write one store as an inline member that stores `this`
    (0x21790, 0x15F10; tools/regorder.py)."
 b. docs/research/ltcg-matching.md: new section "t2x: register choice" from MECHANISM + R1, then docsplit.py. regorder.py's docstring cites it.
 c. Same file: m29r's inference "different blocks keep a constant's uses apart" is wrong (item 1); w16a's order rule gets the exact key (item 4).
 d. include/cg1/filedevice.h: a real member `void MakeDefault() { g_defaultDevice = this; }` for the local CDefaultDvdDevice in discerror.cpp;
    include/game/savegame.h: `void MakeCurrent() { g_profile = this; }` in SProfileRecord for the local SCurrentProfile in gameobj.cpp.
    The two local derived structs are my stand-ins; the member names are invented. Not tested in the headers.
 e. CLAUDE.md command list: a line for regorder.py (coordinator).

CHECKS
 harness: discerror 3 of 3, gameobj 53 of 53 at score 0; tuscore --cmp 0 lost. Tree 4158 of 4254 when it was run (other agents' work included).
 relink 1 on build/ltcgfull_i19 (both files): 4143 -> 4144, gained 0x15F10, lost 0; 0x21790 17 -> 6.
 relink 2 (scratch AssignRef copy of discerror.cpp): 0x21790 still 6. No relinks left.
 difftest: SAME for both; 0x21790 cover 100%, 392 of 400 trials ok; 0x15F10 cover 81%, 315 of 400 ok (the other trials gave no verdict that I
   looked into).
 xcuvals --operands: 0 rows. argroles: 0 rows. switchcheck: 0 rows. annbind src/app src/game: clean. gate t2x: 0 errors, 0 warnings.
 Not run: fieldcheck (nothing improved short of a match), padscan (no form here depends on a tie or a number).
BEHAVIOUR: no change.

FILES CHANGED: src/app/discerror.cpp, src/game/gameobj.cpp, tools/regorder.py (new), tools/test_regorder.py (new).
config/symbols.csv rows: none.
