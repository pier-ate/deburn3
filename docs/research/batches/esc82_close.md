esc82_close (Opus, near-miss scores 7-12)

Result: 3 of the 29 assigned functions matched (0x1A38F0, 0x197920, 0x151D0). 0x1A3A10, which was not
assigned but is in the same TU, also matched. 0x3D9E0 improved (7 -> 2 diff rows). The scores in this
file are the harness diff-row counts for each function, not scoreall weights.

va | size | status | attempts | note
0x1A38F0 | 121 | MATCH (9 -> 0) | 1 | PopPending: the guard clause `if (!d) return 0;` comes first and the body follows. The game emits test/jne/ret before the pushes. The wrapping `if (d) {..} return d;` jumped to the shared epilogue instead.
0x1A3A10 | - | MATCH (bonus, same TU) | 1 | AdvanceRouteCursor: the same guard-clause fix.
0x197920 | 190 | MATCH (12 -> 0) | 3 | The float window test is `!(p->time > field + g)`, reading the field twice with no `mark` local. With the local, the sum went into a new XMM register (g + mark). `t <= lim` gave comiss lim,[t] / jb instead.
0x151D0 | 261 | MATCH (11 -> 0) | 1 | The esc79 rule: an inlined FeBufInit(b, base, size) helper, `read = base; end = read + size; write = read; active = true`. The size global is evaluated before the pointer stores.
0x3D9E0 | 176 | NONMATCHING (7 -> 2 rows) | 3 | A RefreshViewBlock(gm, target) inline helper with a 0 dummy ECX. All 3 game callers of 0x40660 store +0x99C between `push gm` and the call. Left: `lea edx,[gm+0x500]` comes before `push gm`. Under R9 the game probably declares gm before block (or gm is `this`); see merge items.
0x24A40 | 216 | NONMATCHING (unchanged) | 2 | An inlined SetBoostLevel(bar, level) helper (size, rate, mult, minFill) gives the game's load and store order, but size lands in XMM0 (the game has rate in XMM0). Putting rate first gives the right registers but stores rate first. Reverted. 6 variants are in build/agent_esc82_close/v24a40.txt.
0x1B7D80 | 187 | NONMATCHING (unchanged) | 1 | Declaring NetPeerAssign as (id, table) keeps the callee 0x1B6BF0 a MATCH but does not move `mov eax,ebx` after `push esi`. Reverted (netpeers.h is back to its original text).
0x5AA60 | 420 | NONMATCHING (unchanged) | 1 | 5 head store orders tried (m_13 first, an `a` local, floats first): all worse, 4-6 rows against the current 2.
0x1DFC0 | 137 | NONMATCHING (unchanged) | 2 | A pure ECX/EDX swap that persists through every shape tried: a levels pointer, stores from a flag variable, a KeepBest tail helper, a whole-arm helper, a bool flag.
0x1B5BC0 | 150 | NONMATCHING (unchanged) | 3 | The year and minute remainders `x - q*K` are imul +K / sub in the game, imul -K / add in ours. `%=` gives div. A local K, unsigned locals, a written-out negated add and computing m_second directly change nothing.
0x158080 | 152 | NONMATCHING (not changed) | 0 | Analysis only. Every caller passes event in ECX (0x1584E7, 0xD7016, 0xD8257, 0xD8A3A). Ours picks EAX because our CgsID pair has lo in ECX and hi in EAX, where the game has lo in EAX and hi in ECX. Not tried.
0x53AA0 | 196 | NONMATCHING (unchanged) | 1 | An AddChild-style inline helper storing parent and pos through the block: still 5 rows.
0x26C20 | 115 | not attempted (analysed) | 0 | g_session is loaded into EDX in the game, EAX in ours. lookalike found no matches.
0x1C8C10 0x1587E0 0x485F0 0xFB810 0x48800 0x188CF0 0x5FB20 0x101790 0xFFDD0 0x1BB040 0x1B3210 0x53DE0 0x1AD00 0x1A8EE0 0x279C0 | - | not attempted | 0 | Diffs collected in build/agent_esc82_close/d_*.txt. The listed causes have been tried before; no new lead.
0x2AEA0 0xFE170 | - | not attempted | 0 | tryfn's status line for these was not found (maybe a renamed symbol, or already matching); skipped.

New rules (in docs/RULES.md as the esc82 line, and in docs/research/ltcg-matching.md "esc82_close"):
- When the game does `movss xmm0,[f]; ucomiss xmm0,K; ...; addss xmm0,[g]`, there is no local: read the field twice. A copy local puts the sum in a new XMM register. `comiss t,lim / ja` = `!(t > lim)` (0x197920).
- A store between `push` and `call` at every caller of a callee = an inlined wrapper around that call (0x3D9E0 and its siblings 0x135C7 and 0x1AE7AB).
- esc79 helper rule confirmed again: 0x151D0.

Merge items for header owners:
- include/render/water.h UpdateViewBlock: the game sets up EDX = block before `push gm` at all 3 callers. Try R9 with gm declared before block, or gm as `this`. Shared with src/app/boottask.cpp:588, harness/app/boottask.render.cpp and harness/debug/entitymgr.lobby.cpp. src/app/boottask.cpp (0x135C7) could also use the RefreshViewBlock shape.

Split corrections: none.
Proposed config/symbols.csv rows: none (no new addresses).

TU counts (before -> after; ledger, rebuilt with progress.py --force):
app/feloadtask 8 -> 9 / 12
score/score 49 -> 50 / 73
world/trafficmodels 32 -> 34 / 66
render/water 7 -> 7 / 20
gamemodes/gamemodes_007 64 -> 64 / 76 (edit reverted)
cg1/online/online_001 32 -> 32 / 44 (edit reverted)
net/netsession 15 / 24 (includes netpeers.h, whose edit was reverted to identical text)
No MATCH lost.

Files changed:
src/world/trafficmodels.cpp
src/score/score.cpp
src/app/feloadtask.cpp
src/render/water.cpp
docs/RULES.md
docs/research/ltcg-matching.md
(src/gamemodes/gamemodes_007.cpp, src/cg1/online/online_001.cpp and include/cg1/netpeers.h were edited and then reverted to their original text; git diff shows no change.)
