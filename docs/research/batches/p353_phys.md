p353_phys report
================
va | size | status | attempts | note
0x00181130 | 0x4df | NONMATCHING | 4 | FxDoVehicleGlass (CB3EffectsManager::DoVehicleGlass), src/physics/corona.cpp. Shape, constants, MinF, TransformPoint/Direction, both call set-ups match; frame 0x124 vs 0x114, hoisted light*1.75 temporaries land with a 0x20 hole, car/def swapped EAX/ECX at entry, 1.75 in XMM3 not XMM1.
0x001834e0 | 0x4f3 | NONMATCHING | 4 | FxBurst1834E0, corona.cpp. Convention (end=EAX, ret 0x20) reproduced only with `end` declared LAST (first/second puts it on the stack); pos/end ESI/EDI swapped, rng ptr EDI vs ESI, range constants hoisted to XMM4/6/7 by us, bigger frame in game (0x144).
0x00128180 | 0x4f9 | NONMATCHING | 2 | BuildHull128180, src/physics/physics_002.cpp. Entry, 12-vector copy loop, Func_1280C0 call set-up match; diverges at the second triangle group: the game keeps a real `add eax,base` (dead in most groups) that ours deletes, and byte-constant register is 0xa in the game vs 2 in ours.
0x0012ad60 | 0x51d | NONMATCHING | 4 | CPartEffects::PlayEffect, physics_002.cpp. Body matches in shape through slot copies/constants; this arrives ECX->EDI in ours vs EBX direct in game; frame 0x28 vs 0x88.
Matched 0 / attempted 4 / assigned 4. progress.py corona 12/37 (was 12), physics_002 13/43 (was 13): no regressions.

New matching rules / observations
- A `CVec4 *`-style EAX param that is declared BEFORE stack params (pinned with CONV_STACK) is treated as stack by LTCG; declaring the register param LAST in the declaration (stack params keep their order) gave EAX direct (FxBurst1834E0 end). Opposite of the usual "first param gets EAX".
- Passing `light * 1.75f` temporaries by `const CVec4 &` to a stand-in hoists them out of the loop at the top of the frame (matches game's top-of-frame scaled vectors) but leaves a 0x20 hole; named locals put them at the bottom.
- `unsigned a = rng.a; a - a/4*4` gives the shr/neg/lea form (signed gives cdq/and); the game's idx = rng%4 is the unsigned one.
- CarDamage()/CarDef() header inlines are NOT inlined under `#pragma inline_depth(0)`; write the field reads out (0xCC4 / 0xCC0) inside such a region.
- The game's triangle index writes (0x128180) keep a dead pointer advance `add eax,base`; plain `t += base` after the stores is deleted by our compiler (unsolved).

Split corrections: none.

Merge items (headers; ADD only)
- include/physics/corona.h: added FxGlassSpray183140 (0x183140, kind=ECX, tbl=EAX, 7 stack dwords incl. 2 const CVec4 & refs, ret 0x1C) and FxBurst1834E0 (0x1834E0).
- include/physics/partfx.h: added BuildHull128180 (0x128180, hull=EAX, src=EDX, caller-pop).
- harness: harness/physics/corona.drv.cpp (removed the FxDoVehicleGlass stand-in since the real body is now in src; added stand-ins FxGlassSpray183140 and CShapeParticlePool::AddParticle (0x3C0D0), g_s4, CallBurst1834E0 and an FxDoVehicleGlass call in HarnessEntry); harness/physics/physics_002.drv.cpp (CallPlay for PlayEffect, BuildHull128180 call in CallBox).
- NOTE: CShapeParticlePool::AddParticle stand-in in corona.drv.cpp may collide if another corona harness file or a render_013 include supplies one.
- gamemodes_003 harness has its own PlayEffect stand-in; src now defines the real PlayEffect in physics_002.cpp (separate link units, ltcgfull gets the real one).

Proposed symbols.csv rows
0x00183140,FxGlassSpray183140,function,custom(ecx=kind;eax=tbl;stack 7;ret 0x1c),low,p353_phys,second glass spray called from DoVehicleGlass and 0x1834E0 (not yet decompiled)
0x00181130,FxDoVehicleGlass,function,stdcall,medium,p353_phys,CB3EffectsManager::DoVehicleGlass
0x001834e0,FxBurst1834E0,function,custom(eax=end;stack 8;ret 0x20),medium,p353_phys,steam+glass+shape-particle burst along a segment
0x00128180,BuildHull128180,function,custom(eax=hull;edx=src),medium,p353_phys,12-point icosahedron-style hull: 20 triangles, planes, edges
0x0012ad60,CPartEffects::PlayEffect,function,custom(this=ebx;eax=car;ret 0x10),medium,p353_phys,closes the two end flaps with a clamped push

Context pack gaps
- 0x183140 had no declaration/stand-in and its 9 argument roles (kind=ECX, tbl=EAX) had to be derived from call sites.
- ctxpack gave no mangled symbol for tryfn: FUNCTION lines for new free/__stdcall functions need the full mangled name (PAU for struct class names, e.g. ?PlayEffect@...PAUCCarEntity...), tryfn says "symbol not found" for bare names.
- 0x128180's caller 0x131770 uses the global 0x478A48 (g_partVerts) as `this` (EAX) and the box result as EDX; the pack named it g_random478A38+0x10.
- Pack listed 0x1834e0 callee 0x17e600 as having a stand-in in render_013.drv (irrelevant) and did not list CShapeParticlePool::AddParticle's stand-in need (none existed).
