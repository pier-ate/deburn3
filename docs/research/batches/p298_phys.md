Report p298_phys

va | size | status | attempts | note
0x001839E0 | 0x1c2 (batch said 0x1e4; disassembly ends 0x183ba2) | not-attempted | 0 | needs six undeclared callees with custom conventions (0x183BD0, 0x185360, 0x186030, 0x1868A0, 0x186E70 = EBX/ECX args; 0x14DDF0 this=EAX xmm0) plus 8-way jump table; no stand-ins exist; out of tool budget
0x0012C670 | 0x1ea | NONMATCHING | 5 (+3 variants, all identical 92 diff lines) | CPartDyn::Func_12C670(float a) this=EAX ret 4; instruction stream and branch layout match, only register homes differ (game: part table EDX, counter ECX, pose ESI; ours ECX/EDX/ECX-EDI), so SIB order and pose+bump addss operand order differ
0x0012B390 | 0xb18 (batch said 0x1ff) | not-attempted | 0 | too large for the remaining budget; see split correction
0x00128A20 | 0x202 | NONMATCHING | 8 | CPartFx::NearestParts(CVec4 *pos, char *a, char *b, float *t) this=EDI ret 0x10; whole instruction stream and loop shape match; only stack slot homes of the locals differ (LengthSq temp [esp+0xc], d1/d2 0x10/0x14, best index 0x28 in the game)

Matched 0 / attempted 2 / assigned 4. src/physics/physics_002.cpp harness MATCH count unchanged at 13/32 (progress.py physics_002).

New matching rules
- Loop skip written `for (i = 0; i < 7; i++) { if (i == 6) continue; ... }` (not `i != 6`) keeps a loop-invariant `*pos` reloaded each iteration like the game (0x128A20); `i != 6` hoisted it into a stack copy.
- Inline-length normalise that also keeps the length (game 0x128A20) = Normalise's body written with intrinsics, plus `_mm_store_ss(&len, sqrtVec)`; uses the module's own kVec4One copy (0x386194). Dot/LengthSq/Length are all expanded when inline_depth is NOT lowered; PartMatrix stays a call.
- `CVec4 d = Vec4Sub(PartMatrix(i).row[3], *pos)` gives the game's `add eax,0x30` temp-row form.
- Unsolved: local float/int slot homes in 0x128A20 (frame size 0xa8 matches, slots permute) and register homes for counters in 0x12C670.

Split corrections
- 0x0012B390: function starts list cuts it at 0x12B590 (config/function_starts_vtable_agent.csv line 2541, 0x0012b590 is a false start inside the function); real extent 0x12B390-0x12BEA8 (0xb18 bytes).
- 0x001839E0: ends at 0x183BA2 (0x1c2 bytes), the jump table (0x183BA4, 8 dwords) follows.

Merge items for header owners
- include/physics/partfx.h: added CPartFx::NearestParts(CVec4 *pos, char *nearA, char *nearB, float *t) (0x128A20) and CPartDyn::Func_12C670(float a) (0x12C670). Declaration uses CVec4 * non-const; definition has `CVec4 *volatile pos` (no mangling change).
- SPartSrc (partfx.h:109) is the +0x40 table of SPartOwner; 0x12C670 uses it with fields +0x0C/+0x0D (signed slot counts) and +0xE84/+0xE94 (floats); only char casts were used, no struct changes. MERGE ITEM: add those fields to a real struct view.

symbols.csv rows
0x00128A20,CPartFx::NearestParts,function,member this=EDI ret 0x10,medium,p298_phys,two parts nearest pos and projection t
0x0012C670,CPartDyn::Func_12C670,function,member this=EAX ret 4,medium,p298_phys,per-slot pose wear bump from impact strength a

Context pack gaps
- ctxpack batch sizes disagree with the real extents (0x1839E0 and 0x12B390 sizes in the task list); the pack does print the extents, good.
- Pack gave no struct for the +0x40 table of the owner (SPartSrc has only +0x168C fields); I read the offsets from the asm.
- tools/variants.py: block text runs up to the next `// FUNCTION:`, so a static helper following the function (UnitSign) must be copied into each block; it also races with other agents' cleanup (FileNotFoundError on os.remove of its _variant_ file).
- orig/default.xbe vanished for ~2 minutes mid-run (another process), all harness runs failed meanwhile.
