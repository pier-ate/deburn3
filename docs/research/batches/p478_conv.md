p478_conv report (calling-convention pass). 1 of 12 matched; 11 left NONMATCHING with updated notes.

va | size | status | attempts | note
0x0006E370 | 103 | NONMATCHING | 4 | FlowState170_Mode4: not a convention problem; block order. Game falls into the case-3 body after `sub eax,2; jne end`, then the m_18 compare chain with `jne` back to case 3. Volatile reads of m_18 reproduce the memory-compare chain form, but our layout puts `pop edi; ret` after the dispatch and the case-3 body last. Tried case-3-first switch + goto, if (result==1) form, volatile chain.
0x00121B50 | 104 | NONMATCHING | 3 | CGearbox::Select: this=EDX (loop pointer takes ECX), y loaded to a register before divss. Game reloads m_count in the loop, loop entered by jmp. for-loop with indexed ratio moved this to EAX (worse). Reverted to the do-while.
0x001B2C60 | 106 | NONMATCHING | 3 | Utf8ToUnicode: CONVENTION FIXED (CONV_STACK(size) puts size on the stack, dst=EAX, src=EDX, EBX/EDI as game; added #include core/conv.h). Remaining: game keeps `first` in ESI and the table index in ECX; ours the reverse, plus a duplicated `*dst = 0` tail. 3 variants (unsigned long first, first-as-ch, ch declared later) all worse/equal.
0x000E6C40 | 107 | NONMATCHING | 0 (analysis) | Func_E6C40: this=ECX, type=EAX, index=ESI, spr=EBX (forwarded, never written), textIndex on stack, ret 4 + `push ecx` pad. Ours has spr on the stack (ret 8) only because FeRowSetLabel 0xE4340 (same TU, NONMATCHING) takes spr on the stack; all game callers of 0xE4340 are in alignment mode (alignscan). Fix FeRowSetLabel first (affects 0xE5B10, 0xE6200, 0xE5270, 0xE53E0, 0xE7640, 0xE68F0).
0x000D7730 | 109 | NONMATCHING | 0 (inspected) | CFeFlashSprite::SetPhase: t arrives in XMM2 not XMM1; body-driven (ours hoists all three constants at entry; game loads 0.5 into XMM2 after the zero compare). Already tried extensively (see note in source).
0x0008B300 | 110 | MATCH | 2 | C_vt_003ABF04::Slot2: added CONV_ALIGN_OBJ() (dead CVec2) at the top; CONV_ALIGN_NEED() did nothing. NONMATCHING removed. Rule: `push ebp; mov ebp,esp; and esp,-8; push ecx` frame with no local in a slot function = CONV_ALIGN_OBJ (esc34).
0x0019C250 | 114 | NONMATCHING | 0 (+3 variant runs of LaneClear) | FirstCar: lane is ESI in the game because game LaneClear 0x19C1F0 clobbers ECX (`cvttss2si ecx`; setg al). Ours LaneClear uses EDX/EBX, leaves ECX intact, so LTCG keeps lane in ECX and this in ESI. Root is LaneClear's body (maxParam loaded first into EDX, ECX as scratch); maxP-first / early-return variants gave 31-32 diff lines.
0x001588A0 | 125 | NONMATCHING | 2 | GetLayoutBoxEnd: index (EDX in game) stays on the stack. Tried calling from HarnessEntry directly, and consuming the result through a __forceinline helper (no CVec2 local in the caller). Harness edit kept: harness/camera/camera_003.drv.cpp now has StoreEnd() helper (DrawBox otherwise unchanged); sibling GetLayoutBoxPos still MATCH.
0x0012D280 | 131 | NONMATCHING | 0 (inspected) | EdgeDots: third register param (EDX) on stack, ret 0xc vs 8. Driver CallDyn also writes g_dOut = ClampToBounds(..) (CVec4 write: R11) in the same helper that calls EdgeDots; previous notes say a separate noinline helper did not help; not retried.
0x00198F90 | 137 | NONMATCHING | 0 (inspected) | TruncateTimeToHundredths: t in XMM0 not XMM1; game recomputes t*(1/60) late in XMM1 (two live consts xmm3/xmm4); body shape, not boundary.
0x000BFB50 | 139 | NONMATCHING | 0 (analysis) | LookBasis: hidden CMatrix slot is EBX direct in the game; ours `push ebx; mov ebx,[ebp+8]`. Game CamLookAt 0xBFBE0 itself takes its own slot on the stack and passes EBX = lea [esp+0x30]. Driver already calls via a vector-free noinline helper (no change).
0x00121C00 | 139 | NONMATCHING | 0 (analysis) | MakeBasis: same as LookBasis (slot EBX direct vs stack). Note: src caller at C_vt_003B1188.cpp ~1194 calls both MakeBasis and LookBasis with local CMatrix; unknown whether it is the alignment edge that re-homes EBX.

Tool calls: ~58.

New matching rules
- A slot function (`and esp,-8` frame, no locals, callees all W/aligned): CONV_ALIGN_OBJ() matched 0x8B300 where CONV_ALIGN_NEED() produced no change (esc34 order should read: NEED does not always realign; OBJ may be needed).
- `equiv.py` "different (convention)" is often a symptom: of 12 listed, 0x6E370 (block order), 0x19C250 (callee clobber set from LaneClear's body), 0xE6C40 (callee FeRowSetLabel takes spr on the stack) were not boundary bugs of the function itself. Look at the callee's clobber set / convention first (convprobe on each callee, and compare with the game's `cvttss2si ecx`-style scratch use).
- Utf8ToUnicode-style: size on the stack in the game while 3 register candidates exist = CONV_STACK(size) in src (ECX is skipped because the first use is a byte load into CL).

Split corrections: none.

Merge items for header owners: none (no include/ changes).

Files changed
- src/frontend/flow/C_vt_003AC170.cpp (Mode4 restructured: case 3 first + goto, volatile m_18 reads; still NONMATCHING; check it is no worse: 8/11 matched, same as before? Not verified against a baseline count)
- src/traffic/traffic_001.cpp (note only)
- src/cg1/string/unicode.cpp (CONV_STACK(size), core/conv.h include)
- src/frontend/widgets/C_vt_003AB500.cpp (note only)
- src/frontend/screens/C_vt_003ABF04.cpp (Slot2 CONV_ALIGN_OBJ, MATCH)
- src/world/world_008.cpp (note only)
- src/camera/camera_003.cpp (note only), harness/camera/camera_003.drv.cpp (StoreEnd helper)
- src/traffic/C_vt_003B1188.cpp (note only)

Proposed symbols.csv rows: none.

Context pack gaps: tools/tryfn.py prints each function's diff BEFORE its status line (easy to misattribute); a header line naming which printed block belongs to which target would help. No ctxpack for this batch (tasks gave convprobe/tryfn only).
