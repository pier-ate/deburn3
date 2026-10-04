Batch p36_fe report

va         | size  | status        | attempts | note
0x0006B5B0 | 0x187 | NONMATCHING   | 8        | C_vt_003AC118::OnMessage (flow_014.cpp). Every instruction matches except the call to CSeries::LoadStage 0x2D5B0: harness stand-in gets this in ECX, original has EDX (stand-in problem, not the body). Tried 5 stand-in shapes (shift count, ECX loaded first, stage-first orders). Batch size 0x1ec is wrong: code ends 0x6B737.
0x00069460 | 0x191 | MATCH         | 3        | C_vt_003AC174::OnMessage (new TU file + driver). Stand-ins needed: Apply this=EAX (read before the call), Func_828F0 this=EBX (loop recipe from C_vt_003AC184 driver).
0x0006F590 | 0x85  | MATCH         | 2        | FlowState108_6F590
0x0006F350 | 0xFF  | MATCH         | 2        | FlowState108_6F350
0x0006F7A0 | 0x144 | MATCH         | 2        | FlowState108_6F7A0
0x0006F500 | -     | MATCH (was NONMATCHING) | - | fixed as a side effect with the new rule below.

New matching rules
- Two calls differing only in one arg with the CgsID vehicle loaded BEFORE the compare (movzx pos; dec; mov ecx/eax,vehicle; push; je) = `int p = pos - 1; CgsID v = m_vehicle; if (p != 0) Open(a, v); else Open(b, v);` (locals first, if/else with the fall-through arm = the `!= 0` one). Ternary arg, switch(pos) and `pos == 1` forms all failed (0x6F500, 0x6F590).
- Switch on pos with `sub eax,0; je X; dec eax; jne exit` and bodies laid out 1 then 0: write `case 1:` before `case 0:`; load a shared CgsID local before the switch (0x6F7A0).
- A `switch(result)` where the pos-switch is `default:` placed first, `case 0x24` second, `case 3: ...; break;` last reproduces the layout (shared "mov al,1" tail at the end) (0x6F350).
- `push ecx` after `and esp,-16` in 0x82FC0 is only the pad: its stack arg is the pushed bool, not ECX.

Split corrections
- 0x6B5B0 size is 0x187 (ends 0x6B737, nop pad), not 0x1EC; 0x69460 is 0x191 (ends 0x695F1, not 0x1F7); 0x6F350 0xFF; 0x6F7A0 0x144.

Merge items (all ADD-only, already applied in include/)
- include/frontend/screenmgr.h: C_vt_003ABFD4::Func_828F0(bool) (this EBX, stack arg, ret 4); C_vt_003AC04C::Func_84E20() (this EAX); C_vt_003AC0D0::Func_82FC0(bool) (this EAX, stack arg, ret 4).
- include/frontend/loadscreen.h: CFrontEndRequest::Func_61E40() (this ESI).
- New files: src/frontend/flow/C_vt_003AC174.cpp, src/frontend/flow/flow_014.cpp, harness/frontend/flow/C_vt_003AC174.drv.cpp, harness/frontend/flow/flow_014.drv.cpp. Edited: src/frontend/flow/C_vt_003AC108.cpp (added 3 functions, rewrote 6F500 to match), its driver (cases 8-10).
- 0x4D5254 is the high half of g_raceMusicId (pack listed it as g_race+0x2d0b4).
- Open: LoadStage stand-in with this=EDX (stage=EAX): original loads ECX=g_session(+8 setup base) first and stores to [edx+0x10]; my stand-in mimic still gave ECX. A real fix may be the matching real CSeries::LoadStage (gamedata.cpp, itself NONMATCHING for this reason).

symbols.csv rows (proposed)
0x0006F350,FlowState108_6F350,function,thiscall-ish(eax=result;ecx=state),medium,p36_fe,C_vt_003AC108 result handler sub-state 0 (main menu list)
0x0006F590,FlowState108_6F590,function,(eax=result;ecx=state),medium,p36_fe,C_vt_003AC108 result handler (second vehicle pick)
0x0006F7A0,FlowState108_6F7A0,function,(eax=result;ecx=state),medium,p36_fe,C_vt_003AC108 re-open handler by m_pick
0x00082FC0,C_vt_003AC0D0::Func_82FC0,function,member(this=eax;stack bool;ret 4),low,p36_fe,aligned frame
0x000828F0,C_vt_003ABFD4::Func_828F0,function,member(this=ebx;stack bool;ret 4),low,p36_fe,aligned frame
0x00084E20,C_vt_003AC04C::Func_84E20,function,member(this=eax),low,p36_fe,
0x00061E40,CFrontEndRequest::Func_61E40,function,member(this=esi),low,p36_fe,caches session flags into the block

Pack issues
- ctxpack lists `push ecx` after `and esp,-16` in 0x82FC0 as "ecx first read"; it is the alignment pad.
- Sizes of all four TUs' functions (batch list) were larger than the real extents; the "note" lines in the pack were right.
- Pack shows 0x6F500 NONMATCHING in the existing TU but not the fix; the "vehicle loaded first" rule above fixes it.
