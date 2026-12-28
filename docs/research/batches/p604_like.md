p604_like report. Result: 0 matched / 9 worked / 20 assigned. All edits reverted; no source file differs from the start state (TU counts unchanged: tree 2626 matched, progress.py online_009/net_013/net_014/C_vt_003AC7CC/C_vt_003AC6F8 all rebuild/cached clean).

va | size | status | attempts | note
0x1BE9B0 | 0xa7 | NONMATCHING | 1 | inline both search loops (no FirstLiveMsg helper): worse (67 insns vs 61); reverted. Original keeps slot base lea after the count test; ours hoists lea into EDI.
0xFE170 | 0x69 | NONMATCHING | 1 | pure regalloc (player ESI/EDI swap); `off + g_snapshotInData` operand order: no change; reverted.
0xFE520 | - | NONMATCHING | 4 | operand-only (22 rows: loop base slot+0x14 vs orig slot+0x16). Finding: the base is the address of the 3rd store in SOURCE order (m_14 3rd -> +0x14; m_15 3rd -> +0x15; m_16 3rd -> +0x16, which gave 3 operand rows) but then emission order follows source (16,14,15,17) so 3 rows remain. Pointer form b=&m_16 gives base +0x15. Left at the original order (22 rows). Hint for next attempt: need 3rd store at +0x16 yet emitted order 14,15,16,17.
0x2D5B0 | - | NONMATCHING | 0 | looked: orig keeps `add ecx,8` explicit (current is CStageBase*, setup = current+8 not folded); no cheap source form found.
0x1B2B0 | - | NONMATCHING | 0 | zero register (orig re-zeroes EAX/ECX after rep stosd, ours holds EBX); earlier note stands.
0x1C8C10 | - | NONMATCHING | 0 | 2 moved rows (`add esp,0x38` position); earlier note stands.
0x137D90 | - | NONMATCHING | 0 | 1 operand row: orig null-voice exit jumps to a separate final epilogue (je 0x137e18), ours tail-merges onto the Stop path's epilogue; earlier note lists forms tried.
0x1B5E70 | 0x? | NONMATCHING | 1 | 2 moved rows: m_14 store must land between the 2nd and 3rd strncpy arg pushes; moving m_14=0 later in source only reorders the stores (worse); reverted.
0x1BB040 | - | NONMATCHING | 1 | regalloc/stack-slot (end must live in the `first` param slot [esp+0x40], i in a new slot [esp+0x10]): `i=first; first=i+count; i<first` made it worse (41 regalloc rows); reverted.
0x1B8CE0 | - | NONMATCHING | 0 | looked only (9 operand 7 regalloc; loop counter lives in [esp+0xc] in the game, EBP in ours; same family as 0x1BE9B0).
0x1B26F0 | - | NONMATCHING | 0 | large (222 insns, 55 operand 34 regalloc 24 missing): not attempted.
0x147700 / 0x147CE0 | - | NONMATCHING | 0 | prior agents tried 5+ forms (store-before-load scheduling); not retried.
0x2B3B0 | - | NONMATCHING | 0 | prior notes list 4 forms for the ESI/EBX role swap; not retried.
0x44470, 0x178AD0, 0x175190, 0x10F8D0, 0x151D30, 0x168BF0, 0x2D5B0 (see above), 0x1B2B0 | - | not-attempted | 0 | budget spent on probing; these all carry long prior NONMATCHING notes (scheduling/regalloc).

Before/after TU counts: unchanged (no net change; every edit reverted).

Files changed: none (net result). Edited and restored: src/cg1/online/online_009.cpp, src/net/net_013.cpp, src/net/net_014.cpp, src/cg1/online/C_vt_003AC7CC.cpp, src/cg1/online/C_vt_003AC6F8.cpp.

New matching rules:
- R-store-base: for a run of constant stores through a strength-reduced loop pointer, MSVC 13.10 anchors the pointer at the address of the 3rd store in source order (0x1FE520 ResetSlots: 3rd store m_14 -> base slot+0x14, m_15 -> +0x15, m_16 -> +0x16). Emission order follows source order, so base and order cannot be decoupled by reordering alone.

Split corrections: none.
Merge items: none.
Proposed symbols.csv rows: none.
Pack gaps: tryfn output prints each function's diff block BEFORE its "0x... name: differs" label (easy to misattribute); ctxpack for 0x1B5E70 / 0x1B2B0 etc. lacked a size/source line when the look-alike was only 66-71%.
