p374_fron report
va | size | status | attempts | note
0x000E09F0 | 0x2a6 | MATCH | 2 | Func_E09F0: loop over +0x40.. slots must index from a base at +0x48 (p[-2],p[-1],p[0]); stand-in in drv removed, src is the real callee now
0x000E0E80 | 0x2a7 | MATCH | 7 | Func_E0E80 (declared in include/frontend/C_vt_003AB4D0.h): needs CONV_ALIGN_NEED() (CVec2 temp stored to a member), CVec4-id order {lo,hi}=0x24D40000,0xE137FC23, `float zero = g_fe571668` declared after the Active() read
0x000ED280 | 0x2a7 | NONMATCHING | 2 | DrawFeIconBox: instruction sequence/calls/frame size match, stack slot layout differs (white vec, name, at positions), pivot*size operand order not controllable
0x00097520 | 0x2ab | not-attempted | 0 | out of tool budget (needs stand-ins for 0x96BA0/0x96FE0 and ~60 globals)

REGRESSION (needs coordinator): 0xD8400 RefreshStatus matched before; adding E0E80 (which calls it, as the game does at 0xE0E94... caller 0xE0EA0) changes its register allocation (this EBX / profile EDX vs game EBP / EBX). Annotation changed to NONMATCHING. Tried 4 harness call contexts, none restores it.

New rules
- A CVec2 temporary stored straight into a member through a pointer (`*act = CVec2(x, 0)`) in an ebp8 'entry-aligned' function: add CONV_ALIGN_NEED() or the function realigns with and esp,-8 (esc30 again, 0xE0E80).
- Out-of-line Free stand-in (mem=EAX, layer=ECX, this stack): body must write mem to a sink first, else mem is pushed on the stack (drv stand-in in C_vt_003AB4D0.drv.cpp updated).
- Adding a caller of a matched callee in src can change the callee (RefreshStatus) even when alignment contexts agree.

Merge items: include/frontend/C_vt_003AB4D0.h: added Func_E0E80() and Func_DA0B0() declarations. src/frontend/widgets/widgets_007.cpp: added includes (fedraw.h, fesprite.h, C_vt_003AB5D8.h, track/texdict.h, cg1/cgsid.h, vehicle/collisionhull.h). New externs defined only in harness: g_fe4A1D50 (void*), g_fe4A1D54 (bool), g_fe571668 (float 0.0) - need data definitions in the final link (TU C_vt_003AB4D0).

symbols.csv rows
0x000E0E80,C_vt_003AB4D0::Func_E0E80,function,thiscall-stack,medium,p374_fron,idle state: frees every heap block of the picker
0x000DA0B0,C_vt_003AB4D0::Func_DA0B0,function,thiscall-stack,low,p374_fron,not decompiled; realign16 callee of E0E80
0x004A1D50,g_fe4A1D50,data,,low,p374_fron,texture-heap block (layer+8) freed by Func_E0E80
0x004A1D54,g_fe4A1D54,data,,low,p374_fron,bool flag cleared by Func_E0E80
0x00571668,g_fe571668,data,,low,p374_fron,dynamic float 0.0 stored to +0x704

Pack notes: ctxpack listed E0E80 as a free __stdcall; it is a member of C_vt_003AB4D0 (this pushed = g_widgetMgr+0x70). Frame diff in tryfn prints the diff BEFORE its header line.
Splits: none.
