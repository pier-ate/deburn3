p574_entry: esc60 checklist on the remaining "draft's entry is wrong" pairs
Outcome: 0 pairs solved. 3 pairs retried in a lab (race_001 0x1662A0, corona 0x187E40, score SlamImpl 0x1989A0), causes
sharpened and recorded in the drafts' notes (comment-only edits). 6 pairs not attempted (budget: each needs a body rewrite).
TU counts before -> after (progress.py --force): race_001 19/41 -> 19/41, corona 13/54 -> 13/54, score 49/73 -> 49/73.

va | size | status | attempts | note
0x1662A0 / 0x1659A0 -> Update 0x165940 | 0x23D | NONMATCHING, kept B3_MVP | 1 (+2 esc60) | Reading p+0x94 into a local first (the game loads p first, `mov ebx,[ebp+8]`) does not stop `add ebx,0x10` folding; this still arrives in EDI. 18/41 visible. Needs p and p+0x10 to be separate live values (game: EBX/EDI), no source form found.
0x16E5E0 AddBox / 0x16EA40 | - | not attempted | 0 | esc60: body needs matching work.
0x10DD20 / 0x10DCA0 | - | not attempted | 0 | esc60: body needs matching work (spilled this, frame 0xC8 vs 0x124).
0x41480 FeViewPassA / 0x42AD0 | - | not attempted | 0 | draft is a loop form and the one-quad variant is unwritten; a full rewrite.
0x118E60 / 0x118E30 | - | not attempted | 0 | the game copies member by member (movaps rows, CCarStateBlock::operator= 0x119A10 for +0x300, byte/dword runs to +0x4FC and more, two 12 x 0x40 loops); the draft is memcpy. Needs the full struct layout of the 0xF88 block.
0x44170 DrawSparkList / DrawSparks | - | not attempted | 0 | cause is BeginPush inlined by the lib (note in src), not an entry issue.
0x1989A0 SlamImpl / 0x1979E0, 0x197BE0 | 0x? | NONMATCHING, kept B3_MVP | 3 | Lab build/agent_p574/s (stand-in removed, `#if 1`): ScoreMarkMet 0x1979E0 stays MATCH, only 0x197BE0 is lost (48/73 vs 49). Ours: other (first declared) in EAX, mine on the stack; game: mine=EAX copied to EBX. CONV_STACK(other/arg/flag) -> everything on the stack. Aligned body re-homes Func_140480/140610 (pos=ECX car=EAX vs game pos=EAX car=EDX) and Func_197F90; static __forceinline wrappers (checklist a) for those three calls did NOT restore them. Header declaration order (other,arg,flag,mine) is shared, so `mine` can't be declared first.
0x187E40 / HitSound 0x186BB0 | - | NONMATCHING, kept B3_MVP | 2 | Lab build/agent_p574/c: ours fx in EAX (copied to ESI), this on the stack; CVec4 loads of car+0x160/+0x170 come out as dword copies where the game uses movaps (whole-body allocation differs). Removing the named locals f/car (macros) changes nothing. 12/54 visible (HitSound lost).
0xEF600 SetItem / 0xF0CB0, 0xF0CF0 | - | not attempted | 0 | XMM6 vs XMM5 for x; not tried.

New rules / findings
- SlamImpl-type pairs: the lab recipe is: copy src + drv to build/agent_p574/<x>/, flip the `#ifdef B3_MVP` to `#if 1`, delete the drv stand-in, pass src, drv, then the other harness/<tu>.*.cpp files in sorted order (as progress.py's tu_files does). One run ~40 s.
- In a harness diff the header line "0x<va> name: differs" comes AFTER that function's body lines, not before.
- An esc44 wrapper only helps when the callee was re-homed because of an aligned body at the draft; when the aligned object is the draft's own CVec4 locals (movaps with `and esp,-16`), forceinline wrappers did not restore Func_140480/140610 (SlamImpl).

Split corrections: none. Merge items: none. Proposed symbols.csv rows: none.
Context pack issues: none used (no pack was supplied for this batch).

Files changed (comments only, no code):
- src/race/race_001.cpp (note on the 0x1662A0 guard)
- src/physics/corona.cpp (note on 0x187E40)
- src/score/score.cpp (note on SlamImpl)
- build/reports/p574_entry.txt; scratch under build/agent_p574/ (r1, c, s)
