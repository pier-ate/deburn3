p263_phys report

va | size | status | attempts | note
0x00180650 | 0x167 | MATCH | 1 | FxPoints180650(const float *src /*EAX*/, SFxPoints *out /*ECX*/); real body replaces the stand-in in harness/physics/corona.drv.cpp (callers 0x180520/0x186C20 now see the real callee; tryfn: 12/24 corona matched, was 11)
0x00131780 | 0x161 | MATCH | 3 | PartProbeExtents(float *out /*EBX*/, CPartProbe *probe /*EDI*/, const SPartMesh *mesh /*ESI*/), free cdecl
0x001803c0 | 0x15e | NONMATCHING | 8 | SFxCrashCarEx::UpdateEffects(CCoronaFx *fx) (this=ESI, ret 4). Only two diffs: wheel-state cmp base/index swapped (same as 0x180520) and final `racer->m_16c4 < 0.1f` (game loads value to XMM0, const to XMM1, comiss xmm1,xmm0)
0x00181610 | 0x16a | NONMATCHING | 7 | SFxCrashCarEx::DoVehicleSteam(fx, float, const SFxPoints*) this=ECX ret 0xC; convention/frame/call set-up match, scheduling of the entry loads differs (game reloads this->def into EDX, steam block in ESI)
Counts: 2 matched / 4 attempted / 4 assigned.

New matching rules
- CMatrix::operator* (0x116E0) called out of line: do NOT use #pragma inline_depth(0) around the caller; it also turns the inline CMatrix::operator= into a call. Without the pragma the compiler already calls operator* out of line and `CMatrix m; m = a * b;` reads the rows through EAX (movaps from [eax]) exactly like the game (0x1803C0).
- `CMatrix m = x;` copy-constructs with rep movsd; `CMatrix m; m = x;` gives the four movaps (0x181610). Same for CVec4 p (`CVec4 p; p = v;` = movaps).
- A loop like `for(i<4) out[i] = MaxF(out[0], k)` (reads out[0] every iteration, stores out[i]) is the shape of 0x131780's clamp: the game really reads [ebx] each time; MaxF loop is not unrolled (asm body).
- Reading pointer fields of the mesh/args (m->verts) in every call (no cached local) reproduces the game's reload of [esi+8] before each Func_130B40 call and puts mesh/probe/out in ESI/EDI/EBX with declaration (out, probe, mesh).
- A byte-sized local passed to a stack `char`/`bool` param: declare the callee params `bool` / `signed char` (0x1807C0 reads arg7 with movsx byte [ebp+0x20]) so the caller pushes the dword slot.

Split corrections: none.

Merge items for header owners (additions only, all already applied)
- include/physics/corona.h: SFxPoints changed from {int a,b} to {float a,b} (it is the 8-byte float pair filled by 0x180650); FxPoints180650 now takes (const float *src, SFxPoints *out); FxWheelEffect's 4th/6th/7th params retyped (const CMatrix *mat, bool flag, signed char sel) and its stand-in in harness/physics/corona.drv.cpp updated. Added: g_fxPts* externs (0x7547DC, 0x41A548..0x41A558), SFxCrashRacer/SFxCrashSlot/SFxCrashCarEx (+UpdateEffects, DoVehicleSteam), FxSub180EE0/17FB10/17FFF0, SFxSteam* views, g_vecZero4A3830, g_fx7547D8, FxSpawnSteam.
- include/physics/partfx.h: added g_partProbeT[7] (0x40B050), g_partProbeTZero (0x4A38F0), SPartMeshVerts (SPartMesh +0x08 = vertex array pointer; SPartMesh.pad08 should become `const CVec4 *verts` + 4 bytes), PartProbeExtents.
- g_vecZero4A3830 is declared extern in src/vehicle/C_vt_003B1108.cpp and now also in corona.h (same type CVec4); harness stand-in defined in harness/physics/corona.drv.cpp.
- Harness: new harness/physics/corona.vec4.cpp (inline_depth(0) + include src/core/vec4.cpp) is NOT needed any more and links the out-of-line CMatrix::operator* real body; keep it (the harness needs a definition of operator* at 0x116E0 as the callee).

symbols.csv rows
0x00131780,PartProbeExtents,function,cdecl(EDI probe;EBX out;ESI mesh),medium,p263_phys,four extents along probe axes via eight Func_130B40 calls; clamps to >=0.05
0x001803C0,SFxCrashCarEx::UpdateEffects,function,thiscall(ESI this; fx on stack; ret 4),medium,p263_phys,matrix-carrying variant of FxCrashUpdate 0x180520
0x00180650,FxPoints180650,function,custom(EAX src;ECX out),high,p263_phys,two clamped blend factors from a float pair
0x00180EE0,FxSub180EE0,function,stdcall(EAX racer; 2 stack),low,p263_phys,called from 0x1803C0 (not decompiled)
0x0017FB10,FxSub17FB10,function,stdcall(2 stack),low,p263_phys,called from 0x1803C0 (not decompiled)
0x0017FFF0,FxSub17FFF0,function,stdcall(2 stack),low,p263_phys,called from 0x1803C0 (not decompiled)
0x001820D0,FxSpawnSteam,function,stdcall(EAX kind; 10 stack; ret 0x28),low,p263_phys,steam puff spawner called by DoVehicleSteam (not decompiled)
0x007547DC,g_fxPtsOffA,data,float,low,p263_phys,tunable .data float used by 0x180650
0x0041A548,g_fxPtsScaleB,data,float,low,p263_phys,tunable used by 0x180650
0x0041A54C,g_fxPtsScaleC,data,float,low,p263_phys,tunable used by 0x180650
0x0041A550,g_fxPtsScaleD,data,float,low,p263_phys,tunable used by 0x180650
0x0041A554,g_fxPtsOffB,data,float,low,p263_phys,tunable used by 0x180650
0x0041A558,g_fxPtsScaleA,data,float,low,p263_phys,tunable used by 0x180650
0x007547D8,g_fx7547D8,data,float,low,p263_phys,address passed to FxSpawnSteam
0x0040B050,g_partProbeT,data,CVec4[7],low,p263_phys,probe fractions for Func_130B40 (stride 0x10 to 0x40B0B0)
0x004A38F0,g_partProbeTZero,data,CVec4,low,p263_phys,probe fraction (zero) for Func_130B40

Pack corrections
- 0x180650: pack called it "FxPoints180650" with no args typing; src/header already had it as stand-in; the stand-in in the driver must be removed once the real body exists (duplicate symbol, tryfn LNK2005).
- Pack listed 0x1803C0 callee 0x180EE0/0x17FB10/0x17FFF0 as "no decl, no stand-in"; the car type (+0x13F4 racer, +0x1580 slot) and FxWheelEffect 4th arg (matrix pointer) had to be derived from the disassembly.
- tools/tryfn.py prints each function's diff block BEFORE its status line, and the blocks are in a different order than the status lines; finding a function's diff needed a manual scan.
- tools/variants.py: a `#pragma` placed after `// FUNCTION:` lives in the replaced region; variant blocks must repeat it. Concurrent runs can delete another agent's _variant_*.cpp (FileNotFoundError).
- An `// FUNCTION: 0x.. Name::Method` annotation with a ps2 name that is not the mangled symbol gives "symbol not found" in tryfn; use the mangled form (?DoVehicleSteam@SFxCrashCarEx@@).
