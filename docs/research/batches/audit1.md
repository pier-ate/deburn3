g3: do the functions that do not match yet behave like the game's?   (2026-12-25)
===================================================================================

RESULT: 130 open functions. 1 real behaviour difference (0xCF2E0, on-screen keyboard). 112 SAME on what was executed
(coverage is given per function; 27 of them are below 60 %), 5 SAME by reading, 2 rounding only, 10 not settled.
Nothing in src/, include/ or harness/ was changed. New: tools/difftest.py, tools/test_difftest.py.

1. REAL DIFFERENCE
------------------
0xCF2E0 CB3OnScreenKeyboardComponent::Func_CF2E0 (a key of the on-screen keyboard was pressed)
  Source  src/frontend/widgets/C_vt_003AB5A8.cpp:886-888
              void CB3OnScreenKeyboardComponent::Func_CF2E0(int type, int index)
                  const CFeIdPair *page = (const CFeIdPair *)&type;
          page->Is(..) then reads `index` through the address of `type`. That is undefined: only `type`'s address
          escapes, so the compiler may reuse `index`'s stack slot, and it does.
  Ours    harness build 0x10002957  mov byte ptr [esp + 0x18], dl     (altState = m_1A, stored over the low byte of the
          `index` argument: 4 pushes + return address, [esp+0x18] = second argument; EBP keeps the clean copy)
          then 0x100029D8 lea eax,[esp+0x20] / call Is (0xCD7D0) reads the damaged pair.
  Game    0xCF2FB   mov byte ptr [esp + 0xd], dl                      (its own slot; the argument stays intact)
  Effect  In the pair tests (4,1) symbols, (4,12) cursor left, (4,14) cursor right, the low byte of `index` is the alt flag:
          with alt off (0) none of the three keys is recognised (they fall through and type a cell character); with alt on
          (1) every key of group 4, the space bar too, counts as the symbols key. difftest: trial #1, page (4,2),
          alt = 1: the game types a space (0xCFA90(0x20)), ours toggles m_1B.
          Whether the PC port shows it depends on what its compiler does with the same undefined read; the port build
          was not inspected or run.
  Merge item (tested in scratch, build/agent_g3/cf_val/, made by build/agent_g3/mkcf2.py): pass the pair by value.
          a) include/frontend/C_vt_003AB5A8.h:53
               old:     void Func_CF2E0(int type, int index);
               new:     void Func_CF2E0(CFeIdPair page);
          b) src/frontend/widgets/C_vt_003AB5A8.cpp
               old: ::Func_CF2E0(int type, int index)
               new: ::Func_CF2E0(CFeIdPair page)
               old:     const CFeIdPair *page = (const CFeIdPair *)&type;
               new: (delete the line)
               in the body: `page->Is(` -> `page.Is(`, `type` -> `page.type`, `index` -> `page.index`
               annotation line 861: @@QAEXHH@Z -> @@QAEXUCFeIdPair@@@Z
               calls in this file: Func_CF2E0(g_fePageIds[N].type, g_fePageIds[N].index) -> Func_CF2E0(g_fePageIds[N])
          c) harness/frontend/widgets/C_vt_003AB5A8.drv.cpp:235
               old:     x->Func_CF2E0(v, v + 1);
               new:     { CFeIdPair pg; pg.type = v; pg.index = v + 1; x->Func_CF2E0(pg); }
          d) NOT tested: the other callers must follow (Func_CF2E0(w.m_page) for w.m_page.type, w.m_page.index), in
             src/frontend/online/ C_vt_003ABE14 :202, 003ABE54 :242, 003ABE7C :1319, 003ABF34 :2237, 003ABF94 :254 :598
             :1733, 003ABFAC :385, 003AC0F0 :190, eatos :302 :1237, online_004 :344 :825; src/frontend/screens/
             screens_014 :59, screens_017 :407, screens_019 :328 :442; and 11 harness stand-ins with (int type, int
             index): C_vt_003ABE14.state1, 003ABE54.pages, 003ABE7C.slot0, 003ABF34.pages, 003ABF94.pages, 003ABFAC.slot0,
             003AC0F0.pages, eatos.slot0, online_004.drv, screens_017.slot0, screens_019.menu. Compare these TUs before
             and after: a struct argument can change a caller's pushes.
          Scores in the scratch build: 0xCF2E0 133 -> 130, TU 28/30 as before, no function lost. In the scratch listing the
          alt flag goes to [esp+0xd] like the game's. difftest could not run this variant (the new symbol name has no
          game address yet), so the check there is by reading.
  Smaller fix that stays in one file, if d) costs a match: `CFeIdPair page = { type, index };` with page.Is(..).
          Correct too (difftest: that difference is gone, 5 rows left that need a flag byte other than 0/1), but the
          score gets WORSE, 133 -> 285. Adding CONV_STACK(index) alone does not fix it (same code).

2. NOT BEHAVIOUR, WORTH A LOOK
------------------------------
0xB1EA0 (C_vt_003ABF9C.cpp): the game calls 0x243A41 at 0xB223E, ours `atol` 0x2439E9. Believed to be atoi, same result; name not
        verified. difftest prints DIFF for it because of the other callee.
0xEFF90, 0xEF600 (C_vt_003AB4C8.cpp:374, 425, 440, 478): `((CVec4 *)&g_feFade)[n]` runs past g_feFade (declared 16 bytes; n
        reaches 0x110/16). Right only where the build puts 0x557890, 0x5578A0, 0x557990 directly behind 0x557880. Whether
        the port's data layout does that was not checked.
0x16D420 (ai_014.cpp): when 0x174740 (Point) returns without writing its out vector, both sides use an unset local, and the
        slots hold different old values. All CALLS/WRITE rows traced come from that (trial 273: every input equal up to
        the two calls). The game has the same unset read.
0x118410: branch target at 0x118888 differs only by block placement (both store 4 at that arm).

3. NOT SETTLED
--------------
0x115130 vehicle/surfaces.cpp    24 % covered. In our run the loop at 0x10006700 does not stop: its start address is mapped to
                                 the game, its end apparently not. Probably the tool; nothing after it was compared.
0x15F10  game/gameobj.cpp        our convention differs (game: EBX in, forwarded to 0x40820): not runnable
0x4B4D0, 0x5CA10, 0x73CE0, 0xBEC10, 0xD6D20, 0xD8530, 0xDDCF0, 0x194A80, 0x1A20F0
                                 no trial in which the game's own function returned normally: not runnable
                                 (0x4B4D0, 0x194A80 and 0x1A20F0 are used in a race: read these first)
The pseudo-C reading of step 4 was NOT done for any of these; the budget went into the tool and its false alarms.

4. VERDICTS       (difftest = tools/difftest.py, 400 trials / 18 s at most; % = instructions of the game's function executed)
-----------
SAME by difftest, 60 % and more
  1EFE0 95, 1F450 94, 21790 100, 2EF90 100, 32020 99, 33130 98, 488A0 100, 48C00 99, 4A470 100, 4D310 98, 4FCA0 100, 54D90 100,
  56300 98, 5B670 83, 5DD40 97, 5DFD0 89, 5F0A0 74, 7C060 72, 82010 100, 837F0 100, 90FC0 86, 9C360 75, A4220 100, A76D0 93,
  A9D10 99, BBB90 64, BCBA0 100, C8F10 85, CA8F0 79, CBE40 90, D2020 63, D3060 100, D4C80 98, DB4E0 61, E0250 100, E7A70 96,
  E84E0 76, ED530 100, EDDC0 100, F2010 98, F59B0 100, F9CE0 100, FA840 100, 105BD0 99, 1084E0 93, 10FCE0 100, 112E70 84,
  11ECF0 94, 123FD0 71, 125E20 99, 12A210 99, 12B390 95, 12D640 88, 12FEE0 99, 130C80 95, 131F60 97, 13DE10 77, 13FA60 100,
  13FE10 100, 149B30 100, 149DB0 100, 156AB0 99, 15F5E0 93, 16C4B0 86, 171E30 100, 175B10 68, 178630 85, 17E8A0 99, 17F360 100,
  17FB10 98, 183140 100, 184BE0 98, 195DD0 100, 1A7910 96, 1AF280 100, 1AF980 72, 1B2F90 78, 1BB6B0 70, 1C1060 73, 1CC910 85,
  E8BC0 88 (earlier run; 19 in the last)
SAME by difftest, below 60 %: a weak verdict, the rest of the function was not run
  1C340 12, 25CC0 43, 2A720 41 (1 trial), 2C640 3, 34130 19, 4A740 32, 54700 12, 58F80 9, 9BF20 18, 9C910 17, 118410 54,
  12C860 45, 16EC70 7, 176AF0 55, 178E10 56, 18F060 59, 1935F0 7 (54 earlier), 19D400 30, 1A3470 50, 1A4710 19, 1AB820 21,
  1AFC90 29 (98 earlier), 1C8510 51
Rounding only (FP)
  11C7C0 99 %
  11D460 95 %: 0x11E245 multiplies by 0.04 first, then by [ebp+0xC]; ours the other way round (0x1000BA06): last digit of [+0x9fc],
               [+0xabc], [+0x87c]. One WRITE row left that was not read.
SAME, tool rows explained by reading the listings
  16D420 (unset out vector, see 2), 26C20 (EDX is a junk register at a virtual call), 8BFF0 (0x641C0 faulted on one side only),
  EF600 (the harness does not define Draw2DTextB 0x1C51A0), EFF90 (see 2)
Probably SAME, only partly read
  B0AC0 70 % (1 crash in 135 trials, through a made-up function pointer), B1EA0 95 % (see 2)
  B53F0, 1CBE00, 146530, CE2B0: UNMAPPED = the function uses objects whose game address the tool does not know, so its rows prove nothing
  either way. CE2B0's rows look like glyph rows shifted by one in the mapping; not proved.
  F31E0 50 %: rounding, plus old stack contents behind ESI at 0xF32A4; its branch-map row at 0xF4FF3 was not read.
DIFFERENT
  CF2E0 (see 1)
Not settled: see 3.
(Counts in RESULT: "112 SAME on what was executed" = both difftest lists plus the seven "partly read" ones and 118410.)

5. STATIC TOOLS on the 130 functions
------------------------------------
argroles 0 rows, fieldcheck --args 0, --codeargs 1 (0xEF600, harness only), constset --signpairs 0, --tunables 0, switchcheck no wrong
case. Not explained: constset 0.53125 only in the game for 0x33130 and 0x34130 (0x33130 is SAME at 98 %); constset --cmpimm and
fieldcheck rows of 0xF31E0. 0xD4C80's cmp immediates (10 / 11) are two forms of the same loop count.
None of these tools sees the 0xCF2E0 difference.

6. THE TOOL
-----------
python tools/difftest.py 0x<va> .. [-v] [--time S] [--trials N] [--jobs N]     (docstring: method, verdicts, false alarms)
python tools/difftest.py 0x<va> --replay N --trace                             one trial with both call logs and writes
python -W ignore tools/test_difftest.py                                        ~45 s: SAME on 5 MATCH functions, and 5 of 5
                                                                               injected wrong displacements caught
Needs unicorn, the last harness builds and build/progress.json. All 130 functions: ~8 min at --jobs 8 --time 18.
A DIFF is a lead, not a verdict: 1 of about 20 was real. The mapping of our globals to the game's was fixed during the batch; the last
two fixes (constant before a table, a crash in mutate()) were re-run only on the functions they concerned.
Limits: runs the harness build, so it says nothing about a difference that only the port's or the final link's code generation has.

7. LEFT TO DO
-------------
- apply and measure merge item 1 with all callers
- look for the same pattern elsewhere: a parameter's address cast to a struct so that LATER parameters are read through it.
  Seen in a grep, not checked: src/cg1/render2d/render2d_005.cpp:1317, src/frontend/render/render_001.cpp:23,
  src/frontend/widgets/widgets_002.cpp:623, src/net/net_001.cpp:21, src/hud/C_vt_003AB32C.cpp:15 (`(X *)&invSize`, `&u`).
  They are most likely the same trick, and the listed functions may be MATCH here yet break in the port.
- the functions of section 3 and the low-coverage list

Proposed symbols.csv rows: none. Scratch: build/agent_g3/, build/harness/build__agent_g3__cf_*.
