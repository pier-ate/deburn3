Batch p129_hot report

va | size | status | attempts | note
0x000E78B0 | 0xe4 | NONMATCHING | 8 | C_vt_003AB500::Func_E78B0: everything matches except the last Func_E4BD0 set-up (game: z loaded first, m_138+1 stored after pushing it; ours stores/incs before the z load). Return type changed void->bool (game returns AL=1); header + C_vt_003ABF4C.drv stand-in updated. New stand-ins Func_E6F60 / Func_E7640 in C_vt_003AB500.stubs.cpp. TU 13/24 (no regress).
0x000B1080 | 0x110 | NONMATCHING | 4 | COnlineScreen3ABF9C::Func_B1080: all ops/blocks match; game keeps `pop esi` at every exit, ours hoists one pop after the first test (same issue as PollBack 0xB15A0). TU 1/4, Slot0 still MATCH.
0x0001ADF0 | 0x12f | NONMATCHING | 8 | CNetRaceTask::Stop: prologue, vcalls, tail all match in shape; block layout of the UnregisterAll / Func_1B88F0 choice differs. 10/14 unchanged.
0x00174740 | 0x13c | NONMATCHING (body disabled, #ifdef B3_ROADSEG_POINT) | 7 | CRoadSeg::Point: could not get node=EAX with this/out on the stack (ret 8): natural gives this=EAX,node stack; CONV_STACK_* gives everything on stack (ret 0xc). Defining it replaced the harness stand-in and regressed matched callers 0x1746F0 and 0x1754B0, so the definition is under #ifdef (undefined) and the stand-in was restored. Decoded semantics in the source comment.
0x001B7240 | 0x13c | NONMATCHING | 8 | NetPlayerRemoveSlot (player=EAX,id=ECX): logic, block order match; register allocation differs (game id=EDI, null=ESI, i=ECX, n in EDX first). TU 29/38 unchanged (0x1B88F0 still MATCH). Removed the driver stand-in in harness/cg1/online/online_001.drv.cpp.
0x001530D0 | 0x140 | NONMATCHING | 8 | CMusicPlayerImpl::Func_1530D0 (switch on m_54c 1..5 with fallthrough 1->2->4->3/5): ~37 diff lines, loads all three strings before storing (esi/edi/edx) and hoists flags + constant 1 before the ==3 branch; ours interleaves. TU 31/37 unchanged. Stand-in removed from audio_020.standins.cpp; g_textBank / g_eaTrax (raw storage) added there.
Matched 0 / attempted 6 / assigned 6. Several are near misses for the permuter: 0xE78B0, 0x1B7240, 0x1530D0, 0x1ADF0, 0xB1080.

New matching rules
- Function with inline-asm CONV_STACK_THIS/CONV_STACK in a body that also reads params early: with CONV_STACK_THIS present a word-width param (unsigned short node) went to the stack too; a stand-in that first does `g_sink = node` gets EAX. Real bodies cannot copy that, so mixed (this stack, word param EAX) members like 0x174740 are unsolved.
- Two-arm if/else where both arms end in the same call (UnregisterAll / Func_1B88F0 chains): VC places the else arm first when written as if/else; swapping the arm order (`if (!x) A; else B;`) improved the diff by 1 only.
- Jump-table switch with fallthrough states (1 -> 2 -> 4 -> 3/5) reproduces the table exactly with `case 1: ...; case 2: ...; case 4: ...; case 3: case 5:` in source order.
- Harness: `harness.py --only` does not filter the printed diff; tools/tryfn.py prints each function's diff BEFORE its header line.

Split corrections
- None. (Pack note: 0x1530D0 is 0x140 bytes, ends 0x153210 where the jump table starts; the batch said 0x154.)

Merge items for header owners
- include/frontend/C_vt_003AB500.h: Func_E78B0 return type changed void -> bool (game sets AL=1); added Func_E6F60(int mode) [this=ECX,mode=EAX], Func_E7640(int mode) [this=ESI,mode=ECX], extern float g_fe_5719D4 (0x5719D4, defined in src/frontend/widgets/C_vt_003AB500.cpp).
- include/frontend/online/screens_C_vt_003ABF9C.h: added Func_B08A0() [this=EAX, tail-called from Func_B1080].
- NetPlayerRemoveSlot is declared in cg1/netclock.h as a free function; the symbols.csv name is CNetPlayer::RemoveMessageSlot (really member-like; leave as is).

Proposed symbols.csv rows
0x000E6F60,C_vt_003AB500::Func_E6F60,func,this=ecx mode=eax,unverified,p129_hot,called by Func_E78B0 (not decompiled)
0x000E7640,C_vt_003AB500::Func_E7640,func,this=esi mode=ecx,unverified,p129_hot,called by Func_E78B0 (not decompiled)
0x000B08A0,COnlineScreen3ABF9C::Func_B08A0,func,this=eax,unverified,p129_hot,tail-called by Func_B1080 when MenuAccept (not decompiled)
0x005719D4,g_fe_5719D4,data,float,low,p129_hot,x position/ spacing z argument of Func_E4BD0 in Func_E78B0
0x0073A174,g_pickupState[4],data,CVec4 *,low,p129_hot,road point table pointer read by CRoadSeg::Point 0x174740 (already used as g_pickupState[4] in ai_016)

Pack problems
- 0x174740 pack listed callers' convention but the decl comment says `ret 8` with this on the stack and node EAX; no recipe exists for a real body (only stand-ins).
- 0x1ADF0 pack: callees 0x1B88F0 and 0x1B8D70 are in session+0x30D10/+0x30D90 raw offsets; the pack did not say NetSession is a raw-storage global with a virtual lobby (had to find online_001.drv.cpp for the g_netSessionStorage pattern). A "global w/ virtuals: use alternatename" line in the pack would help.
- 0x1B7240 pack named the function CNetPlayer::RemoveMessageSlot but the declaration is the free function NetPlayerRemoveSlot (netclock.h); symbol/decl name mismatch cost a search.
- B1080 pack did not list the tail-call target 0xB08A0 as a callee (jmp not call).
- Pack shows 0x1530D0 jump table as `ljmp` garbage in disasm; xbedata ptr dump was needed.
