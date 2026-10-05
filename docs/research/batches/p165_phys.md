Batch p165_phys report

va | size | status | attempts | note
0x0017E6E0 | 0x103 | MATCH | 1 | CRandom::Vec4InRange (4 Int steps, w from the first, x from the last); kRandScale is this TU's copy at 0x5A99F4
0x00128C30 | 0x106 | NONMATCHING | 6 | CPartFxEnd::PartAnchor(bool wide, unsigned char fromModel); convention matches (this=EDX, fromModel=EAX needs unsigned char, ret 8, w=z copy quirk). Differs: game keeps model in EDI/other in ESI and reloads this->m_model after the branches; we put other in EDI and reuse EDX
0x00184AD0 | 0x10A | NONMATCHING | 8 | FxImpact(kind=EDI, car=EAX, 3 stack args): flow+convention match; game returns both VelocityAt results via one temp slot that is also vel2 (frame 0x48) while we keep 3 slots (0x58); also mov eax,table / lea ecx order
0x00186D50 | 0x112 | NONMATCHING | 7 | FxCrashSparks: only the order of two movaps loads (vel vs def->pos) differs
0x00187AC0 | 0x112 | NONMATCHING | 5 | FxGlowStreaksSided: only differs by game hoisting xorps xmm3 (0.0 of z test) out of the loop with jmp over loop-head padding

Matched 1 / attempted 5 / assigned 5. corona 11/19 (was 10), physics_002 9/21 (unchanged).

New matching rules
- A byte param (bool) that must arrive in EAX while a second byte param stays on the stack: declare it `unsigned char` (bool and int-with-cast went to the stack) (0x128C30).
- Register params in a free __stdcall sink: put `g_s2 = (int)eaxParam << (int)ecxParam;` as the FIRST statement to get EAX/ECX; a shift count used later loaded ECX from the stack (0x184AD0's 0x188600 stand-in).
- `CVec4 v = f()` direct-init drops the movaps self-copy that `CVec4 v; v = f();` keeps; the game's copies are assignments.
- Splitting `(t-2.5f)*0.4f*0.9f` into two statements keeps two mulss (constants not folded) (0x186D50).

Split corrections: none.

Merge items (header owners)
- include/core/random.h: added CRandom::Vec4InRange(const SFxRandRange *volatile) declaration.
- include/physics/partfx.h: added SPartFxEnt, SPartModelFx, SPartPoseFx, CPartFxEnd (view of CPartFx, MERGE: fold into CPartFx) with PartAnchor.
- include/physics/corona.h: added SFxImpRacer/Def/Dmg/Car, FxSub188600, FxImpact, SFxFlashDef/Dmg/Car, g_fxSparkKinds, g_fxSparkFlags, SpawnSparksAlongLine (same prototype as src/world/world_002.cpp), FxCrashSparks, FxGlowStreaksSided; includes core/vec2.h.
- Globals g_fxSparkKinds (0x41A514, int[3]={0x14,0x15,0x16}) and g_fxSparkFlags (0x7547CC, char[3]) are only defined in harness/physics/corona.drv.cpp; src needs them defined by the owning TU (next to g_sparkKinds 0x41A560 / g_sparkFlags 0x7547E0 in src/world/world_002.cpp).
- CCoronaFx +0x64578 (m_poolArg int) and +0x6457C are floats (time, frame dt) in 0x186D50; accessed via casts.

Proposed symbols.csv rows
0x0017E6E0,CRandom::Vec4InRange,func,thiscall,medium,p165_phys,"4-step random box point; this=ECX range on stack ret 4"
0x00128C30,CPartFxEnd::PartAnchor,func,custom,medium,p165_phys,"this=EDX fromModel=EAX(uchar) wide stack ret 8"
0x00184AD0,FxImpact,func,custom,medium,p165_phys,"car=EAX kind=EDI three stack ret 0xC"
0x00186D50,FxCrashSparks,func,custom,medium,p165_phys,"car=EAX fx uv stack ret 8"
0x00187AC0,FxGlowStreaksSided,func,fastcall,medium,p165_phys,"index=EDX ECX unused six stack ret 0x18"
0x00188600,FxSub188600,func,custom,low,p165_phys,"tbl=EAX vel2=ECX arg=ESI five stack ret 0x14 (not decompiled)"
0x0041A514,g_fxSparkKinds,data,,medium,p165_phys,"int[3] 0x14 0x15 0x16 spark kinds for 0x186D50"
0x007547CC,g_fxSparkFlags,data,,medium,p165_phys,"char[3] flags for 0x186D50 sparks"

Context pack gaps
- 0x187AC0: pack showed only part of the asm; the other callee/stack args (velBack at +0x14, a at +0x18) had to be read with xbedis.
- 0x184AD0's switch-table byte map (0x184BD4) was not decoded in the pack; needed xbedata.
- Pack gave no struct for CPlayerCar offsets +0x210/+0xCC0/+0xCC4/+0x13F4 chain beyond placeholders; 0x181A80's prototype already existed in src/world/world_002.cpp but the pack said "no decl".
- 0x5A99F4 is the kRandScale copy of this TU (pack said "?").
