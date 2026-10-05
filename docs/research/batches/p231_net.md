Batch p231_net  (src/net/C_vt_003AC6E8.cpp; harness/net/C_vt_003AC6E8.drv.cpp)
TU progress.py C_vt_003AC6E8: before 32/44, after 33/48 (no previously matching function regressed).

va        | size  | status      | attempts | note
0x1006C0  | 0x282 | MATCH       | 3 | CNetPlayerVt::Vfn00 (vtable slot 0, bool, 5 stack args, ret 0x14): connection setup. Slot search must be `for(..) if(state==6) goto haveSlot; AddSlot(...); haveSlot:` (a flag/if after the loop re-tests i).
0x100440  | 0x27f | NONMATCHING | 8 | all stores/offsets agree; original has -1 in EBX (byte d stored from BL), 0 in EBP (zero bytes as immediates), SMatPair::Init loop counter on the stack (push ecx); mine has 0 in EBX / -1 in EBP, counter in a register. Constant-register choice; try the permuter.
0x1012B0  | 0x21b | NONMATCHING | 6 | same frame, jump table, branches; only scratch registers of the m_race reloads rotate (orig ecx/edx/eax vs mine edx/eax/ecx) and g_session load edx/ecx/eax vs eax/ecx/edx (1-byte jump difference).
0x101790  | 0x21b | NONMATCHING | 7 | only scratch registers: orig loads this+0x6f4 into EAX + byte into CL (mine ECX/AL) -> stamp via ECX, pose count via EDX. EBX save, loops and the 0x10EC10 call (this=EBX) agree.
(batch listed 0x1012B0 as 0x234 bytes; the disassembly ends at 0x1014CB = 0x21b, jump table follows at 0x1014CC.)

New matching rules
- A byte-wide 0xFF `char`/int -1 store: when the allocator puts -1 in EBX the byte store uses BL, when it puts -1 in EBP the byte store is `mov byte,0xff`. Which constant gets EBX vs EBP (byte-capable) was not controllable by store order or CNetMsgHeader::Reset vs field-wise stores (0x100440).
- Inlining a TU-local helper that is ALSO an out-of-line function (Func_1027C0 0x1027C0 inlined into 0x100440): don't mark the member `inline` (the out-of-line copy disappears and its target becomes "symbol not found"); factor the body into a `static __forceinline` helper called by both.
- SPoseTail must be 0x30 bytes (the receive functions' frames are 0x3c/0x30: tail local is bigger than the fields decoded); enlarging it fixed the frame of 0x1012B0 and 0x101120 (101120 still differs only in the ZERO-vs-ONE EBX constant).
- A flags byte read twice after a conditional byte store (`m_1172 = 0; if (f & 1) ...; m_1171 = 0; if (f & 2)`) needs a local `unsigned char bits = tail.m_08;` (orig test al,1 / test al,2), else mine re-reads memory.
- A stand-in for a callee with this=EBX + vel=EAX + 3 stack args (SCrashCar::Func_10EC10 0x10EC10) in a driver: first `g_a=(int)vel; g_fp();`, then the `for (int n=g_n; n; n--, p++){g_fp(); *p=n;}` loop, then use this's FIELDS (m_2429, m_towed) twice after it, not `(int)this`; using `(int)this` itself put this on the stack (ret 0x10).
- Func_1012B0's stack param `id` is in/out: its address is passed as the decoder's last argument (`extra`), the value before the call (`old`) is the previous stamp, the value after is the new one; compare with the 0x5555/0xAAAA wrap windows (IsStampNewer shape, written as one `if (A || (!B && C))`: a materialised bool gives seta/cmp).

Split corrections: none.

Merge items (header owners)
- include/net/netsession_min.h: Func_1012B0's first parameter is really `const SCarPoseMsg *` (decoder msg, EDI); kept as CNetMsgHeader* (cast in src) so existing callers stay valid. Func_101790's comment "not decompiled" and Func_1012B0's "harness stand-in" are stale.
- src-local struct changes (no header): SRingEntry gained m_count (+0x2B) and m_flags (+0x2C); SNetCarInput pad04 -> m_24; SNetRaceRec gained m_1a96; SPoseTail pad14 -> m_14 and size 0x20 -> 0x30. The harness driver keeps its own copies (only layout matters).
- src/net/C_vt_003AC6E8.cpp now includes vehicle/crashprops.h; CNetPlayerVt::Vfn00 got the real signature (bool, const char *addr, int a28, int a4, int playerId, CNetRaceState *race); its empty stub was removed from the driver; new local externs: HandleFD7D0 (0xFD7D0, not decompiled), NullFunction, sscanf (libcmt), g_64ACE8.
- Driver stand-ins removed because src now defines them: CNetPlayer::Func_1012B0, CNetPlayer::Func_101790. Added: HandleFD7D0, NullFunction, sscanf (+PIN_FUNC), g_64ACE8, SCrashCar::Func_10EC10 (this=EBX, convprobe SAME).
- g_race+0x2E1C8 (0x4D5368) is a dword set to 1 by 0x1012B0 when the new stamp is more than 4 ahead; accessed via a cast of &g_race (no named field in CRaceObj::pad4).

Proposed config/symbols.csv rows (only addresses not already present; verify first)
0x001006C0,CNetPlayerVt::Vfn00,func,thiscall this=ecx 5 stack args ret 0x14 (virtual slot 0),medium,p231_net,connection setup: RegisterMessages; race ptr; message tables -1/5; Func_100440; voice peer add; msg slot 6; strncpy addr + sscanf a.b.c.d
0x001012B0,CNetPlayer::Func_1012B0,func,this=esi msg=edi stack id (in/out) ret 4,nonmatching,p231_net,stamped car-message receive: UnpackFull + stamp distance into race+0x1A96 + replay-type scale
0x00101790,CNetPlayer::Func_101790,func,e=eax this=ecx,nonmatching,p231_net,apply car-pose ring entry; unvalidate mutually towed pose pairs; poke scripted car (+0x4D9D) via 0x10EC10
0x000FD7D0,HandleFD7D0,func,msg handler (msg unused session),low,p231_net,receive handler installed for message 6 by Vfn00 (not decompiled)
0x004D5368,g_race+0x2E1C8,data,int,low,p231_net,set to 1 by 0x1012B0 when the stamp jumps more than 4 ahead

Pack corrections / improvements for ctxpack
- 0x1012B0 size in the task list (0x234) is wrong; actual 0x21b (pack noted it).
- Pack listed 0x1006C0 with no name; it is vtable slot 0 of the CNetPlayerVt class already declared in src (virtual Vfn00), only the signature was missing.
- Pack did not say that the existing driver already stood in Func_1012B0 / Func_101790 / Vfn00 (duplicate definitions -> LNK2005 until removed).
- Pack's field matching for 0x101790 omitted that +0x3B70.. is the SMatPair ring (m_b0 at +0x3C20, m_b1 at +0x3C21) and +0x1A24 is SNetCarInput+4.
- tools/variants.py fails with FileNotFoundError on os.remove(path) when another agent's run deletes src/net/_variant_*.cpp; it works on retry (the per-pid temp is cleaned by someone else's glob).
