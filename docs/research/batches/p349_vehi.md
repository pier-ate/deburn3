p349_vehi report (4 assigned; 0 MATCH, 3 NONMATCHING drafts written and compiling, 1 not attempted)

va | size | status | attempts | note
0x0018D0E0 | 0x681 | NONMATCHING | 5 | state machine (switch on +0x1978: cases 1/24, 2, 3, 23, default = Slot7). Prologue (and esp,-16 / sub 0x34), jump table, case 1/2/3 bodies agree up to the CLock::TryAcquire set-up (p289 stand-in puts the lock in ESI, game uses ECX/EDX). Needs a dead CVec4 local for the realigned frame, #pragma inline_depth(0) for the out-of-line GetAltValue plus `.v` row copies. Conventions of 0x1318F0 / 0x192EA0 unverified.
0x0010C5F0 | 0x717 | NONMATCHING | 6 | everything matches except the induction anchors of the two zeroing loops (game pointers sit 4 bytes into each element: lea eax,[ecx+0x114] / [ecx+0x27C], first store [eax-4]); tried for/index, unsigned, pointer-for, do-while, swapped first stores. Permuter candidate.
0x00105340 | 0x756 | NONMATCHING | 6 | structure, branch order, constants, callees and register set (ebx/esi/edi) agree; the game loads hoisted 0.0/1.0 into XMM3/XMM2 after the countdown block, ours at function entry, shifting later XMM numbers/layout. Tried != -1 vs <= 0 countdown, switch on mode, progress-view arm, forceinline countdown helper, leaf TimeSinceMarkA stand-in. Permuter candidate.
0x0010DD20 | 0x7DF | not-attempted | 0 | out of call budget. Notes: aligned frame (and esp,-16, sub 0xC8), switch jump table at 0x10E500 (4 entries), callees 0x10C570/0x10C590 are tiny undecompiled bool helpers, stand-ins for Func_125380/125490/125100 exist in harness/vehicle/crashprops.p187.cpp; the harness drv stand-in CSlotCar::Func_10DD20 must be removed when the real body lands (10DCA0 MATCHes against it).

Regression check (tools/tryfn.py whole-TU counts): vehiclemodel 19/34, crashprops 10/15, vehicle_001 7/18 (104D30 still MATCH with the real 0x105340 replacing its stand-in). progress.py not run; please run it for vehiclemodel crashprops vehicle_001 at integration.

Files touched
- src/vehicle/crashprops.cpp (RegisterFloatInl + Func_10C5F0; includes <stdio.h>, core/valuedb.h)
- src/vehicle/vehicle_001.cpp (CAiRacer/CAiCar/CAiProgress views, Countdown105340, CPlayerCar::Func_105340; includes score/boostbar.h, audio/trackaudio.h)
- src/vehicle/vehiclemodel.cpp (CBgvData/CBgvModelView, CSessionSlotMap/CSessionHandle, Func_18D0E0; CSlotState16 + g_slotStateA/B/C declarations moved up; includes assets/idlist.h, vehicle/vehiclemodelset.h, game/locks.h)
- include/vehicle/crashprops.h (added CCrashSlotRec, SCrashTableInit, Func_10C5F0, g_cadCfgPath)
- harness: vehicle/crashprops.drv.cpp, NEW vehicle/crashprops.sprintf.nogl.cpp, vehicle/vehicle_001.standins.cpp (removed 0x105340 stand-in), NEW vehicle/vehicle_001.p349.cpp, vehicle/vehiclemodel.drv.cpp (removed 0x18D0E0 stand-in, kept PIN_METHOD), NEW vehicle/vehiclemodel.p349.cpp

New matching rules
- Fully inlined CValueRegistry::RegisterFloat (ValueDBMakeKey call + FindFreeSlot cmov ring search + unused sprintf("GtCommVa%04d") + entry set-up + Apply/IsFileEnabled/Notify vcalls): copy the body into a static __forceinline helper; flags 2, min 0, max 1 (0x10C5F0).
- `and esp,-16` prologue with no CVec4 temporaries in the body: a dead CVec4 local plus `.v = .v` row copies reproduces it; CONV_ALIGN_NEED (a double) does not give the 16-byte realign.
- CMatrix/CVec4 operator= becomes an out-of-line call under #pragma inline_depth(0); copy rows with `.v` when the function also needs an out-of-line header inline.
- `case 1: case 24:` sharing one label shows as a byte-index table whose last entry repeats index 0; states fall through 1 -> 2 -> 3 -> 23, default is the `return Slot7()` tail.
- Hoisted-constant placement (0x105340) is the same unsolved class as "hoist order".

Split corrections: none. Real extents: 0x18D0E0 ends 0x18D761 (0x681); 0x10DD20 ends 0x10E4FF (0x7DF).

Merge items
- score headers: declare CB3Score::Prepare (0x192EA0, slot=EAX, this=EDI) and CB3FinishedScore::Prepare(short) (0x192D70, this=EAX, ret 4); vehiclemodel.cpp uses local one-method structs with the same class names.
- physics headers: declare the 0x1318F0 part-effects function (fx=EAX, two stack args, ret 8); vehiclemodel.cpp uses placeholder Func_1318F0Part, which ltcgfull will report unresolved until fixed.
- core/valuedb.h: an inline RegisterFloat would replace the per-TU helper copies (crashprops, camera RegisterVector, aituning/rumble/vehicleaudio RegisterInt).
- 0x003EBDC8 g_cadCfgPath (const char *, init 0x3AC8B4) lies inside the g_netStampLead array; datadefs.py will see it separately.

Proposed config/symbols.csv rows
0x0010C5F0,InitCrashTable,function,stdcall,low,p349_vehi,CB3World::Prepare caller 0x1AA33C; clears 6 slot records + 64 flow marks and registers 7 CAD Properties floats; seeds generator; returns true
0x00105340,CPlayerCar::Func_105340,function,thiscall,low,p349_vehi,AI car steering/pedals with drift lock (+0x157C reverse countdown +0x1578 standstill detector)
0x0018D0E0,C_vt_003B11C8::Func_18D0E0,function,thiscall,low,p349_vehi,.bgv model loader state machine (+0x1978 states 1/24 2 3 23)
0x003EBDC8,g_cadCfgPath,data,,low,p349_vehi,const char * init 0x3AC8B4 cad.cfg path
0x00735520,g_vehicleModelSet.m_loaded,data,,medium,p349_vehi,g_735520 is CVehicleModelSet::m_loaded (+0x560); 0x73552C is m_altData (+0x56C)
0x0041A4AC,g_41A4AC,data,,low,p349_vehi,float 0.5 neighbour of g_flowTune 0x41A4B0
0x005A39EC,g_5A39EC,data,,low,p349_vehi,float 0.0 (g_5A39D8+0x14) used by 0x105340
0x005A3A10,g_5A3A10,data,,low,p349_vehi,float 0.0 (g_5A39D8+0x38) used by 0x105340

Context pack corrections / gaps
- 0x174960 is labelled KeyAcquire with decl cameratuning.h:163, whose comment says 0x1633F0: address/name mapping muddled.
- CB3Score::Prepare / CB3FinishedScore::Prepare listed with no decl and no stand-in; 0x1318F0 listed as "?" though it is a physics_002 member.
- Tiny same-TU callees 0x10C570 / 0x10C590 are "not yet decompiled" bool helpers worth doing first for 0x10DD20.
- Pack shows only ~40 disassembly lines; full listing and jump-table decode (xbedata --as byte/dword) had to be fetched separately.
- build/decomp/<tu>.c pseudo-C was the quickest route to control flow; the pack could point to it.
