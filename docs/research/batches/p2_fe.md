Report p2_fe (screens C_vt_003ABFEC and screens_021)

va         | size | status       | attempts | note
0x000782C0 | 0x21 | MATCH        | 1 | C_vt_003ABFEC::Slot0 (phase dispatcher, tail jumps)
0x000780D0 | 0x83 | MATCH        | 1 | C_vt_003ABFEC::PollPrompt (Poll(0,true) then leave screen; PlayFeStartSound inline)
0x000817D0 | 0x21 | MATCH        | 1 | FormatCountText(dst,value): FormatInt(&value,dst,strings[0x3B4]); value address-taken stack param
0x000828C0 | 0x22 | MATCH        | 1 | C_vt_003AC004::AllGoalsMet (this=EAX, +4 = group, g_savedGoalMet[group*5+i])
0x000818F0 | 0xaa | MATCH        | 3 | C_vt_003ABEB4::Show; returns bool (header changed, see merge items); needs W4A aligned stand-ins
0x00082290 | 0xbc | MATCH        | 5 | RefreshGoalTexts(screen) __stdcall; needs dead CVec4 local + decl order (row, name, desc)
0x00081800 | 0xe5 | NONMATCHING  | 8 | FormatDistanceText; only store placement of the L" " local differs (see rules)

Matched 6 / attempted 7 / assigned 7.

New matching rules
- Dead stack-parameter slots are reused by LTCG for a local whose lifetime starts after the param's last use (a 4-byte local array lost its `push ecx`
  and was overlaid on the float param). Hoisting the local's init to function entry keeps the slot but then the stores are not sunk into the branch
  (the game has the slot AND the sunk stores): unresolved, see 0x81800.
- Callee-saved `this` in ESI for a stand-in: use `(int)this` twice with no arithmetic (`(int)this + 1` makes it arrive in EAX and be copied).
- For an aligned-frame screen function (`and esp,-8`), W4A_NEEDS_ALIGNED() (harness/frontend/flow/w4a_align.h) in the stand-ins of its callees SetText (0xC9240) and Refresh
  (0xD3AF0) and the this=ESI callee reproduced the frame; place it AFTER the first uses of register params (it perturbs EAX/ECX assignment otherwise).
- `and esp,-16` + `push ecx` frame with no aligned local visible in any callee: a dead `CVec4` local in the function itself reproduced it (callee stand-in CVec4 + shared leaf did not).
- Loop locals: declaration order sets prologue instruction order (int row before the two walking pointers gave `xor edi` before the spill store).
- 2-arg ECX/EDX + stack arg caller-pop stand-in: pinned `static void __fastcall Sink(int a,int b)` called with (goal, mode) gives ECX, EDX (harness/frontend/screens/screens_021.drv.cpp SsSinkGoal).
- <xtl.h> pulling headers (audio/musicplayerdata.h) clash with cg1/twod.h D3DDevice_SetPalette: declare `extern int g_language;` locally instead.

Split corrections
- none. (0x782C0 phase dispatcher is Slot0 of C_vt_003ABFEC; 0x780D0 is its helper at the TU start. 0x828C0 belongs to C_vt_003AC004 (caller 0x826F0 is its Slot0).)

Merge items for header owners
- include/frontend/screenmgr.h: C_vt_003ABEB4::Show changed from `void` to `bool` (it returns AL=1) and Func_82010() added; RefreshGoalTexts(C_vt_003ABEB4*) __stdcall decl added after the class;
  C_vt_003ABFEC gained PollPrompt() / Func_78160(); C_vt_003AC004 gained AllGoalsMet(). harness/frontend/flow/flowscreen_standins.h Show stand-in updated to return bool (flow C_vt_003AC1BC still matches).
- include/frontend/fecommon.h: added #include "cg1/unicode.h", FormatCountText, FormatDistanceText, FormatGoalText (0x81BB0, goal=ECX, mode=EDX, out on stack), g_goalNameIds[30].

Proposed config/symbols.csv rows
0x000780D0,C_vt_003ABFEC::PollPrompt,func,thiscall,likely,src/frontend/screens/C_vt_003ABFEC.cpp,"this unused; tail-called from Slot0"
0x000782C0,C_vt_003ABFEC::Slot0,func,thiscall,matched,src/frontend/screens/C_vt_003ABFEC.cpp,
0x00078160,C_vt_003ABFEC::Func_78160,func,"this=eax",guess,,"phase 1 of Slot0; not decompiled"
0x000817D0,FormatCountText,func,cdecl,matched,src/frontend/screens/screens_021.cpp,"FormatInt of text 0x3B4; value address-taken"
0x00081800,FormatDistanceText,func,"dst=esi",likely,src/frontend/screens/screens_021.cpp,"NONMATCHING store placement; metres on stack"
0x00081BB0,FormatGoalText,func,"goal=ecx mode=edx out=stack caller-pop",likely,,"not decompiled; goal text formatter"
0x00082010,C_vt_003ABEB4::Func_82010,func,"this=esi",guess,,"not decompiled; called by Show"
0x00082290,RefreshGoalTexts,func,stdcall,matched,src/frontend/screens/screens_021.cpp,"fills 5 goal rows of C_vt_003ABEB4"
0x000828C0,C_vt_003AC004::AllGoalsMet,func,"this=eax",matched,src/frontend/screens/screens_021.cpp,
0x003EAF58,g_goalNameIds,data,,likely,disasm,"30 text ids (0x4D7,0x4B0..); s_itemArg+0x24"

Context pack gaps
- 0x828C0 pack did not name the owning class; had to find via caller 0x826F0 (this=ECX, +4 index, +0xC bool) = C_vt_003AC004 Slot0.
- 0x817D0 pack did not note that the `lea eax,[esp+0x10]` value arg is the address of the 2nd stack parameter.
- g_race.input.m_b38 = 0x4AED44 was listed as g_onlinePlayers[4]; the globals table should map by address to the existing header field.
- 0x82290: pack said "this=ECX" but ECX is unused (push ecx is alignment pad); screen is the sole stack arg (__stdcall).
- No hint that audio/musicplayerdata.h cannot be co-included with racestats.h/cg1 headers (D3DDevice_SetPalette clash).
