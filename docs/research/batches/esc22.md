esc22: switch lowering in VC7.1 /O2 /GL
=======================================

va       | size | status       | attempts | note
0x6EE00  | 0x75 | MATCH        | 1  | frontend/flow/C_vt_003AC17C: `case 3: return;` (was `case 3: break;`, dropped before lowering -> 3 labels -> dec chain)
0x68C50  | 0xA2 | MATCH        | 3  | frontend/flow/C_vt_003AC1DC: dead double temp (CONV_ALIGN_NEED) in case 0x19 keeps the label (byte table 3..0x1B) and is the 4th W for `and esp,-8`; ALIGN_NEED added to the 0x7EB60/0x7EF80/0x7EE90 stand-ins (harness/frontend/flow/flowscreen_standins.h, FLOWSCR_7EB60 block, used only by this TU)
0x1B4A0  | 0x10C| MATCH        | 4  | profile/profile_001: the table sends type 11, not 9, to the counts[4] arm (worker misread the byte table); `case 11:` -> 5 arms over range 11 -> byte table
0xE6160  | 0x71 | MATCH        | 5  | frontend/widgets/C_vt_003AB500: `case 1: return 0x35e;` as its own arm (same body as default), `default:` first in the source, `case 1:` last
0xB4930  | 0x152| NONMATCHING  | 9  | online/C_vt_003ABE64: reverted to the worker's version (47 lines). Switches in both inner cases give the game's dec chains + block order but EBX becomes a zero register; a single goto-shared failure block drops EBX (38 lines) but loses the game's second prefix. Constant-register count issue, not switch lowering
0x14E780 | 0x4B | NONMATCHING  | 6  | audio/audio_015: the game's cmp chain is an if-chain (switch gives a table). Real blocker is conventions: callees Func_150040/150260 take bool here (setne before push); the game pushes ECX raw (char flag). Making them char in trackaudio.h + stand-ins moved pos to the stack: the stand-ins need re-shaping first. Reverted

Matched 4 / attempted 6 / assigned 6. No regressions (per-function compare of progress.py TU runs for all six TUs + frontend/flow).

New matching rules (ltcg-matching.md "Switch lowering (esc22)", RULES.md "## Switch" line)
- 1-3 labels -> sub/dec chain (`sub eax,0` first for case 0); 4+ labels -> jump table (still a table at range 128,
  tree+subtables at 256). cmp-reg chains are if-chains; VC7.1 doesn't convert if-chains to switches.
- Labels are decided at lowering. An arm survives if it has any IL-making statement (`return;`, call to an empty
  inline, `if (x) {}`, dead local store, `+= 0`). Dropped: `break;`, `;`, `{}`, `(void)0`, `f;`, labels grouped
  with `default:`. A table entry that hits the exit/default block = a kept arm whose code died later.
- byte-index vs dword: t = distinct arms at lowering (shared labels count once), R = range: byte iff 3R > 4t + 12.
  Evidence: s04-s06, s08 (R8 t4 dword, R11 t5 byte / t6 dword, R12 t5/t6, R16 t8/t9, R25 t9 byte).
- Index bias = smallest surviving label; two dword entries on one block = an explicit arm with the same body as
  another (default), merged after lowering.
- Map every table entry (xbedata --as dword / --as byte) to its block before writing labels.
Experiments: research/phase4/switch/s01_count.cpp s02_empty.cpp s03_dead.cpp s04_byte.cpp s05_grid.cpp
s06_targets.cpp s07_game6.cpp s08_sparse.cpp (run with research/phase4/conventions/run.py -s <prefix> --dis).

Side finding (constant registers, for esc17 owners): in 0xB4930 every inner `switch` on a status value seems to add
zero uses (its dec-chain tests), tipping a 9-use zero into EBX; if-chains or fewer copies don't. Unverified with a
toy; worth a constreg experiment (c11) before relying on it.

Split corrections: none.

Merge items for header owners:
- include/audio/trackaudio.h: Func_150040/Func_150260 `bool flag` is probably `char flag` (0x14E780 pushes ECX
  without setne; 0x150040 reads it as a byte). Needs the audio_015 callee stand-ins re-shaped (pos=EBX) at the same
  time; not changed here.

Proposed config/symbols.csv rows: none (all addresses already named).
