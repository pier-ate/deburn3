i2x: front-end widgets, the pass after i1x

Before = build/agent_i2x/base.json (tuscore of the 457 widget functions, 376 at 0). After: 376 at 0, no function worse.
21 targets: 0 new MATCH, 3 improved, 5 tried without a gain, 13 with no variant built (8 of them read against the game).

== Results (harness scores; sizes not listed)
va       | status      | builds | note
0xCE2B0  | NONMATCHING | ~230   | 759 -> 688. Every cell store through its full path (KeyCell(this, i).x), no `first` / `k` / `t`
         |             |        | locals; the enabled flag as one offset. `i` assigned per draw arm 920..1210; the arrow arms first or
         |             |        | apart 1150..1174; cell references kept 793. Left: the game threads each enabled arm into its draw arm.
0xCE080  | NONMATCHING | ~190   | 73 -> 53. Page id by value (below), the 8 through a pair pointer, `> 1` for `>= 2`.
0xCE140  | NONMATCHING | ~250   | 50 -> 48. Page id by value, `> 7` / `> 1` for `>= 8` / `>= 2`.
0xCF2E0  | NONMATCHING | ~400   | 133, not changed. By value it is 130 in its plain form; 80 only with forms that do not follow the game's
         |             |        | code (e.g. `(int)!x != 0`, `m_18 = (bool)(m_18 ^ 1)`), not landed. Needs the signature change below.
0xCD7F0  | NONMATCHING | ~100   | 69. The order of the 4th unrolled pass is unexplained.
0xCF820  | NONMATCHING | 55     | 33. Left: the early `mov al,[ebx+0x3a]`.
0xED140  | NONMATCHING | ~130   | 25. Lower numbers (18, 24) only with signed bitfields, whose code is not the game's: not landed.
0xCCC90  | NONMATCHING | 50     | 131. Zero register: ours EBX, the game EDI.
0xE3980 0xF1DB0 0xEB5E0 0xEBE20 0xEDDC0 0xE5570 0xBDD90 0xB53F0 | not-attempted | 0 | read against the game only
0xEAC60 0xC07E0 0xBF860 0xE9C50 0xB6F90 | not-attempted | 0 | call budget used up; only their notes were read

CAUTION on 0xCE080 / 0xCE140: `> 1` / `> 7` mean the same as `>= 2` / `>= 8` for ints, but the game compares with 2
(`cmp ecx,2; jl`), so they are not the source's form. They only give a shared constant another use. With `>= 2` 0xCE080 is
73 even with the pair, and 0xCE140 is 92: both gains rest on them. The pair itself is backed by the game's code.

== Rules
1. A struct passed by value. Two pushes of adjacent members, re-read after a store to one of them, mean one by-value
   struct parameter, not two ints (0xCE080: store the index, load type and index, push both; 0xCF2E0 passes its
   parameter's address on to Is). In the callee use the parameter's fields in place: copying them to locals cost
   0xCF0D0 its match (0 -> 29).
2. i1x's rule 3 (full indexed member paths instead of reference locals in record-filling loops) holds for 0xCE2B0, but
   only as a whole: the tail alone was worse (759 -> 794), with the enabled chain too 688.

== Signature
Func_CF0D0(bool, int, int) is now Func_CF0D0(bool, CFeIdPair). The header has the new declaration next to the old one
(added declarations only). 0xCF0D0 and its callers 0xCDF80, 0xCDFC0, 0xCE000, 0xCE040, 0xCE200, 0xCE250 stay at 0.

== Merge items
1. include/frontend/C_vt_003AB5A8.h: remove `Func_CF0D0(bool flag, int type, int index)`; no definition or caller is left.
2. Func_CF2E0(int, int) should be Func_CF2E0(CFeIdPair), and Is should take a CFeIdPair. Callers of CF2E0:
   src/frontend/online C_vt_003ABE14, ABE54, ABE7C, ABF34, ABF94 (3), ABFAC, AC0F0, eatos (2), online_004 (2);
   screens_014, screens_017, screens_019 (2). Harness bodies: online C_vt_003ABE14.state1, ABE54.pages, ABE7C.slot0,
   ABF34.pages, ABF94.pages, ABFAC.slot0, AC0F0.pages, eatos.slot0, online_004.drv; screens_017.slot0, screens_019.menu.
   In the scratch builds the page selectors at 0 kept their score with it. The callers outside widgets/ were not built.

== Checks
- progress.py --force --no-map on C_vt_003AB5A8.cpp: 3830 / 4254, the same total as before.
- all.py cmp over the 457 widget functions: only the 3 above, plus 0xE12D0 and 0xD5AD0, which are agent i1w's.
- switchcheck SAME; constset 0 rows; argroles no crossed arguments; websubst_check 16 replacements, 0 bad.
- relink i2x against ltcgfull_h20 with this one object replaced: 3799 -> 3799, 0 gained, 0 lost.
- Not run: a PC port build.

== Files changed
src/frontend/widgets/C_vt_003AB5A8.cpp
include/frontend/C_vt_003AB5A8.h (one declaration added)

== Behaviour bugs
None found. symbols.csv: no new rows.
