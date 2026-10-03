Batch p2_net report
Result: 10 MATCH, 2 NONMATCHING (0xFE170, 0x101080), 0x103740 not attempted (false start); 12 assigned.

va | size | status | attempts | note
0x000FF090 | 0x49 | MATCH | 4 | AbsVec(const CVec4&): inline asm naming `a` (like CVec4::operator-) gives stack arg + EAX ret slot + 4 int moves
0x000FE1E0 | 0x4a | MATCH | 1 | HandleMark (net_013): while(*pp==0||...) form like HandleStamp; sets player+0x4F5
0x000FFBF0 | 0x52 | MATCH | 3 | SetMasterMatrix(const SMat4*, SMatHolder*): struct assignment *master = *src; cur = *master; NormaliseLook stand-in needs CONV_STACK + PIN_FUNC else jmp tail call
0x001043B0 | 0x58 | MATCH | 1 | CNetMsgBlob::Post(n, src, v): member, CONV_STACK(src), CONV_STACK(v), inline memcpy
0x00101080 | 0x61 | NONMATCHING | 8 | RemoveEntry(e, ring): body matches; original has ring in EBX (no push ebx), plain ret; mine puts ring on stack
0x000FE170 | 0x69 | NONMATCHING | 9 | HandleSnapBlock: lookup (FindSender static __forceinline, do-while + pointer walk) matches; only player/offset swap ESI/EDI
0x00102C00 | 0x6d | MATCH | 2 | UnpackPeer(msg, rec): msg=ECX, rec=EAX (declare msg first)
0x00103740 | 0x6f | not-attempted | 0 | false start inside 0x103660-0x10385c (see split corrections)
0x00100E80 | 0x72 | MATCH | 1 | SEntryRing::Push(const SRingEntry*): this=EAX, 0x240-byte struct copy = rep movsd
0x000FF0E0 | 0x76 | MATCH | 2 | ClampedDot = ClampF(b.Dot(a), -1, 1) (b.Dot(a), operands in that order)
0x00102B80 | 0x76 | MATCH | 1 | PackPeer(msg, rec): msg=EAX, rec=ECX
0x000FFD50 | 0x7e | MATCH | 1 | SMatPair::Init(): 8 CVec4 copies from g_vecX/Y/Z/Origin, 3 zero rows, bytes 0xFF/0 at +0xB0/+0xB1

New matching rules
- A CVec4 helper whose original takes the vector on the stack and returns through EAX with `and esp,-16` and 4 integer moves out of a stack temp is the inline-asm pattern (`mov esi, a; movss xmm0, mask; shufps; andps xmm0,[esi]; movaps r,xmm0`), same as CVec4::operator-; a reference param named in asm works as `a`.
- Matrix pair copies: `*dst = *src` on a struct of CVec4[4] (memberwise CVec4::operator=) loads dst->m_master once; an explicit loop re-reads it per row.
- A stdcall stand-in callee (NormaliseLook) in a driver gets tail-called (jmp) by a no-arg caller unless it has CONV_STACK(m) + PIN_FUNC; with them the caller does push/call/ret like the original.
- Inlined player lookup shared by handlers: `static __forceinline CNetPlayer *FindSender(session,id)` with do { if (*pp && (*pp)->id==id) return session->m_players[i]; i++; pp++; } while (i<n) reproduces the original's loop/register layout (session EBX, seq EBP, ptr ESI, count EDI) where the goto/for forms did not. (HandleHello 0xFDB40, still NONMATCHING, may benefit from this helper.)

Split corrections
- 0x103740 (0x6f bytes) is a false start: it lies inside 0x103660-0x10385c (the code continues to 0x10385c, also 0x1037b0 is cut mid-function). Remove 0x103740 and 0x1037b0 from config/function_starts_vtable_agent.csv; 0x103660 is one function (0x1fc bytes) with ebp frame, ebx/edi/esi live.

Merge items for header owners
- none (all new types are local to src/net/C_vt_003AC6E8.cpp and src/net/net_013.cpp). ClampedDot declaration already existed in include/audio/trackaudio.h; src/net/C_vt_003AC6E8.cpp now holds its definition (harness audio/audio_015.callees.cpp keeps its own stand-in).
- src/net/C_vt_003AC6E8.cpp now includes core/vec4.h, render/water.h, audio/trackaudio.h.

Proposed config/symbols.csv rows
0x000FF090,AbsVec,function,custom(stack a; ret slot EAX),medium,p2_net,componentwise fabs of CVec4
0x000FFBF0,SetMasterMatrix,function,custom(ECX=src EDX=holder),medium,p2_net,copy 4x4 to holder+0x204 master then to +0x70 then NormaliseLook
0x000FFD50,SMatPair::Init,function,custom(EAX=this),medium,p2_net,identity pair + zero rows 0xC0-byte record
0x00100E80,SEntryRing::Push,function,custom(EAX=this ECX=entry),medium,p2_net,ring of 16 0x240-byte entries at +0x176C count +0x3B6C
0x00101080,RemoveEntry,function,custom(EAX=entry EBX=ring),medium,p2_net,swap-remove from ring
0x00102B80,PackPeer,function,custom(EAX=msg ECX=rec),medium,p2_net,0x30-byte peer message pack
0x00102C00,UnpackPeer,function,custom(EAX=rec ECX=msg),medium,p2_net,peer message unpack
0x001043B0,CNetMsgBlob::Post,function,custom(EAX=this EDX=size; ret 8),medium,p2_net,type 0x13 blob message
0x000FE170,HandleSnapBlock,function,cdecl,medium,p2_net,snapshot block receive handler (msg unused session)
0x000FE1E0,HandleMark,function,cdecl,medium,p2_net,sets player+0x4F5 (unused msg session)

Context pack issues
- 0x000FFBF0/0x100E80 etc: pack listed CNetMsgHeader/CSnapHeader "guess" structs that were irrelevant for these (noise).
- Pack did not show that 0xFF090's callers pass the vector on the stack and read the result slot via EAX (needed reading the call site); the "hint: aligned frame" line was the clue for the inline-asm pattern but did not say so.
- 0xFE170's callee 0x104410 was shown as "no stand-in"; I added a Receive copy in harness/net/net_013.recv.cpp.
- 0x103740 was flagged EXTENT/false start correctly.
