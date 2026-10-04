p64_const report
va | size | status | attempts | note
0x0006AAC0 | 0x12f | NONMATCHING | 3 | Enter0: game defines the m_20/m_24 zero (ECX) before the mode load (EAX still holds g_session), then EBX zero later; ours EBX at entry. Tried u64 zero store, forceinline ClearStepFlags helper.
0x0006AC10 | 0x182 | NONMATCHING | 1 | Enter1: same pattern (game ECX for stores, separate EAX for loop i); tried float 0.0f stores (wrong, xorps+movss)
0x0006A7C0 | 0x10c | NONMATCHING | 1 | OnMessage: only the float probe (wrong); no new source found
0x00097E30 | 0xa3 | NONMATCHING | 2 | PollDone: game const 1 in EAX, mode EDX, this ECX; ours 1 in EDX, this/mode EAX. Dropping the mode local loses the early pop esi (worse). Reverted.
0x000776D0 | 0x1e5 | NONMATCHING | 3 | Slot0: probes only
0x000848A0 | 0x112 | NONMATCHING | 3 | Slot1: see rules
Counts: 0 matched / 6 attempted / 6 assigned. All four TUs re-run: no regression (6/11, 1/4, 3/5, 2/4).

New matching rules
- headdu 0x776D0: a use of the constant in the ENTRY block pins the register for the whole function (probe: one `g_fe_463C66 = true;` right after the phase check produced `mov ebx,1` before the m_chosen test, as in the game). Without an entry-block use, even 8 uses (6 + 2 duplicate stores) in the arms never gave a register. So the original has a use of 1 in the entry block (after cmp phase,5 and before/at the m_chosen test) that is not a visible store or compare; find it (maybe a compare against a register, or a bool local).
- 0x848A0 (inline CMusicPlayer::SetMode(1)): the header's five identical StopTrack copies each count `m_state = 0`; open-coding with shared labels `case 1..5:` gives immediates (like the game) but lowers to test/jle/cmp 5/jg instead of the game's 5-entry table with identical targets; two copies (cases 1,2,3,5 / 4) keep the table but still get EDI zero (4 zero uses incl. m_9B8 and the final store tip it; 3 do not).
- Enter0/Enter1/OnMessage: the zero register for m_20/m_24 is ECX in the game when EAX is still live (g_session) at the point it is defined; the xor is scheduled before the esi load. Ours defines it after, so EAX/EBX.

Split corrections: none.
Merge items: none (no include/ changes).
symbols.csv rows: none.
Pack gaps: tryfn.py prints each function's diff block BEFORE its header line (header follows its body); confusing when several functions differ. ctxpack did not list that Activate 0x774B0 and StatusMaskA/B are also NONMATCHING in the TUs.
