p82_prof report (src/profile/profile_001.cpp)

va | size | status | attempts | note
0x1B6F0 | 0x6f | MATCH | 3 | AddClamped(record=EAX, amount=ECX): clamp +0x40 to [0,1999999999]. Needs a char-pad view struct (SClampView) so record stays in EAX; a raw int* local gave ECX/EDX.
0x1B5C0 | 0x73 | NONMATCHING | 3 | ResetProfile: only `mov al,1` missing (original returns true; savegame.h declares void; return type is in the mangled name). memset(goalMet,0,20) gives the 5 dword stores in the right order.
0x1D010 | 0x79 | MATCH | 2 | AllGoalsDoneFor(int key): `if (count>=5) return true; return false;` avoids the xor eax,eax that `return count>=5` adds.
0x1CED0 | 0x80 | MATCH | 2 | UpdateCupFlags(): switch 1..4 with slot var; GetCupType stand-in must be a leaf that keeps EDX (loop var lives in EDX across the call).
0x1BA00 | 0x85 | NONMATCHING | 6 | SProfileRecord::RecordBestA(float value=XMM0, CgsID car, CgsID track), this=EDI. Only prologue/epilogue push order (orig ESI,EBX; ours EBX,ESI).
0x1BAF0 | 0x85 | NONMATCHING | 1 | RecordBestB, same as 0x1BA00 (+0x2A0 / carB).
Totals: 3 MATCH / 6 attempted / 6 assigned. TU profile_001 14/20 (was 11/14 annotated), profile_003 1/3 and game_006 6/6 unchanged.

New matching rules
- A float param stays in XMM0 across a cdecl callee only if the harness stand-in does not clobber XMM (FindTrackIndex stand-in now carries the real loop body, no g_fp()). Same for EDX: a loop counter kept in EDX across a call needs a leaf stand-in (GetCupType).
- Pointer-walk first loop (`const float *p = view->best; int i=0; for(; i<N; i++,p++)`) with `int i = 0` declared BEFORE the pointer reproduces `xor ecx,ecx` before `lea edx`.
- Fields reached through a typed view struct (char pad[N]; T field) keep `this` in its register and keep base+disp addressing; a hoisted `float *best = this+off` local steals a callee-saved register.
- `return count >= 5;` -> xor eax,eax; cmp; setge. `if (..) return true; return false;` -> cmp; setge al only.
- A void-declared function that the original returns bool from cannot be redefined bool (mangled return type): needs header change.

Split corrections: none.

Merge items
- include/game/savegame.h: ADDED two declarations to SProfileRecord (RecordBestA/RecordBestB, 0x1BA00/0x1BAF0). The caller Func_61FC0 (0x61FC0, 0x622D8 and 0x6227D) should call g_profile->RecordBestA/B(value, car, track) (this=EDI, XMM0).
- include/game/savegame.h:61 ResetProfile should be `bool` (0x1B5C0 returns true in AL); then update stand-ins harness/frontend/screens/screens_016.drv.cpp:32 and harness/game/savegame.drv.cpp:61 and re-run those TUs.
- AddClamped(SProfileRecord*, int) (0x1B6F0) has no header declaration; caller 0x622E5 (Func_61FC0) needs one; the +0x40 field is not really in SProfileRecord (placeholder: the esi at that call is something else, check). UpdateCupFlags() and AllGoalsDoneFor(int) (0x1D010, callers 0x1BDC0 / 0x7C250) also have no header declaration.
- Callers 0x7C250 calls AllGoalsDoneFor(ecx=key).

Proposed symbols.csv rows
0x0001B5C0,ResetProfile,function,custom(record=EBX),medium,p82_prof,returns true in AL
0x0001B6F0,AddClamped,function,custom(record=EAX amount=ECX),medium,p82_prof,adds to int at +0x40 and clamps to [0 1999999999]
0x0001BA00,SProfileRecord::RecordBestA,function,thiscall(this=EDI value=XMM0) ret 0x10,medium,p82_prof,per-track best at +0x20C and carA
0x0001BAF0,SProfileRecord::RecordBestB,function,thiscall(this=EDI value=XMM0) ret 0x10,medium,p82_prof,per-track best at +0x2A0 and carB
0x0001CED0,UpdateCupFlags,function,cdecl,medium,p82_prof,flags g_cupDone[1..4] from unlocked events
0x0001D010,AllGoalsDoneFor,function,custom(key=ECX) ret AL,medium,p82_prof,five or more done goals for the key
0x0044D122,g_cupDone,data,bool[5],medium,p82_prof,indexed by cup type 1..4
0x0039FB00,g_goalCarTable,data,int[20],medium,p82_prof,key per goal (compared in 0x1D010)
0x0044D240,g_profileCopyA,data,0x278 bytes,low,p82_prof,copy of g_carUnlocked area made by ResetProfile
0x0044D4B8,g_profileCopyB,data,0x162 bytes,low,p82_prof,copy of g_carUnlocked area made by ResetProfile

Pack gaps
- Callees 0x1AF70 and 0x1B2B0 shown with no decl; I invented Profile_1AF70(record=EDX)/Profile_1B2B0(dst=EDX) and added FSink2-based stand-ins in the driver.
- tryfn prints each function's diff ABOVE its header line for non-matching ones (confusing with grep -A); the pack could mention it.
- Pack named 0x1ced0 size 0x80 but the entry shows 0x70 (table at 0x1CF40 follows).
