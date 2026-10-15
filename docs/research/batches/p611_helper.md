p611_helper: esc79 helper rule applied (0 new MATCH, 1 near-miss improved)

va | result
0xB8A10 Release (C_vt_003AB478) | NONMATCHING (score 16 -> 16; only "4 moved": game stores m_active=bl right after xor ebx before loading [this+0xc], ours sinks the store below the push esi/edi). No helper found: the same sinking shows in Init 0xB95B0 ([0xa]=1 sunk) and 0xCAE70-style Release functions. Tried: load into a local before the store, m_sprites[0] member instead of Raw<>, `int layer = m_layer` before the store, plus the earlier plain/volatile/char/int variants. The store is not constrained by a possible alias (it is a bool store at +0xA that the scheduler floats); a helper argument does not pin it.
0xCAEF0 Release (C_vt_003AB568) | NONMATCHING (unchanged, same 4-moved pattern; not edited).
0x97EE0 PollPrompt (C_vt_003ABE04) | NONMATCHING (unchanged). The remaining diff: ours hoists `mov eax,[esi+0x4c]` (m_persona) above the `jne` since both arms push it; the game loads it per arm in different registers (eax in the mode-1 arm, ecx in the ReportPlayer arm). Tried: swapping the arms (worse: 9 operand, 8 moved); earlier persona local, SendReportByHand helper. Source left as before.
0x983E0 Func_983E0 (C_vt_003ABE54) | NONMATCHING, improved: diff 21 operand + 4 regalloc + 2 moved -> 9 regalloc + 1 operand + 1 extra/missing. Fix: new static __forceinline ClearLowByteThenOr(int *dst, int bits) { *(char*)dst = 0; *dst |= bits; } called as ClearLowByteThenOr(&m_20, m_e4): the game reads m_e4 before the byte store (esc79). Left: game loads m_e4 after the m_04 store, ours right after m_0c; edx/eax/ecx rotation. Tried: helper also taking the m_08 store, and m_04+m_08 stores (no change).
Searched scores.tsv (<=20) in widgets/online: 0xD0060, 0xC3620, 0x92E70, 0x98370 (Slot0: this/EBX convention), 0xBC3E0: regalloc/convention diffs, not the esc79 pattern.

TU counts (progress.py, before -> after): C_vt_003AB478 2/6 -> 2/6; C_vt_003ABE04 2/6 -> 2/6; C_vt_003ABE54 4/10 -> 4/10. No MATCH lost. Not rebuilt: other harnesses (changes are in single TUs, rebuilt by progress.py).

New rule (candidate): `*(char*)p = 0; *p |= x` where the game reads x before the byte store is an inlined helper taking x as an argument (0x983E0); it fixes the byte-store order but not the position of the load relative to earlier plain stores.
Observation: MSVC sinks a bool/byte store of m_active below the first load+cmp in Release/Init of AB478/AB568 widgets, while the game keeps it first; no source form found yet.

Merge items: none. Split corrections: none. symbols.csv rows: none.
ctxpack/tryfn note: tryfn prints each requested function's diff BEFORE its "0x...: differs" header line (easy to misattribute).

Files changed:
src/frontend/online/C_vt_003ABE54.cpp
