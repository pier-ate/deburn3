p103_phys report
va | size | status | attempts | note
0x0012C530 | 0xc0 | NONMATCHING | 6 | CPartDyn::Func_12C530(float t) (this=EAX, ret 4): rand step + wear threshold; only block layout differs (game puts the 0.25 else block after the final ret, ours inline with a jmp over it)
0x0017F290 | 0xc2 | MATCH | 3 | CCoronaFx::EndUpdate (CB3EffectsManager::EndUpdate); statements split (a = t*21.0526f; a = a*0.0174533f) to get the constant in a register
0x001318F0 | 0xc4 | not-attempted | 0 | init of the part-effects object; needs stand-ins for 0x131780 (this=EDI, EBX/ESI pointer params, realign16) and 0x128680 (this=EAX, part=ECX, CMatrix return slot in EBX, realign16) plus 0x12FEE0 in the physics_002 harness; out of batch budget
0x0012F8E0 | 0xc9 | NONMATCHING | 6 | CPartDyn::Func_12F8E0(int type) (type=EAX, this=ECX); game uses one stack slot [esp+0xc] for abs/sign temps, ours two (+8/+0xc)
0x0017E600 | 0xd6 | NONMATCHING | 8 | CRandom::PointInRange(const SFxRandRange*) (this=ECX, slot=EAX, range on stack, ret 4); only the range pointer load differs (EDX before movaps vs ECX after the broadcast)
0x001879E0 | 0xd9 | NONMATCHING | 6 | FxGlowStreaks (pinned __fastcall, index=EDX); only stack slots differ (TransformPoint temp at esp+0x20 / world copy at esp+0x30 swapped)

TU results: physics_002 9/20 (unchanged, 2 new NONMATCHING), corona 10/15 (was 9). random.drv (0x48760) and trafficmodels still as before.

New matching rules
- A value read through a stack-arg pointer that the game loads LAST (after other work) but LTCG hoists: a volatile param keeps it on the stack but doubles the loads; CONV_STACK on a member returning a struct moves the hidden return slot to the stack too (0x17E600).
- Float constant used by two expressions: write each as separate statements (a = t*K1; a = a*C) to get C in a register instead of a memory operand (0x17F290).
- Defaults vs else arm: `float lo = 0.1f; if (c) {lo=..} else hi=..` reproduces the early hoisted load of lo (0x12C530) but not the cold-placed else block.
- Three CRandom::Int() steps then (float)(unsigned) conversions in reverse order (x = third) reproduce 0x17E600's schedule: take all ints first, then convert.

Split corrections: none.

Merge items (header owners)
- include/core/random.h: ADDED `#include "core/vec4.h"`, forward `struct SFxRandRange;` and `CVec4 PointInRange(const SFxRandRange *volatile range);` to CRandom (0x17E600).
- include/physics/partfx.h: ADDED CPartDyn::Func_12C530(float), CPartDyn::Func_12F8E0(int).
- include/physics/corona.h: ADDED CCoronaFx::EndUpdate(), SFxRandRange, SFxGlowPoint/SFxGlowDef/SFxMatCar, FxGlowStreaks().
- src/physics/physics_002.cpp defines extern globals g_partWearHi (0x5A8284) and g_partWearLo (0x5A82A4) (driver defines them); src needs real definitions in the final link (.data floats, runtime-initialised).

symbols.csv rows (not already present)
0x0012C530,CPartDyn::Func_12C530,func,member(this=EAX; ret 4),medium,p103_phys,rand step then part wear level/flags thresholds
0x0012F8E0,CPartDyn::Func_12F8E0,func,member(type=EAX this=ECX),medium,p103_phys,clears dir block when pose/model offset sign differs
0x0017E600,CRandom::PointInRange,func,member(this=ECX slot=EAX; ret 4),high,p103_phys,base + scale * 3 rand values in [0 1)
0x0017F290,CCoronaFx::EndUpdate,func,member(this=ESI),high,p103_phys,CB3EffectsManager::EndUpdate: frame time wobble + skid/scrape update
0x001879E0,FxGlowStreaks,func,fastcall(index=EDX; ret 0x14),medium,p103_phys,glow streak per point of one slot
0x005A8284,g_partWearHi,data,float,low,p103_phys,.data wear threshold (0x12C530)
0x005A82A4,g_partWearLo,data,float,low,p103_phys,.data wear threshold (0x12C530)

Context pack issues
- 0x5A99F4 shown as "?" .data: it is the TU's header copy of kRandScale (H1) (used by 0x17E600/0x17E6E0).
- Pack's tryfn diff prints the function header line AFTER its block (easy to misread).
- For 0x1318F0 the pack lists callee 0x128680 with ebx as a plain register param; it is the CMatrix return slot (mov eax,ebx; rep movsd into ebx).
