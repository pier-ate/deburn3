Batch n2_app report

va | size | status | attempts | note
0x00012200 | 0x73 | MATCH | 2 | OnlinePadAxis0Active: CPad::Value(0) on the active online pad (g_onlinePlayers is a CPad array, stride 0x188); `if (Abs(v) < 0.3f) return false; return true;`
0x00012280 | 0x76 | MATCH | 1 | OnlinePadAxis21Active (same shape, value[21])
0x00012300 | 0x76 | MATCH | 1 | OnlinePadAxis20Active (value[20])
0x00012380 | 0x76 | MATCH | 1 | OnlinePadAxis19Active (value[19])
0x00012580 | 0x55 | MATCH | 2 | OnlinePadValue26: returns float Value(26) (caller ignores it); void version allocated xmm1 wrongly
0x00012760 | 0x2e | MATCH | 1 | CBootTask::Reset (vtable 0x3A9154 slot 0)
0x00013ad0 | 0x4d | MATCH | 3 | CBootTask::Stop (slot 4); store order fixed by writing the global through a pointer (`int *p=&g_raceStartDelay; *p=2;` before m_step=0x18)
0x000146e0 | 0x50 | MATCH | 2 | CStateMachine::SetState; needs CONV_STACK_THIS + CONV_STACK(id) (arg arrives in EDI)
0x00014730 | 0x2e | MATCH | 2 | FixupTextureTable(CPackedTable*) this=ESI; `SPackedEntry *e = table->m_entries; ((CPackedTexture*)e[i].m_data)->Fixup()` inside the loop gives [ebx+eax+8]
0x00014d20 | 0x5b | MATCH | 1 | FeLoaderSlot3 (slot 3 of 0x3A9E7C, this unused -> free function)
0x00014fb0 | 0x3f (window) | NONMATCHING | 8 | CFeLoader::LoadMovie; whole function is 0x14fb0-0x151d0 (0x220 bytes), not 0x3f. Body written in full; harness window (head 0x5f) differs: game saves EDI (4th arg of Open 0x1CB6C0) in the dominating block before the id==0x24 test, so all later returns share a pop-edi epilogue; here EDI is pushed only around the call and all return-true blocks tail-merge. this=EBX and block order (m_voice=0 block last) reproduced.
0x000154a0 | 0x5c | MATCH | 2 | CFeLoader::Func_154A0; loader viewed through SFeLoaderData; the loop reads m_finished through a second view (+0x231, union alias) while the movie pointer (ESI) is used for m_paused/Update/Close
Counts: 11/12 MATCH (12 attempted, 12 assigned).

New rules
- A discarded float result still decides register allocation: a "void" function whose body ends with xmm0 still holding the value is really `float f()` (0x12580: returning Value(26) fixed the xmm0/xmm1 choice).
- Two stores of independent globals/members were emitted in a fixed order regardless of source order; writing one through a pointer local (`int *p = &g; *p = 2;`) flipped it (0x13ad0).
- `x < k` return-false form: `if (Abs(v) < 0.3f) return false; return true;` gives `comiss xmm0(0.3), [esp]; jbe` (const in register), `>=` gives the operands swapped.
- A loop reading the same bytes through two views (movie struct vs loader struct) keeps two different base registers: use a union alias in the layout struct to reproduce (0x154A0).
- Non-LTCG-lib or custom-conv stand-in needing an arg in EDI: give the stand-in a 2nd caller with variable args (else LTCG propagates the constant), make `this` the first use, keep `c` used twice after the opaque call without arithmetic, and add a local used twice to take ESI.

Split corrections
- 0x14FB0: the function runs 0x14FB0-0x151D0 (ghidra split it into 0x14fb0 size 0x3d and 0x14ff0 size 0x1ba; the jumps 0x1500d->0x1502b and the return at 0x151bf/0x151c9 prove it is one function; the 0x1ba piece at 0x14ff0 is not a function start).
- Ghidra's size for 0x14fb0 (0x3d/0x3f) is only the harness head window.

Merge items for header owners
- include/app/boottask.h (new): CBootTask : CRaceStage (vtable 0x3A9154, +0x1D0 CBootSub, +0x244 step), online pad helper declarations.
- include/app/feloadtask.h (new): SFeLoaderData view of CFeLoader (CFeLoader in include/app/feloader.h is sizeof 0x260 but fields reach +0x268; real size is larger), CFeVoicePool/CFeStreamVoice derived views declaring 0x1CBF30 Acquire and 0x1CB6C0 Open, FixupTextureTable, FeLoaderSlot3, EntityMgrSetLobbyCursor (0x1AE6F0, free __stdcall (CEntityMgr*, int)), table externs g_feMovieIds/g_feMovieFlags/g_feVoiceFile/g_feMovieBank/g_feMovieGain/g_audioVolumeA/B, g_feClearedFlag (0x4D6B30, the pack called it g_playerFlows+0x7010: that array is only 0x18A0 long, so it is a separate global).
- Suggested: CEntityMgr::Func_1AE6F0(int) member (this on the stack, ret 8), CVoicePool::Acquire(int) 0x1CBF30 (this=ECX, ret 4), CStreamVoice +0x15C volume field and Open (0x1CB6C0), CFeLoader fields (+0x1D0 CXmvMovie, +0x23C state, +0x240 movie index, +0x254 CAudioStream*, +0x258 CStreamVoice*, +0x264 packet-list object), CFeLoader::Slot3 (0x14D20).
- COnlinePlayerInput (screens_C_vt_003ABF34.h) is the same 0x188 object as CPad (input.h): g_onlinePlayers should be CPad g_onlinePlayers[].
- Files added: src/app/boottask.cpp, src/app/feloadtask.cpp, harness/app/boottask.drv.cpp, harness/app/feloadtask.drv.cpp, harness/app/feloadtask.statemachine.cpp.

Proposed config/symbols.csv rows
0x00012200,OnlinePadAxis0Active,func,cdecl,medium,n2_app,|value[0]| >= 0.3 on the active online pad
0x00012280,OnlinePadAxis21Active,func,cdecl,medium,n2_app,|value[21]| >= 0.3 on the active online pad
0x00012300,OnlinePadAxis20Active,func,cdecl,medium,n2_app,|value[20]| >= 0.3 on the active online pad
0x00012380,OnlinePadAxis19Active,func,cdecl,medium,n2_app,|value[19]| >= 0.3 on the active online pad
0x00012580,OnlinePadValue26,func,cdecl,medium,n2_app,returns CPad::Value(26) of the active online pad (result ignored)
0x00012760,CBootTask::Reset,method,thiscall,high,n2_app,vtable 0x3A9154 slot 0
0x00013AD0,CBootTask::Stop,method,thiscall,high,n2_app,vtable 0x3A9154 slot 4
0x000146E0,CStateMachine::SetState,method,custom,high,n2_app,this on stack; id on stack; arg in EDI; ret 0xC
0x00014730,FixupTextureTable,func,custom,high,n2_app,table in ESI; fixes up the packed table then each CPackedTexture
0x00014D20,FeLoaderSlot3,method,thiscall,medium,n2_app,vtable 0x3A9E7C slot 3; clears screen and sets lobby cursor on entity mgr
0x00014FB0,CFeLoader::LoadMovie,method,thiscall,high,n2_app,this on stack ret 4; function spans 0x14FB0-0x151D0
0x000154A0,CFeLoader::Func_154A0,method,custom,high,n2_app,this in EDI; terminates the movie and closes it

Context pack issues
- 0x14fb0 size (0x3d/0x3f/0x5f differ across sections) is a head window of a 0x220-byte function; pack listed 0x14ff0 as part of it only via the decompile file. Pack should detect jumps out of the window and print the full range.
- Callees 0x1cbf30 / 0x1ce140 / 0x1cb6c0 / 0x1ce6a0 were shown as "?" although audiostream.h declares Allocate (0x1CE140) and Play (0x1CE6A0): the decl lookup missed members declared with address in comments of a different form.
- g_onlinePlayers type (COnlinePlayerInput) hid that it is a CPad; field offsets +0x44/+0x90.. should have been matched against CPadDevice (CPad+4 device pointer) -- pack showed only "other: +0x4 +0x8 +0x44".
- convprobe "regs[edi]" for LoadMovie came from `push edi` (a save), not an argument.
