p326_audi report

va | size | status | attempts | note
0x001407B0 | 0x485 (batch said 0x571; code ends 0x140C35, jump-table data follows) | NONMATCHING (compiled out) | 8 | CSfxPlayer::PlayAward. Prologue (this=EAX, 3 stack params, ret 0xC), first-switch dword table, every case body and the second (award) switch match in shape. Differs only in the kind-4 takedown tail: the game has `jg 97c; 97a: mov eax,edi` branch + shared PlayTakedownHit call placed BEFORE the d>=5 PlayTakedown block; ours emits cmovle and the hit call last. Source kept in src/audio/C_vt_003AD188.cpp inside `#if 0`, because with the body compiled in the matched CSfxPlayer::Play (0x141010) regresses to "differs" (progress: 42/50 -> 40/50). Driver call commented out. harness/audio/C_vt_003AD188.p326.cpp (Is370 stand-in) and the PlayAwardAligned helper are left for re-enabling.
0x0014F690 | 0x597 | NONMATCHING | 1 | CTrackAudio::Func_14F690, in src/audio/audio_015.cpp. Shape matches (3 voices, x87 rand/jitter chain, cone loop). Differs: our Func_150D40 (NONMATCHING itself) takes `this` on the stack so the frame shifts by one push; m_sound reload from stack slot; [voice+0xC] reloaded before each byte store in the game; zero register. Removed the Func_14F690 stand-in from harness/audio/audio_015.callees.cpp and added a call in harness/audio/audio_015.drv.cpp.
0x0014DDF0 | 0x71d | NONMATCHING | 1 | CTrackAudio::Func_14DDF0(CCarEntity *car, float t) (this=EAX, car on stack, t=XMM0, ret 4), in src/audio/audio_015.cpp with eight kRockId* id tables (.rdata 0x39CC10.. 17 entries each). 64-bit switch tree matches in shape. Differs: car in EBP (ours EDI), FindSound stand-in gets id on the stack (game id=EBX; alignment context of the stand-in), early ctor store order, comiss operand order.
0x00154A70 | 0x5ae | not-attempted | 0 | out of tool-call budget. Ghidra shape: fall-through state machine on this+0x5F4 (cases 0..0xC, case labels inside nested ifs), 13-entry jump table; fields +0x538/+0x564/+0xCC/+0x5E0/+0x600..0x620 not named in CMusicPlayerImpl (add names first).

Matched 0 / attempted 3 / assigned 4.

New rules / findings
- A NONMATCHING function added to a TU can regress a matched callee (PlayAward calling Play with many constant-arg sites made 0x141010 differ). Check progress.py for DRIFT after adding even NONMATCHING bodies; `#if 0` is a way out.
- A second `switch` whose table must be a dword table (not byte-index) while some labels go to the default: separate `case N: break;` arms per label gave the dword table; grouped labels or an empty inline call gave byte-index (and changed the register homes of kind: EBX/ECX). 0x1407B0.
- Stack-param PlayAward (params on stack, this=EAX) needs a noinline helper with an escaping CVec4 local in the driver (R7d), otherwise `award` arrives in EBX.
- VC emitted `cmovle` for `x = d > level ? d : level` here although RULES says VC never emits cmov; the game has a branch because the select target is a join with other edges.

Split corrections
- 0x1407B0 ends at 0x140C35 (size 0x485); 0x14ddf0 ends at 0x14e50d.. fine; batch sizes 0x571 / 0x5e4 (0x154A70 ends 0x15501e: size 0x5ae) are overstated in the task list.

Merge items for header owners
- include/audio/trackaudio.h: added `void Func_14DDF0(CCarEntity *car, float t);` in struct CTrackAudio (declaration only).

Proposed config/symbols.csv rows
0x0039CC10,kRockIdE,data,,medium,p326_audi,CgsID[17] table indexed by signed byte this+0x8C1 (Func_14DDF0 id 5BBA30EB90C68000)
0x0039CC98,kRockIdB,data,,medium,p326_audi,CgsID[17] table (Func_14DDF0 id 537E8FD3B1000000)
0x0039CD20,kRockIdA,data,,medium,p326_audi,CgsID[17] table (Func_14DDF0 id 55784E69E8000000)
0x0039CDA8,kRockIdH,data,,medium,p326_audi,CgsID[17] table (Func_14DDF0 id 8FB24F74B8000000)
0x0039CE30,kRockIdF,data,,medium,p326_audi,CgsID[17] table (Func_14DDF0 id 76716724D92C4000)
0x0039CEB8,kRockIdG,data,,medium,p326_audi,CgsID[17] table all zero (Func_14DDF0 id 76716724D9535000)
0x0039CF40,kRockIdC,data,,medium,p326_audi,CgsID[17] table (Func_14DDF0 id 5970064FC9FA8000)
0x0039CFC8,kRockIdD,data,,medium,p326_audi,CgsID[17] table (Func_14DDF0 id 5B568999817A5C00)

Context pack gaps
- 0x14DDF0 had no signature (this=EAX, car on the stack, t=XMM0) or type info: derived from caller 0x183B1C.
- Pack listed no jump-table contents for 0x1407B0 (read with xbedata).
- Pack's tryfn output for a TU prints diffs of every pre-existing NONMATCHING function before the target's; the target's diff is the block just above its status line.
- FindSound stand-in id=EBX direct is not reproduced in audio_015 (id comes on the stack).
