Batch p420_mix report

va         | size  | status         | attempts | note
0x0001BFD0 | 0x1fb | MATCH          | 3        | Profile_1BFD0 (src/profile/profile_001.cpp). Needed g_numCarsUnlocked added to the driver's harness_escape array (otherwise its 0x43 store sinks to the end) and g_savedGoalMet aliased to g_goalDone in the driver (/alternatename) - the original has one object at 0x44D00B, two harness objects gave "addresses map inconsistently". TU 34/47 -> 35/47, no regression.
0x00164DB0 | 0x1dd | NONMATCHING    | 6        | CFlowRay::Reach (race_001.cpp). Convention (this=ESI, ret 8), loop, switch table agree; XMM allocation/scheduling differs (original loads the ray direction into XMM4 first and keeps d1 in XMM2). CVec4 copy-constructs of the entry position reproduce the integer-move temps; CONV_STACK on the args pushes this to the stack (removed).
0x001655A0 | 0x19b | NONMATCHING    | 5        | CFlowPartState::Func_1655A0 (race_001.cpp). Frame/prologue/switch table/166C90 call agree; ClampF operand slots, constant load order (XMM0 vs XMM1) and the Start stand-in (pos lands on the stack, so one extra push) differ.
0x0012B390 | 0xb18 | not-attempted  | 0        | too large for the remaining tool budget (extent 0xb18, harness window only covers 0x12b390-0x12b590).

Counts: 1 matched / 3 attempted / 4 assigned. race_001 TU still 18/39 matched (the two new functions are NONMATCHING and were not matched before); profile_001 35/47.

New matching rules / notes
- Two harness globals standing for one original object (g_savedGoalMet vs g_goalDone at 0x44D00B) must be aliased with #pragma comment(linker,"/alternatename:<mangled A>=<mangled B>") and one definition removed, otherwise a MATCH is reported as differs ("addresses map inconsistent") although the instructions agree.
- A global stored right after a loop in the original but sunk to the end by LTCG in the harness = missing from harness_escape (g_numCarsUnlocked).
- Reach: CONV_STACK(pa)/CONV_STACK(pb) on the stack args moved `this` to the stack (ret 0xC); leaving them off kept this=ESI and ret 8.
- Stand-in for 0x159D60 CCamRig::Start (this on the stack, mode=EAX, owner=ECX, pos=EDX, ret 0x18) is in harness/race/race_001.standins.cpp but pos still comes out on the stack (7 pushes vs 6); a plain float[4] struct for the caller's pos loses the and-esp frame.

Split corrections: none new. Func_12B390 (0x12B390): the start list cuts it at 0x12B590, real extent 0x12B390-0x12BEA8 (config/function_starts_vtable_agent.csv should drop the false start 0x12B590).

Merge items (header owners)
- include/race/flowrecord.h: added `void Func_1655A0(struct CCamRig *rig, struct CRigOwner *owner);` to CFlowPartState (this=EDI, ret 8).
- src/race/race_001.cpp now includes camera/C_vt_003A93D0.h and core/maths.h.
- harness/race/race_001.standins.cpp: removed the old CFlowRay::Reach stand-in (now real code in src), added CCamRig::Start stand-in and data defs g_flowSlots/g_flowSlotCount/g_flowReachSqA/B.
- harness/profile/profile_001.drv.cpp: defines g_44D15C, g_44D160, aliases g_savedGoalMet to g_goalDone.

Proposed config/symbols.csv rows
0x00164DB0,CFlowRay_Reach,function,custom(this=ESI;ret 8),medium,p420_mix,sums attractor-slot weights ahead of a ray (slots 0x734FC0, count byte 0x73554C)
0x001655A0,CFlowPartState_Func_1655A0,function,custom(this=EDI;ret 8),medium,p420_mix,restarts camera rig in the next of 4 shot modes (calls CCamRig::Start 0x159D60)
0x00734FC0,g_flowSlots,data,,low,p420_mix,20 x 0x10 attractor slots (same address as CVehicleModelSet::m_fx1; one of the two views is wrong)
0x0073554C,g_flowSlotCount,data,,low,p420_mix,byte count of g_flowSlots
0x005A9278,g_flowReachSqA,data,,low,p420_mix,runtime-initialised float (0 in file) used by CFlowRay::Reach
0x005A9288,g_flowReachSqB,data,,low,p420_mix,runtime-initialised float (0 in file) used by CFlowRay::Reach

Context pack gaps
- Pack listed 0x1655A0 size 0x1ac / 0x164DB0 0x1fc; real ends 0x16573b / 0x164f8d (noted in pack).
- Pack gave no hint that CCamRig::Start has `this` as the first stack argument (a CCamRig* in [ebp+8] of the caller) and no race_001 stand-in for it; found via the header comment.
- tryfn output for a function in a TU with many NONMATCHING targets dumps every diff; --only was ignored by harness.py (whole TU printed).
- 0x734FC0 is labelled g_vehicleModelSet but 0x164DB0 treats it as an array of 0x10-byte slots with a count byte at 0x73554C.
