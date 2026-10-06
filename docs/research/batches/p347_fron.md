p347_fron report
va | size | status | attempts | note
0x000C7CF0 | 0x215 | NONMATCHING | 8 | FeArrowDraw: same maths as DrawFeIconSprite 0xF9410; we hoist zero into XMM4 (game re-xors xmm0), frame 0x38 vs 0x40, uv stores scheduled differently; tried texture-read late, m.t zero-then-fields, half assignment forms, no named neg, uvs as CVec2
0x000AB520 | 0x221 | NONMATCHING | 5 | C_vt_003AC0B8::Slot0: convention (this=ECX) and branch order right; ours tail-merges Back/Pressed10/Accept stores and Play calls; game keeps stores whole and shares only the Play call
0x0006B380 | 0x222 | NONMATCHING | 8 | C_vt_003AC16C::OnMessage: structure + this=ESI/zero=EBX match through case 3; diffs: GetPickedVehicle stand-in picker in ECX (game EAX), field load order in setup block, fill loop becomes rep stosd (game reloads g_fe_463B14 each iteration)
0x000C8CD0 | 0x23F | NONMATCHING | 1 | FeTitleApplyStyle: written from the disassembly, builds and links; diff not worked (heap ptr in EBX vs ESI, imm name arg, locals)
Progress after: C_vt_003AB490 4/9, C_vt_003AC0B8 1/3, flow_014 0/2 (no previously matching function regressed: SetupArrow, Func_C8A60, Release, FeTitleLayoutText, Func_AB320 still MATCH).

New rules / observations
- A virtual Slot0 under test: call it through a CScreen* of a dummy global instance (C_vt_003AC0B8 g_screen0B8); a typed g_screenMgr member devirtualises (no symbol) and a qualified call gives this=EAX instead of ECX.
- extern int arrays declared in src but defined in the driver are seen by LTCG as distinct objects (rep stosd for a fill loop whose bound the game reloads); raw storage + /alternatename for the array did not change that (0x6B380).
- widget_standins.h pulls render/eatrax.h whose CFont clashes with hud/hudwidget.h: stand-ins needing CHudSprite go in their own harness file (C_vt_003AB490.apply.cpp).
- netsession_min.h in a driver needs g_netSession as raw storage + alternatename (CLobbyClient virtuals otherwise unresolved).

Split corrections: none.

Merge items
- include/frontend/menuflow.h: C_vt_003AC16C m_data[8] replaced by m_index (+0x18, uchar), m_picking (+0x19, bool), m_data[6]; CheckSize added (size 0x20 unchanged).
- New externs declared locally in src (no header): g_tourTracks (0x463BE0, CgsID[]), g_fe_463B14/18, g_fe_463B2C[], g_fe_463C63, g_fe_463C64 (flow_014.cpp); g_feTextHeap, g_fe_5A3759 (C_vt_003AB490.cpp). Owners should add proper declarations.
- New harness files: harness/frontend/widgets/C_vt_003AB490.real.cpp (real TransformPoints), .wstring.cpp (real WStrFormat/WStrCpy), .apply.cpp; harness/frontend/online/C_vt_003AC0B8.list.cpp (CFeListPos Prev/Next).

symbols.csv rows
0x00463BE0,g_tourTracks,data,CgsID[],low,p347_fron,vehicle picked per tour round (indexed by C_vt_003AC16C m_index); 8-byte entries
0x0006B380,C_vt_003AC16C::OnMessage,func,thiscall,low,p347_fron,tour vehicle-pick state (NONMATCHING)
0x000AB520,C_vt_003AC0B8::Slot0,func,thiscall,low,p347_fron,per-frame input of the game-filter screen (NONMATCHING)
0x000C7CF0,FeArrowDraw,func,cdecl,low,p347_fron,arrow sprite draw callback (NONMATCHING)
0x000C8CD0,FeTitleApplyStyle,func,stdcall,low,p347_fron,title text style (style=EAX w on stack; NONMATCHING)

Pack gaps
- ctxpack gave 6-arg WStrFormat arg4 only as regs[ebx]; the 0xC8CD0 pack did not say the 5-push call is (dst,fmt,a1,a2,a3,EBX=0).
- Pack listed no stand-in for GetPickedVehicle's EAX convention in flow harnesses; the stand-in tried (ECX) is wrong.
- tools/tryfn.py prints each function's diff body BEFORE its status line (confusing with several non-MATCH functions).
