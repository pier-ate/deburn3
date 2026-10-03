Batch p28_net report (Sonnet). Matched 2 / attempted 10 / assigned 10.

va | size | status | attempts | note
0x000FA4E0 | 0x10d | NONMATCHING | 4 | CFeSpriteSetup::SetupMeter (new, net_001): body agrees up to scheduling; 4th int `d` should arrive in EBX with ret 0xC and no push ebx, mine keeps it on the stack (ret 0x10). Same open issue as SetupVehicleIcon 0xF9320.
0x000FA5F0 | 0x185 | NONMATCHING | 8 | DrawFeMeter (draw callback of SetupMeter): Set2DTexture(g_promptIconTex[4]), 4 rows x counts, Draw2DRects call set-up all agree (stand-in conv SAME); remaining: XMM numbering (orig cell w/h in XMM3/XMM4, mine XMM2/XMM3) and x/y maths schedule.
0x000FF160 | 0x103 | NONMATCHING | 8 | AngleBetween: normalise both (NormaliseFast inline), ClampedDot, acos inline. Orig loads both vectors up front (XMM1, XMM2); mine reloads b after the first normalise.
0x00102610 | 0x11e | NONMATCHING | 9 | SendPlayerList (__fastcall(int unused, CNetPlayer *p), p in EDX): loops/body shape agree; orig keeps the states pointer in EBP and bumps src/dst separately, mine merges them and drops EBP.
0x00100BB0 | 0x120 | NONMATCHING | 8 | CNetPlayer::Func_100BB0(int id) (id=EAX, this=ECX): body agrees (calls Add / SEntryRing::Push / 0x1012B0 stand-in); this/id homes swapped (orig this=ESI id=EDI).
0x000FFDD0 | 0x124 | NONMATCHING | 10 | Func_FFDD0 (StepToMatrix): 5 diff lines left, only the position of `add esp,0x14` relative to the stores of the slerp result into local m. (Over budget: variant batches counted per variant.)
0x001024C0 | 0x121 | MATCH | 3 | CNetPlayer::SendSnapshotStep(snap=EAX, this=ESI, data on stack, ret 4). Pack said 0x138 bytes; real end 0x1025E1 (0x121).
0x001002F0 | 0x143 | MATCH | 1 | CNetPlayer::Func_1002F0 (resets 6 message slots via CNetMsgHeader::Reset + ResetBoundsAndMsg).
0x00103660 | 0x1fc | NONMATCHING | 6 | CPoseMatrix::Unpack (this=EAX): out1 arrives on the stack instead of EBX (ret 0xc vs 8); fixed-point decode picks ECX/EDX the other way round.
0x00100F00 | 0x172 | NONMATCHING | 4 | SEntryRing::FindAndPrune: ring should arrive in EBX (stamp EDX, no stack param), mine on the stack; body shape agrees (RemoveEntry inlined).

TU runs: progress.py C_vt_003AC6E8 -> 25/35 (was 23/27: +2 matched, nothing regressed); net_001 0/2; net_00 filter: net_002 1/2, net_004 1/1, net_005 0/1 (my header additions did not change them).

New matching rules / observations
- Unresolved class again (EBX/EDX/stack homing): 0xFA4E0 (EBX int), 0x100F00 (EBX this), 0x103660 (EBX ptr). Siblings 0xF9320 and 0x101080 have the same defect. When only ESI/EDI/EBP are busy and one more callee-saved param exists, the original passes it in EBX with no push; every variant tried here puts it on the stack. 0x102610 shows EDX arrival works with `__fastcall(int unused, T *p)` and a body using a single base pointer.
- Member vs free decides which of (EAX, ECX) a param gets: free (id, self) gave id=ECX/self=EAX; free (self, id) or a member gave id=EAX/this=ECX (the original's). Callee-saved homes are then last-declared=ESI, so this=EDI/id=ESI; no variant (id copy, this copy, ushort id) flipped them (0x100BB0).
- A pointer loop with explicit `p[-8]` / `p[0]` (two arrays 0x20 bytes apart addressed from one pointer) and a `do {} while(--n)` counter reproduces the original's single-pointer `[eax-0x20],[eax]` loop; indexed loops give `[edx+eax*4]` and a `cmp 8` form (0x102610).
- `m = Slerp(...); *dst = m;` (assign the result to an existing local m, then copy) reproduces the dead local stores of the returned matrix; `CMatrix t = f()` or a fresh local drops them (0xFFDD0). `Vec4Sub()` (vec4.h) for a - b gave the original's XMM numbering where `_mm_sub_ps` did not.
- A callee called with byte register params (al, cl, rest on stack: 0x102FD0) needs a stand-in that converts the byte args to float into volatile globals before the opaque call; otherwise LTCG moves the conversion after the call and the bytes go to the stack.
- CMatrix::operator* has an asm body, so it is never inlined: no inline_depth(0) is needed; with it, operator= is kept out of line too (do not use).
- NormaliseFastInline (audio_015) is the inlined CVec4::NormaliseFast; ACosDeg is inlined in 0xFF160 as (PI/2 - ATan2(c, Sqrt(1 - c*c))) * RAD_TO_DEG.
- Stand-in for a 2D-library callee (Draw2DRects, corners EAX, colour ECX): store (int)corners then (int)colour into a volatile int array before g_clob(); other orders put colour in EAX/EDX.

Split corrections
- 0x1024C0: real extent 0x1024C0-0x1025E1 (0x121), not 0x138; the dwords at 0x1025E4-0x1025F8 are its jump table.
- 0x103660: real extent 0x103660-0x10385C (0x1FC); the false start at 0x1037B0 (config/function_starts_vtable_agent.csv) cuts it.
- 0xFA4E0 ends 0xFA5ED; 0xFA5F0 ends 0xFA775.

Merge items (headers; additions only)
- include/net/fesprites.h: CFeSpriteSetup::SetupMeter(anchor, pivot, a, b, c, d) and `void DrawFeMeter(CFeSpriteDef *, void *)`.
- include/net/netsession_min.h: CNetPlayer::Func_100BB0(int id) (id=EAX, this=ECX), Func_1012B0(CNetMsgHeader *m, unsigned id) (this=ESI, m=EDI, id on stack, ret 4; harness stand-in only), SendSnapshotStep(const CSnapshotBuffer *, const void *data).
- src/net/C_vt_003AC6E8.cpp: added `#include "core/matrix.h"`; now defines SEntryRing::FindAndPrune/FindStamp (members added to its local SEntryRing), CPoseMatrix::Unpack, SendPlayerList, AngleBetween (declared in include/fx/fxtypes.h), Func_FFDD0 (declared in include/vehicle/playercar.h; harness/vehicle/vehicle_005.standins.cpp has its own stand-in, check ltcgfull for a duplicate), CNetPlayer::Func_1002F0/Func_100BB0/SendSnapshotStep.
- harness/net/C_vt_003AC6E8.drv.cpp extended (new stand-ins: MatrixSlerp 0xFF830, BuildRotationBytes 0x102FD0, Orthonormalise 0xFF270, CNetPlayer::Func_1012B0 0x1012B0; globals g_netStampLead, g_audioTime, g_netWorldMin/Max/Margin). New files: src/net/net_001.cpp, harness/net/net_001.drv.cpp.

Proposed config/symbols.csv rows
0x000FA4E0,CFeSpriteSetup::SetupMeter,function,thiscall,likely,p28_net,this=ECX d=EBX pivot=ESI anchor=EDI a/b/c stack ret 0xC; segment meter sprite 66 x 11n
0x000FA5F0,DrawFeMeter,function,cdecl,likely,p28_net,draw callback of SetupMeter; 4 rows of counts; uses g_promptIconTex[4]
0x000FF160,AngleBetween,function,custom,likely,p28_net,a=EAX b=ECX degrees XMM0
0x000FF270,Orthonormalise,function,custom,likely,p28_net,matrix in ESI; calls NormaliseLength x3
0x000FF830,MatrixSlerp,function,cdecl,likely,p28_net,hidden result slot + a b t angleOut* on the stack; returns the slot
0x000FFDD0,Func_FFDD0,function,custom,likely,p28_net,src=EDI dst=ESI n a out on stack
0x00100BB0,CNetPlayer::Func_100BB0,function,custom,likely,p28_net,this=ECX id=EAX; pending received message at +0x938 -> sample ring / entry ring
0x001002F0,CNetPlayer::Func_1002F0,function,custom,confirmed,p28_net,this=ESI; resets message slots
0x00100F00,SEntryRing::FindAndPrune,function,custom,likely,p28_net,ring=EBX stamp=EDX; returns entry
0x001012B0,CNetPlayer::Func_1012B0,function,custom,guess,p28_net,this=ESI m=EDI id stack ret 4 (not decompiled)
0x00102610,SendPlayerList,function,custom,likely,p28_net,p=EDX; builds (id,state) table at +0x500; posts type 9 msg at +0xC80
0x00102FD0,BuildRotationBytes,function,custom,likely,p28_net,a=AL b=CL c stack out=ESI; rotation from 3 angle bytes
0x001024C0,CNetPlayer::SendSnapshotStep,function,custom,confirmed,p28_net,snap=EAX this=ESI data stack ret 4; 1000-byte chunk sender state machine at +0x1760
0x00103660,CPoseMatrix::Unpack,function,custom,likely,p28_net,this=EAX msg=EDI out1=EBX tag/out2 stack ret 8
0x003EBDB8,g_netStampLead,data,,likely,p28_net,int 4 subtracted from the stamp difference (0x100BB0)
0x00409590,g_meterUV0,data,,likely,p28_net,4 CVec2 UVs of the meter rows
0x004095B0,g_meterUV1,data,,likely,p28_net,4 CVec2 UVs of the meter rows (bottom-right)
0x00752D60,g_netWorldMin,data,,likely,p28_net,CVec4 world min for packed car positions
0x00752D70,g_netWorldMax,data,,likely,p28_net,CVec4 world max
0x0040A200,g_netWorldMargin,data,,likely,p28_net,CVec4 (50.0) margin added to the world bounds

Context pack corrections / gaps
- 0x1024C0: pack extent 0x138 vs real 0x121 (the pack itself noted this).
- Pack did not say 0x100BB0 is a method on an object that is also an SSampleRing (+0x0) and an SEntryRing: the callees Add/Push take the player itself.
- tryfn.py --only still prints every other differing function's diff in the TU; I cut the target's block with a helper (build/agent_p28_net/t.sh). Worth building into tryfn.
- tools/harness.py was briefly syntactically broken by another agent (HARNESS-LINK regex, line 114) while I ran; it was fixed within a minute.
