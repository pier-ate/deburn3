i3x: front-end widgets, the pass after i2x

Before = build/agent_i3x/base.json (tuscore of the 457 widget functions, 376 at 0). After: 6 improved, 0 new MATCH, 0 lost.

== Results (va | size | status | score | builds | note)
0xEAC60 | -- | NONMATCHING | 390 -> 291 | ~260 | texts / cellA / cellB / list have six entries, carIdx / frames five; mode 0 has no default arm (rec is a
        second pointer set per arm; unset otherwise: UNSAFE FORM, guarded with a clean #else); store order in modes 0 and 2; cur not exposed
0xB5D80 | -- | NONMATCHING | 279 -> 191 | ~115 | case 17's mode CONV_EXPOSEd (stays in extra's slot), case 18 with one text variable
0xB6F90 | -- | NONMATCHING | 766 -> 691 | ~205 | half extents scaled in place (no sx / sy locals), glowSz exposed, text pass with its own locals
0xEBE20 | -- | NONMATCHING | 104 -> 45  | ~1500 (cut copy, <1 s each) | owner CONV_EXPOSEd + `int parent = (int)owner` per row for the two Allocs (both needed)
0xEDDC0 | -- | NONMATCHING | 92 -> 46   | ~600 | the row's end cap is 500 wide, not 110 (BEHAVIOUR BUG); image size declared before pivot
0xE33B0 | -- | NONMATCHING | 53 -> 38   | 172 mut | second row loop: the label read off the array at each use, no sprite local (44); x computed before the position copy (38)
0xF1DB0 | -- | NONMATCHING | 67 | ~280 | loop forms with a used / ignored / exposed counter; none counts up together with the walked pointer
0xEB5E0 | -- | NONMATCHING | 61 | ~190 | escapes of the column globals, FeListText / FeListTextAt climbs
0xBDD90 | -- | NONMATCHING | 38 | ~250 | climb over eases, sums, tests; mut's 33 changes the maths ((3-2s)^3): not used
0xE5570 | -- | NONMATCHING | 115 | ~95 | row helper / zero sharing climb on the full TU (the cut copy scores differently, not usable)
0xE84E0 | -- | NONMATCHING | 49 | ~785 | dt reload at the join; nothing below 49
0xE3980 | -- | NONMATCHING | 60 | ~380 | helper / loop / layer climb: 59 is the best, not kept (one row, no reason behind it)
0xB53F0 | -- | NONMATCHING | 70 | 132 mut
0xE8BC0 | -- | NONMATCHING | 53 | 22 mut of 256 (time limit)
0xD2020 | -- | NONMATCHING | 38 | 50 mut of 126 (time limit)
0xE7A70 | -- | NONMATCHING | 20 | 24 mut of 45 (time limit)
0xED6C0 | -- | NONMATCHING | 20 | 82 mut
0xBEC10 | -- | NONMATCHING | 18 | 69 mut
0xC07E0 | -- | NONMATCHING | 12 | 34 mut
0xBBB90 | -- | NONMATCHING | 9  | 60 mut
0xCC080 | -- | NONMATCHING | 8  | 112 mut of 161 (time limit)
0xE9C50 | -- | NONMATCHING | 8  | 23 mut
0xECB60 | -- | NONMATCHING | 8  | 62 mut of 176 (time limit)
0xCBE40 | -- | NONMATCHING | 6  | 41 mut
0xED530 | -- | NONMATCHING | 4  | 41 mut
0xBFCB0 | -- | NONMATCHING | 4  | 89 mut
These 13 got only the automatic one-step mutations, no hand-designed forms.
0xF1410 (30), 0xD0860 (27) | read only, no builds: scheduler ties around spills, heavily explored before
0xBF860 (8), 0xEA640 (4), 0xE99A0 (4) | read only, no builds: all rows are the root free's ECX/EDX push tie (esc563 class)
"mut" = one-step source mutations, every one a real build (build/agent_i3x/muts1.log, muts2.log).

== New rules (evidence)
1. A local that starts as a copy of a parameter and is reassigned in some arms: when the game stores the constants to the
   PARAMETER's slot (`mov [ebp+8],2`) while another local has the callee-saved register, CONV_EXPOSE(local) keeps it there
   (0xB5D80 case 17: ~80 rows). Assigning the parameter itself is worse (335 on the same base).
2. An address-exposed owner plus a plain copy per loop row (`int parent = (int)owner;`) gives the game's "reload from the
   slot into EDI once per row, then use twice". Neither half alone moves the score (0xEBE20: 104 / 104 / 45).
3. Array extents show in the frame: slot distance / 4 = element count, also where the loop fills fewer (0xEAC60: 6, not 5).
   A `mov r,[slot]` where no store precedes on the default path = an unset local's own spill slot, not a parameter read.
4. `imul i,K` in a loop where ours walks a pointer: ~75 source forms did not stop VC's strength reduction (0xB5D80 case 6);
   an index it cannot reduce (`i & 1`) reproduces the rest of the case (92 with rule 1). Not used: the game has no `and`.
   Whatever blocks the reduction in the original leaves no instruction behind. Open.
5. constset misses a wrong constant when the right value also occurs elsewhere in the function (0xEDDC0's 110 for 500);
   build/agent_i3x/storec.py compares the constants STORED to memory instead. Unchecked leads outside the widgets:
   0x14A710, 0xA1AC0, 0x90FC0, 0xACB90 (may be artefacts).

== Behaviour
0xEDDC0: end cap width 500 (game loads 0x3A2808), was 110. Visible in play.
0xEAC60: a `cur` above 3 in mode 0 used (char *)cur as the record pointer; the game leaves rec unset there. The #else build
uses the first record table. No caller seen passing such a value.

== Unsafe forms
0xEAC60 `char *rec;` unset outside cases 0-3: `#if defined(_M_IX86) && _MSC_VER < 1400`, else initialised to base.
(0xB5D80 case 17's unset `text` was there before this batch and has no guard.)

== Checks
progress --force --no-map on widgets_0* and C_vt_003AB588; all.py cmp: 0 lost over the 457 widget functions (the other gains
it lists are i2w's). constset: 0 rows. switchcheck run per function. argroles: 0 rows (13 paired sites). No harness file changed.

== Link
One relink (build/relink/i3x, ltcgfull_h20 with the four changed objects replaced; before 0xE33B0's last step 44 -> 38).
3799 -> 3798 as printed: gained 0xEC2E0 (widgets_007); lost 0xCF0D0 and 0xFF650, both in files I did not replace. i1n, i2p,
i2v and i2w report the same two rows: symbols renamed in the sources after the snapshot. I did not re-check that myself.
Scores in the link, old -> new: 0xB5D80 279 -> 191, 0xEBE20 120 -> 31, 0xB6F90 766 -> 691, 0xEDDC0 90 -> 44, 0xE33B0 120 -> 111.
0xEAC60's link score was not read (the symbol lookup failed).

== Merge items
None. No shared header changed. No symbols.csv rows.

== Files changed
src/frontend/widgets/widgets_002.cpp, widgets_007.cpp, widgets_011.cpp, C_vt_003AB588.cpp
