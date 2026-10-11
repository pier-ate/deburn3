Report p497_mix

va | size | status | attempts | note
0x00192EA0 | 0x74e | NONMATCHING | 6 | CB3Score::Prepare, src/score/score.cpp. MVP draft promoted to real harness-visible source (B3_MVP block now starts after it, at Update); returns bool true (game: mov al,1), declarations updated. Harness diff 299 -> 248 differing lines. Remaining: (a) XMM homes swapped (game -1.0f=XMM0, 0.0f=XMM1; ours reverse) about half of the lines; (b) store scheduling inside the 8 score-event records (0x358.. ) and the early 0xC8 / 0x34C reloads (game re-reads [edi+0x34c] and [edi+0xc8], ours keeps esi/eax).
0x0008E0C0 | 0x7e7 | not-attempted | 0 | COnlineScreen3AC02C::Slot0 (eatos.cpp). Out of budget: the eatos harness lacks stand-ins for ~15 callees (Func_D5DA0, SetTextUtf8, SetSeparatorOn, Func_CF2E0, SelectPage2/3/4, Func_CDF80, Func_CE080/140/200/250, GetPads, CInput::Menu* for this driver, PlayKbMove/Select/Delete, Func_141440, Play) and the existing driver defines an empty `COnlineScreen3AC02C::Slot0() {}` that must be removed. Disassembly read: state byte [this+0xC8] 0..3 jump table 0x8E8A8 (0->0x8E123 list navigation, 1->0x8E56F page nav, 2->0x8E0F7 Poll prompt, 3->0x8E77B lobby result); a second switch at 0x8E35C (jump table 0x8E8B8, 6 entries, on word [this+0xC0]).

Counts: 0 matched / 1 attempted / 2 assigned.

Regression check (progress.py, before -> after): score.cpp 47/70 -> 47/71 (the new function is one more annotated NONMATCHING, no match lost); vehiclemodel.cpp 19/34 (unchanged, DRIFT note); eatos.cpp 11/15 (unchanged); ai_016 44/82 re-run (src not included there), ai_003 cached.

Files changed:
- src/score/score.cpp (Prepare real; B3_MVP block begins after it; return type bool; InitScoreEvt field order; CVec4 zero stores)
- src/vehicle/vehiclemodel.cpp (struct CB3Score::Prepare now returns bool; caller unchanged)
- harness/vehicle/vehiclemodel.p349.cpp (stand-in CB3Score::Prepare returns bool)
- harness/score/score.drv.cpp (struct CB3Score decl, 8 g_scoreEvtVt* arrays, case k==75 call: this=&a->progress (EDI), slot in EAX)
- harness/score/score.keys.cpp (NEW stand-ins: g_pickupState, KeyFind, KeyLookup (PIN_FUNC), CKeyHandle::Score, CBoostBar::Reset)

New matching rules:
- A bool vcall result consumed as `!x` stored LATER gives `neg al; sbb eax,eax; inc eax` only when held in an early local (`int notRestartable = !mode->CanRestart();` at the top, stored at its source position); stored directly after the call it sinks as cmp/sete (0x192EA0).
- Re-reading `[this+0xC]` (no cached local) in each inlined record initialiser frees ESI/EDX so the fill loops use register pointers instead of stack spills (0x192EA0: 0x3E8, 0x438, 0x4D8, 0x528 loops now structurally equal).
- Two adjacent zero CVec4 fields = `S_(CVec4,off).v = _mm_setzero_ps()` (movaps xmm2), not a dword loop.

Split corrections: eatos 0x8E0C0 real extent 0x8E0C0-0x8E8A7 (jump tables at 0x8E8A8 and 0x8E8B8 follow; start list cuts at 0x8E800 per the pack).

Merge items: none in include/ (no header changed).

Proposed symbols.csv rows (score-event vtables read by CB3Score::Prepare; kind data):
0x003F7550,g_scoreEvtVt3F7550_,data,-,low,p497_mix,score-event vtable record 0 (Prepare 0x192EA0 +0x364)
0x003F7560,g_scoreEvtVt3F7560_,data,-,low,p497_mix,score-event vtable record 1 (+0x380)
0x003F7570,g_scoreEvtVt3F7570_,data,-,low,p497_mix,score-event vtable record 2 (+0x39C)
0x003A4A0C,g_scoreEvtVt3A4A0C_,data,-,low,p497_mix,score-event vtable record 7 (+0x3B8)
0x003F75A4,g_scoreEvtVt3F75A4_,data,-,low,p497_mix,score-event vtable record 6 (+0x424)
0x003F758C,g_scoreEvtVt3F758C_,data,-,low,p497_mix,score-event vtable record 3 (+0x570)
0x003F7580,g_scoreEvtVt3F7580_,data,-,low,p497_mix,score-event vtable record 4 (+0x5A4)
0x003F7598,g_scoreEvtVt3F7598_,data,-,low,p497_mix,score-event vtable record 5 (+0x5D0)

Context pack gaps: pack for eatos did not list which callee stand-ins are missing in the TU's harness (it prints other TUs' stand-ins); tryfn prints the whole TU's diff for score.cpp rather than only the requested function (one status line for the rest did not apply), so a per-function diff-line count had to be scripted by hand. The pack said "no decl" for CB3Score::Prepare but src/vehicle/vehiclemodel.cpp:1098 declares it (void; now bool). Caution: the MVP link must see CB3Score::Prepare as bool (vehiclemodel.cpp and score.cpp both changed).
