k2s (Opus): menu screens and flow, networking, last EA SDK functions
STATUS: finished (stopped at the turn limit). 2 new harness MATCHes; 1 of them confirmed in the link, the other needs one more link run.

va | status | before -> now | forms | note
0x06D4C0 | MATCH in the harness, link NOT confirmed | 79 -> 0 (link 76 -> 4 in the last relink) | ~150 | all 349 instructions agree in the link; see "Link"
0x06A130 | MATCH in harness and link | 8 -> 0 | 22 | player loops count in the finished parameter `value`; first `out` declared in the block of its call
0x082010 | NONMATCHING | 17 -> 8 (link 8) | ~150 | head stores plain in member order, no AssignRef; left: last m_2C = 0 three rows early
0x0828F0 | NONMATCHING | 17 | 31 | no gain
0x08BFF0 | NONMATCHING | 33 (link 86) | 80 | no gain; link gap explained below
0x073CE0 | NONMATCHING | 37 | 90 | no gain
0x073490 | NONMATCHING | 35 | 41 | types of `a` x five forms of the (f & 1) arm: 100-228
0x1BB6B0 | NONMATCHING | 49 | 76 | typed rows / split loads: 74 at best; the second loop alone comes out right with typed rows
0x0FAE00 | NONMATCHING | 54 | 14 | the two equal wide products: 89 at best
0x0FA840 | NONMATCHING | 88 | ~150 (many failed to compile in the first run, repeated) | 101 at best
0x103950 | NONMATCHING | 11 | 14 | last component, XMM0/XMM1 swapped; accessors, vector helpers, orders: all 11 or worse
0x0837F0 | NONMATCHING | 48 | 35 | per-cell field orders: 48 at best
0x080BD0 | NONMATCHING | 16 | ~60 | scheduler; every order of the screen stores gives 16
0x2255E0 | NONMATCHING | 46 | 31 | EA SDK; no pDst copy, no pHex, one counter, other pad order: 46-76
Read only, nothing built: 0x8C920 68, 0xFBF50 15, 0x1BEF30 17, 0x1B5E70 6, 0x103150 28 (same tail as 0x103950), 0x102610 6, 0x1B6E10 22,
  0x85F70 17, 0x7C060 15, 0x84570 4, 0x21C440 9.
Not attempted: 0x101790, and of the EA SDK 0x213280 (the fresh rewrite was not started), 0x21C750, 0x213770, 0x220C70, 0x220460,
  0x210BB0, 0x224400.
Counts: 13 of the 24 menu / net functions built (target was fourteen: one short), 1 of the 9 EA SDK functions built.

RULES
- Hidden temporaries can be counted. VC hands out EAX / ECX / EDX in turn, so a rotation of these registers from one row on says
  how many values, dead ones included, come before it. In 0x6D4C0 it showed a duplicated block (its name load took EAX) and one
  dead temporary per inlined JoinId call. 79 -> 0.
- The same block written in each arm is not the same as a goto to one block: VC merges the tails itself (0x6D4C0, three arms).
- A by-value struct parameter of a __forceinline wrapper orders the other argument's load before it (FormatUserName, 0x6D4C0).
- A loop counter can live in a finished parameter's home slot: reuse the parameter as the counter (0x6A130).
- AssignRef can hurt: in 0x82010 plain stores in member order gave 17 -> 8. Worth retrying at other AssignRef users.
- Link-only differences with equal instructions: two names for one object, or a table defined nowhere (the reference then resolves
  to 0x10000000, and two such tables in one function collide).

LINK (build/ltcgfull_i9, 3,928; two relinks, the limit)
- k2s_a and k2s_b: 3,928 -> 3,928. Gained 0x6A130. Lost 0xBA6A0, a function in a file I did not change; i1p, i1x and i2b record it
  going in and out of the link before. I did not look for the cause here.
- 0x6D4C0 in k2s_a: 4. g_onlineLocales was defined nowhere. Now defined in flow_019.cpp (12 strings read from 0x3A69E8).
- 0x6D4C0 in k2s_b: still 4. 0x463B74 (g_fe_463B74) and g_fe_463B70 + 4 are two objects in the link, the second landing on
  g_buddyClient. After k2s_b I changed the three uses to g_lobbyRace.m_ids[0]. The harness still gives 0. THIS LAST FORM HAS NOT
  BEEN LINKED: count 0x6D4C0 as a link match only after a run shows it.
- 0x8BFF0, 33 in the harness and 86 in the link: the game loads g_feColourSelected once before the name loop (0x8C084); in the link
  ours reads it per row, because only the harness's Utf8ToUnicode is a plain leaf. A local before the loop scores 61 in the harness;
  not tried in the link.

CHECKS
progress on the three TUs + compare with the baseline over my 1,301 functions: 1,267 match (was 1,265), 0 lost, 3 changed (above).
storec, constset, fieldcheck (0x82010), switchcheck (14 dispatches SAME), argroles, annbind: no rows. gate.py k2s: 0 errors.
branchmap on the three functions reported "0 functions checked" (wrong invocation or filter), so it says nothing; not repeated.
net_002.cpp and C_vt_003ABFB4.cpp got comment lines only; rebuilt, scores unchanged.

BEHAVIOUR: no difference found; none changed.
UNSAFE FORMS: none added.
MERGE ITEMS: none required. Leads: (1) the driver of C_vt_003AC164 and online_standins.h keep zero stand-ins for g_onlineLocales, fine as
long as they do not include flow_019.cpp; (2) other tables with no definition anywhere show up as unresolved in link.log
(g_fe_38DF64, g_goalTypes, g_specialEvents, g_menuButtons).
SYMBOLS (config/symbols.csv, not in the file):
0x003A69E8,g_onlineLocales,data,,confirmed,disasm,12 locale strings by g_language (en en ja de fr es it ko en pt nl sv)

FILES CHANGED
src/frontend/flow/flow_019.cpp, src/frontend/flow/C_vt_003AC150.cpp, src/frontend/screens/screens_021.cpp,
harness/frontend/flow/flow_019.drv.cpp (its zero g_onlineLocales removed), comments only: src/net/net_002.cpp,
src/frontend/screens/C_vt_003ABFB4.cpp
SCRATCH: build/agent_k2s/ (specs a1-o2, v.py, run.py, am.py), build/relink/k2s_a, build/relink/k2s_b
