p405_phys report

va        | size  | status       | attempts | note
0x0012FEE0| 0x81d | NONMATCHING  | 8        | CPartEffects::Func_12FEE0 (SCarPartFx reset). Written in full in src/physics/physics_002.cpp; all stores/loops/constants agree in order. First loop (random wobble), identity/input copy loop and most of the structure line up; remaining diff = register homes (game: damage=EBX, def=ESI reloaded from [ebp+8] after loop 1, zeros in ECX/EDI per region; ours: def=EDI, damage EDX/ESI, one zero in EBX).
0x001318F0| 0xc4  | not-compiling by default (code written, guarded by -DPARTFX_BIND_1318F0) | 6 | SCarPartFx::Func_1318F0(def, damage) returns true. With it compiled, PartProbeExtents 0x131780 (MATCH alone) regresses: `out` goes to the stack instead of EBX. Also 0x128680 (NONMATCHING, out on stack) blocks it. Body otherwise agrees except zero register (game eax, ours ebx).

TU physics_002: 13/48 matched after (13 before); no regression with the guard. Driver gets CallReset (always) and CallBind (guarded).

New matching rules
- Model layout (decoded from 12FEE0): SCarPartModel +0x70 = CMatrix inputs[8] (to +0x270, copied to damage partInput[i]); +0x270 = CMatrix pairRest[12] (to +0x570, copied to damage partPairB[2*part+j]); the existing anchors[7] are a view of the inputs (anchors[i].a = inputs[i].row[2]). Added pairRest[12] and inputs() to cardamage.h.
- 12FEE0 also copies model dwords [0..11] (model+0x00..0x30) to damage+0x4A0.. (overlaps wheelState/partState, which are zeroed afterwards). m_a90[12] is NOT copied to damage+0xF30 (esc42 comment wrong); pairData/pairFlag at +0xF00 are zeroed as floats.
- `(a+1.0f)*0.5f*0.1f` in one expression folds the constants (0.05); the game keeps fadd 1.0 / fmul 0.5 / fmul 0.1: use a named local for the first product.
- A loop `for (j<2)` nested in a part loop is unrolled with an int counter and rolled with a `char` counter (as the game).
- Params whose callee-pop stack layout the game keeps need CONV_STACK in src for both params (damage was taken in EDX otherwise).
- Adding a real caller (0x1318F0) of PartProbeExtents changes its convention vs the driver-only caller; two stack-passed hidden-return slots (CMatrix locals) in the caller did not explain it (static slots gave the same).
- 12FEE0 rng step is the one-expression form `s*0x10000 + (s>>16) + step` (b loaded first), x87 (float)(unsigned) * g_breakerRandScale.

Split corrections: none.

Merge items (header owners)
- include/physics/cardamage.h (esc42, edited as instructed): replaced pad250[0x320] by pad250[0x20] + CMatrix pairRest[12] (+0x270), checked offset; added SCarPartModel::inputs(); added SCarPartFx::Func_1318F0 declaration. Fix esc42 comments: m_a90 is not copied to damage+0xF30; damage +0x4A0 gets model dwords 0..11.
- src/vehicle/vehiclemodel.cpp:1096 declares 0x1318F0 as `void __stdcall Func_1318F0Part(void *fx, const CMatrix *m, const CMatrix *parts)` (3 args); the real signature is SCarPartFx::Func_1318F0(SCarDefinition *def, SCarDamage *damage), this=EAX, ret 8, returns bool(true). Its stand-in harness/vehicle/vehiclemodel.p349.cpp:53 likewise.
- harness/traffic/C_vt_003B1188.standins.cpp:97 and harness/vehicle/vehiclemodel.drv.cpp:96 define CPartEffects::Func_12FEE0 stand-ins; they conflict if any of those harnesses ever include src/physics/physics_002.cpp (none do now).
- physics_002.drv.cpp now defines `CVec4 g_vecOrigin` (0x4A1F70) (g_vecX/Y/Z were already there).

Proposed symbols.csv rows (only if absent)
0x0012FEE0,CPartEffects::Func_12FEE0,function,thiscall-eax-ret8,medium,p405_phys,SCarPartFx reset: random wobble per part, identity pose matrices, model rest matrices copied into damage block, timers/flags cleared
0x001318F0,SCarPartFx::Func_1318F0,function,thiscall-eax-ret8,medium,p405_phys,bind effects object to car definition: probe extents + anchor rows then Reset; returns true

Context pack gaps
- Pack did not list that PartProbeExtents (matched callee) is sensitive to a real caller being added; ctxpack could flag "callee has only a driver caller" for matched callees.
- tryfn prints headers after each function's diff body (confusing); the 1318F0/12FEE0 bodies had to be located by line number.
- variants.py crashes (FileNotFoundError on os.remove) when run with several variants; run one block per file.
