esc98 (opus escalation): esc97's rule across the tree (NEED is judged before inlining; a W callee modelled wrongly)

Result: 0 new matches, 2 functions improved, no match lost.

Before/after per touched TU (tryfn/progress.py --force on each)
- frontend/screens/screens_022: 0/1 -> 0/1 (0x82FC0 score 262 -> 238)
- frontend/screens/awarddebug: 3/5 -> 3/5 (0x7ADF0 score 59 -> 8; BuildItems, RaiseGoalCounter, Adjust still MATCH)
- The tree total after the forced rebuilds is 2726 / 4248. That number includes other sessions' concurrent changes.

va | size | status | attempts | note
0x82FC0 | - | NONMATCHING 262 -> 238 | 5 | Cause: provider count. The game realigns (realign16 + pad) as a provider: W callees 0xC9240, 0xD3AF0, 0xEF170 and 0xEF600, plus the inlined Open's 16-aligned object. Ours reached SetItem 0xEF600 through the bool overload, a __forceinline forwarder (the esc97 mechanism). Calling SetItem with an int and adding CONV_ALIGN16_OBJ() in the hand-expanded Open block gives the game's frame. Left: `this` stays on the stack (game: EAX). Without ALIGN_PROVIDER in the driver, and with a pointer `this`, nothing changed (both reverted).
0x7ADF0 | - | NONMATCHING 59 -> 8 | 3 | Cause: the Setup 0xF0EA0 stand-in was not W, so Activate was not a provider (the game has `and esp,-8`, a pad and caller-pop `add esp,4` per call). ALIGN_NEED() in the awarddebug Setup stand-in fixes the frame. Left: the position of the `m_10 = -1` store. A `width` local made it worse (15, reverted).
0x70400 | - | NONMATCHING (unchanged) | 0 | Not an alignment cause. The game saves EBX+EDI and ours only EBX, so the pad is push parity. Register allocation is open.
0xB8850 | - | not attempted | 0 | The note already blames the driver (not an aligned provider). frontend/widgets has another session's uncommitted edit (widgets_007.cpp), so I left the directory alone.
0x674A0, 0x69210 | - | not attempted | 0 | Provider frames whose stand-ins for 0x828F0, 0x82FC0 and 0x26C20 are not shaped yet (the src notes say so).
0x74750 | - | not attempted | 0 | Its diff is mostly tail duplication of the text lookups; SetText is already W there.
0xA1560 | - | already padded | 0 | esc97's open candidate. It already has its pad; what differs is stack slots and block layout.
0x90C50 / 0x8E8D0 | - | no change tried | 0 | They use the bool SetItem forwarder, but they are NEED anyway through a direct SetPromptTexts call. The padscan hit was a `lea esp,[esp]` nop.

Experiments that changed no score (no edit kept)
- A W Setup 0xF0EA0 (an opt-in macro in screen_standins.h / online_standins.h, tested with /D) in the SS_F0EA0 drivers
  C_vt_003ABEE4, C_vt_003ABEEC, screens_012, screens_026, C_vt_003ABE9C and the ONL_SETUP_F0EA0 drivers
  C_vt_003ABE04, C_vt_003ABF34, C_vt_003ABF9C, C_vt_003ABFA4: every score the same. I removed the macros, so the
  shared headers end unchanged.

New matching rules (written to docs/research/ltcg-matching.md "esc98" and one line in docs/RULES.md)
- Overload forwarders are inline wrappers too. A bool argument picks SetItem's __forceinline (int, bool) forwarder,
  which hides W 0xEF600 from the caller's NEED test and provider count. Pass an int (0x82FC0).
- Setup 0xF0EA0 is W for its callers: all ~30 align for it, including MIXED-mode ones (0x86E70, 0x977D0, 0xADFE0), and
  the forwarder 0xF0E70 pads for it. Model its stand-in with ALIGN_NEED where a caller is a provider (0x7ADF0).
- alignaudit PAD/EBP classes are noisy. A prologue pad difference is often push parity (count callee-saved pushes
  first: 0x70400), and `push ebp` used as a register is reported as an EBP frame (0x85700).

Tooling (scratch, build/agent_esc98/)
- alignaudit.txt: tree-wide frame-class audit (544 lines).
- padscan.py / padscan.txt: per NONMATCHING function, pad/align rows on the game side vs ours in the diff. It is noisy:
  it counts `push edx`/`lea esp` too.
- scores.py <dir/tu> [tag] [-DMACRO]: per-function scores of a TU with optional /D macros, compared with a base run
  (a generalised build/agent_esc97/scores.py; normalises paths so the driver is not linked twice).

Split corrections: none.

Merge items for header owners
- include/frontend/C_vt_003AB4C8.h: the bool SetItem/SetItemOn forwarders hide W 0xEF600 from callers' NEED/provider
  tests. Callers that pad or align in the game should call the int overload. Checked so far: 0x82FC0 (fixed); 0x83270
  is MIS mode, no effect. Unchecked: the eatos 0x8E8D0/0x90C50 sites (NEED anyway) and the EF170 site (W itself).
- harness/frontend/screens/screen_standins.h SS_F0EA0 and harness/frontend/online/online_standins.h ONL_SETUP_F0EA0:
  the game's 0xF0EA0 is W for its callers, so a faithful model would add ALIGN_NEED. I did not add it, because it
  changed no score in the 9 drivers tested; revisit when a provider caller in those TUs misses its `and esp`.

Proposed symbols.csv rows: none.

Files changed
src/frontend/screens/screens_022.cpp
src/frontend/screens/awarddebug.cpp
harness/frontend/screens/awarddebug.activate.cpp
docs/research/ltcg-matching.md
docs/RULES.md
build/batch_esc98.json (claim file)
