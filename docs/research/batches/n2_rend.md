Report: batch n2_rend (Sonnet). 9 of 12 assigned functions MATCH in the harness (per-function evidence only); 1 NONMATCHING; 2 not attempted (bad extents).

va | size | status | attempts | note
0x0002F330 | 0x4a | MATCH | 4 | CGraphicsManager::BeginView(view): this EAX, view ECX. RW stand-in RwCameraBeginUpdate MUST be pinned (PIN_FUNC) else LTCG tail-jmps with the arg in EAX.
0x00030120 | 0x30 | MATCH | 2 | SBlurSet::Relocate, this ECX (PIN_METHOD in driver). Loop must re-read parts via a union int/ptr field: partsOff += (int)this; e=(char*)parts+i*0x1c; e->off_c += (int)e;
0x000300A0 | 0x7d | MATCH | 4 | SetPartMode(SBlurSet*, int mode): copy `signed char c = s->cur` into a local first, else `mode` stays on the stack.
0x00031330 | 0x64 | MATCH | 1 | TransformDirection(const CMatrix&, const CVec4&): TransformPoint's asm without the translation add; added as header inline to include/core/matrix.h; HEADER_INLINE marker in radialblur.cpp.
0x000313A0 | 0x3c | MATCH | 3 | BlurSlotSet(slot ECX, id ESI, value EDI): store `value` LAST (after the if-block) so EDX is busy and value gets EDI.
0x00031E10 | 0x59 | MATCH | 4 | DrawBlurParts(view EAX, set ESI, 5 stack args, ret 0x14): CONV_STACK the two unused stack params or they are dropped (ret 0xC).
0x000402C0 | 0x4b | MATCH | 1 | RestoreBackBuffer(gm): inlined D3DDevice_GetBackBuffer2(0) (no NULL test) + SetRenderTarget(bb, *(gm+0x868)) + out-of-line Release.
0x000405F0 | 0x6d | MATCH | 4 | SetViewTransforms(view): copy +0x6E0 block to +0x500 (0x3FE10), SetTransform VIEW inlined + PROJECTION out of line (use pointer m and &m[1] so the base stays in EBP), SetVSConstant4(0x70,+0x5C0).
0x00040AE0 | 0xab | MATCH | 3 | NormaliseLook(CMatrix*) __stdcall: `CMatrix t=*m;` then inline asm (esi=m, edi=&t, six integer moves, movss/shufps/mulps with memory operands) then `m->row[3] = -m->row[3]`.
0x00042AD0 | 0x2a | NONMATCHING | 8 | FeViewDrawPasses: only the prologue differs (game: dead push ecx / push ebx on entry = stack-alignment mode; ours shrink-wraps). Tried dead CVec2/CVec4 local, early-return form, aligned CVec4 locals in the 0x41480/0x41EC0 stand-ins, aligned caller helpers (these move 0x41480's record from EBX to the stack).
0x00041480 | 0x3d6 (task said 0x7f) | not-attempted | 0 | extent wrong in the task list; real function is 0x41480-0x41856 (0x3d6 bytes, x87/SSE heavy, record in EBX).
0x000318E0 | 0x34 | not-attempted | 0 | FALSE START: not a function entry (begins with `fnsave [ebp]`, i.e. mid-instruction bytes). No direct callers.

Counts: 9 MATCH / 10 attempted / 12 assigned. radialblur.cpp harness 6/6 (incl. 0x31330, which was not in the task list but is the same TU's matrix helper... it WAS in the list as 0x31330); water.cpp 3/4.

New matching rules
- A non-LTCG stand-in defined in the same module (RW function like RwCameraBeginUpdate) gets a register convention and the call becomes a tail jmp unless it is pinned: PIN_FUNC(RwCameraBeginUpdate); also return a volatile read, not the argument, so the caller doesn't keep the arg alive.
- Copy a signed-char field to a local first when a register parameter would otherwise be spilled to the stack (SetPartMode): the early-out test then no longer makes the parameter's first use "late".
- A leaf whose params arrive in ESI/EDI (no call inside) = the params live across scratch temps: keep EDX/ECX busy by ordering (the store of the 3rd param goes after the branch).
- Unused stack params of a callee-pop function: CONV_STACK() each, otherwise ret N shrinks.
- d3d8ltcg function inlined for one constant state but called for another (SetTransform VIEW inline, PROJECTION call): the stand-in must be a plain `extern "C" inline` with the real body (projection special case) so only the constant-folded call inlines; rename the shared forceinline copy with `#define D3DDevice_SetTransform D3DDevice_SetTransformShared` around the include of harness/render/d3d.standins.cpp (harness/render/water.d3d.cpp). The new definition must be extern "C" or the stdcall name mangles differently and the link fails.
- To get (dst=EAX, src=EDX) in a struct-copy stand-in: touch dst first (store it to a global), then copy; add g_fp() so EAX is clobbered (the game reloads the base from EBP, i.e. keeps `m` in a long-lived register).
- Adding aligned-frame helpers to a driver can move an unrelated callee stand-in's parameter (0x41480's record EBX -> stack): re-run convprobe match after any driver change.
- Inline-asm header functions (esi/edi named, stack param, ret 4): copy with `CMatrix t = *m;` (rep movsd) and write the asm explicitly; compiler-generated float element copies use movss, the game's asm uses integer moves.
- `struct *p = base; f(p); g(p + 1)` (array stepping) keeps the base in a callee-saved register and emits `add ebp,0x40`; separate field addresses give two `lea`.

Split corrections
- 0x41480: task list/config extent 0x7F bytes; real extent is 0x41480-0x41856 (0x3D6 bytes). 0x41EC0 is the next pass.
- 0x318E0: not a function start; remove from the function list (bytes belong to the code ending at 0x31914, decoded from the middle of an instruction).

Merge items (header owners)
- include/core/matrix.h: ADDED inline TransformDirection (0x31330), before the CQuat comment.
- include/render/graphicsmgr.h: ADDED CGraphicsManager::BeginView(int view) (0x2F330, this EAX, view ECX).
- include/render/radialblur.h: ADDED (before #endif) includes of core/matrix.h and render/graphicsmgr.h, structs SBlurPart/SBlurSet, SetPartMode, BlurSlotSet, DrawBlurParts, externs g_blurSlotValue/Queued/Count/List.
- NEW include/render/water.h (SWaterView, SetViewTransforms, NormaliseLook, RestoreBackBuffer, FeViewDrawPasses).
- NEW files: src/render/radialblur.cpp, src/render/water.cpp, harness/render/radialblur.{drv,rw}.cpp, harness/render/water.{drv,d3d}.cpp.
- src/camera/C_vt_003A93D0.cpp declares `extern void __stdcall NormaliseLook(CMatrix*)`; now defined in water.cpp with that convention; its harness stand-in is unaffected (camera TUs re-checked, no change).
- include/frontend/feview.h cannot be included next to <xtl.h> (cg1/twod.h clash on D3DDevice_SetPalette), so water.cpp redeclares g_feViewPasses/FeViewPassA/FeViewPassB locally.

Proposed symbols.csv rows
0x0002F330,CGraphicsManager::BeginView,func,"this=eax view=ecx",matched,render/radialblur,"selects view rect/camera pair then RwCameraBeginUpdate"
0x00030120,SBlurSet::Relocate,func,"this=ecx",matched,render/radialblur,"file offsets to pointers"
0x000300A0,SetPartMode,func,"s=eax mode=edx",matched,render/radialblur,
0x00031330,TransformDirection,func,"ret slot=eax m,p on stack cdecl",matched,render/radialblur,"header inline (core/matrix.h) out-of-line copy"
0x000313A0,BlurSlotSet,func,"slot=ecx id=esi value=edi",matched,render/radialblur,
0x00031E10,DrawBlurParts,func,"view=eax set=esi 5 stack args stdcall",matched,render/radialblur,
0x000402C0,RestoreBackBuffer,func,"gm on stack stdcall",matched,render/water,
0x000405F0,SetViewTransforms,func,"view on stack stdcall",matched,render/water,
0x00040AE0,NormaliseLook,func,"m on stack stdcall",matched,render/water,"rigid inverse in place"
0x00042AD0,FeViewDrawPasses,func,"rec=eax",nonmatching,render/water,"prologue only"
0x0003FE10,CopyViewBlock,func,"dst=eax src=edx",unmatched,render/water,"0x174-byte camera block copy; not decompiled"
0x0075D740,g_blurSlotValue,data,int[16],medium,render/radialblur,"inside g_feShowCars; index slot+id*4"
0x0075D960,g_blurSlotQueued,data,int[16],medium,render/radialblur,
0x0075D940,g_blurSlotCount,data,int[4],medium,render/radialblur,
0x0075D2A0,g_blurSlotList,data,int[64],medium,render/radialblur,"index slot+n*4"

Context pack gaps
- The task list gave 0x41480 as 0x7f bytes but the pack header says 0x3d6: ctxpack should warn when sizes disagree.
- Pack did not flag 0x318E0 (no callers, starts with fnsave) as a false start.
- Pack did not say frontend/feview.h cannot be combined with <xtl.h>; found by compile error.
- 0x34F8F0's stand-in is only named by file (shadow.drv.cpp, static); had to copy it.
- 0x31E10's parameter order (5 stack params, 2 unused) had to be reconstructed from the caller's push sequence (0x30790-0x307ca); pseudo-C param names did not map.
