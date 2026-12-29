# Matching notes: src/fx/crashrecorder.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define OWN_g_textBank`
(b6x) config/inobject_keep.txt

---- score_003.cpp before the merge (tools/filemerge.py) ----
Takedown/score messages (config/tu_split.csv tu 478, 0x17A6B0-0x17A8B0). Placeholder names.
CarNameText and CScoreMessage::GetText (score/crashmessage.h).

## 0x0017A720 GetScoreMessageText

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
==== end of data ====
---- end of it ----

copysign(1, x) as the original computes it: (bits & 0xBF800000) | 0x3F800000.
MATCH_VOLATILE: the game runs each sign through one stack slot in program order (0x17B0A0 reuses [esp+8]
for both signs of a comparison: the esc345 shared-slot form); a plain union/pointer pun schedules the two
signs interleaved in two slots (esc460: 577 with the pun).

## 0x0017B030 SFxObj::FlushItems

The sum of two floats with the first operand in a local of the inline: decides which operand VC loads first (h10c).

## 0x0017B0A0 Fx17B0A0

FUNCTION: 0x0017b0a0 ?Fx17B0A0@@YAXPAD@Z
h10c 14 -> 0: the two counters indexed through fx in all four accesses (no pointer locals: ECX / EBX, 14 -> 8), the
second turn sum through FxSum (8 -> 2), the +0x184 time add as the documented M5 read (2 -> 0; ~180 forms without it).
Older history (esc460 746 -> 64: rewritten from the disassembly (unrolled flag statements, FxSignsDiffer shared slot, while (i--) loops, switch, Abs, guarded static, case-0 field read before NewRecord, av scoped to the call; ltcg-matching.md "esc460"). Left: the game splits cnt[i]++/tot[i]++ into load/load/inc/inc/store/store (ECX/EBX), ours inc [mem]; the +0x180..0x188 += g_frameTime operand order (compiler's choice: = g_frameTime + x gave the same code); esc597 64 -> 18: the two counters loaded into locals before either store (`int c = cnt[i]; int t = tot[i]; cnt[i] = c + 1; tot[i] = t + 1;` 64 -> 30) and case 0's 6/7 select as an if/else (30 -> 18); left: c/t in EBX/ECX (game ECX/EBX; declaration order changes nothing), and the commutative order of the +0x180/+0x184/+0x188 frame-time adds (game global first, global first, field first; ours the reverse) and of acc[1] += w.y: every source order of each add (27-variant grid), a dt copy, a float pointer, acc[-3..-1] all leave 18; a neutral split `flag[0] = forced; flag[0] = flag[0] || ..` gives 16 (fixes +0x188/acc[2], flips acc[1]: VC's temporary numbering) and the permuter reached 8 only with dead new_var temporaries (not kept); w15a 18 -> 14 (cnt/tot declared after the time adds); f4b, 20 more forms, 14 unless noted (left: the +0x184 add loads the field first where the game loads g_frameTime, acc[2] += w.z the reverse, c/t in EBX/ECX): i declared at the top, a second counter for the second loop, flag[] declared before forced, tot before cnt, c/t at function scope or loaded t first or stored t first, `cnt[i] = ++c`, a Bump(int *, int *) helper with the two loads inside, `w = w * g_frameTime`, the +0x150 store as a CVec4 assignment; worse: cnt/tot declared first 18, `c = cnt[i] + 1` / `c++` before the stores 35, a Bump(int &, int &) `a++; b++` helper 54, an AddVec(acc, w) helper 30, an AddTime(float &) helper 158, forced through an if 130, a dt local 151; fx=ESI) half-turn counters about the car's local axes (rolls, spins, flips)
f38h (14, f38f's 7 forms re-run): acc as a `for` loop 14 (either operand order), the three timers through a
`float *tm` 16, the timers as a loop 206, the flags as a loop 398.

declared here, not with acc: the declaration position alone moved 18 -> 14 (w15a); acc moved down 16

`{`
both counters loaded before either store (the game: load/load/inc/inc/store/store, esc597)

`if (prev > 0.0f)`
an if/else, not ?: (the game branches, esc597)

## 0x0017BB60 CFxSlot::Expire

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
FUNCTION: 0x0017bb60

`static const int s_messages[7] = { 31, 23, 19, 21, 20, 22, 22 };`
0x003B03C0 (q37x: the function's own, it stands among the strings)

---- fxcrashend.cpp before the merge (tools/filemerge.py) ----
