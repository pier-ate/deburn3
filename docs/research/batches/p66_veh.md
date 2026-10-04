p66_veh report
va | size | status | attempts | note
0x0011ABB0 | 0x73 | MATCH | 3 | PointsClose(a=EAX,b=ECX); if(..) return true; return false; (not return expr -> mov eax,1); d.x*d.x+d.z*d.z order
0x00117730 | 0x77 | MATCH | 2 | CVehicle::ResetNetState; load g_netStampLead8 into a local right after Func_122500 call (orig loads it before the byte stores)
0x00135B40 | 0x77 | MATCH | 1 | CVehicleAudioAI::Load; ((CVehicleAudio*)this)->FindConfig(id); real valuedb via harness/audio/vehicleaudioai.valuedb.cpp (copy of vehicleaudio.valuedb.cpp)
0x0010E610 | 0x7b | NONMATCHING | 5 | SetPartTarget; flag byte [+0x1015] load hoisted above the 3 target stores (orig loads after); tried struct copy, int fields, locals
0x0011BBE0 | 0x7e | MATCH | 4 | PlayerContactCallback (cdecl item,car); #pragma inline_depth(0) for out-of-line Dot; `n.v = src.v` (not n = src); `if (-0.7f > y) return true; return AddContactTri()`; int type (signed jl/jg); AddContactTri stand-in: item=ECX via `g_s <<= (int)item`
0x0011F800 | 0x8b | NONMATCHING | 6 | CVehicle::ClipVelocity; game reloads vel for final subps, d/k temps in separate slots, both splats loaded before mulps; ours keeps vel in reg, slot reuse. Candidate for permuter.

New rules
- Return of a compound float compare as bool: `return a && b;` gave `mov eax,1/xor eax,eax`; `if (..) return true; return false;` gave `mov al,1/xor al,al` (0x11ABB0).
- A stand-in param that must arrive in ECX with the other in ESI: use it as shift count `g_s <<= (int)p;` (0x10A8E0 AddContactTri stand-in).
- CVec4 `n = src;` calls operator= (returns by value, extra stack temp); `n.v = src.v` gives the plain movaps pair (0x11BBE0).
- Comparison direction matters for jcc: orig `comiss xmm0(const),[mem]; ja` = `const > x`; write `if (-0.7f > y) return true;` rather than `y >= -0.7f`.

Split corrections: none.

Merge items (headers, additions only)
- include/vehicle/vehiclesim.h: added CVehicle::ResetNetState (0x117730), CVehicle::ClipVelocity (0x11F800), g_netStampLead8 / g_netClockFlag externs, PointsClose, PlayerContactCallback, Func_122500.
- include/vehicle/crashprops.h: added CPartVec3 (int x,y,z), CPartState, SetPartTarget (CVec3f name taken by audio/soundparams.h).
- src/audio/vehicleaudioai.cpp now includes <stdio.h>, cg1/cgsid.h. Harness: new harness/audio/vehicleaudioai.valuedb.cpp; driver lost its own g_valueDB / CValueRegistry::Find (real ones come from valuedb.cpp).
- harness/vehicle/crashprops.drv.cpp defines g_worldTime (escaped), g_target, g_vehicle.

symbols.csv rows
0x0011ABB0,PointsClose,function,custom(eax=a;ecx=b),medium,p66_veh,true if b is within 0.5 in y and 0.2 (squared) in xz of a
0x00117730,CVehicle::ResetNetState,function,custom(eax=this),medium,p66_veh,
0x0011BBE0,PlayerContactCallback,function,cdecl,medium,p66_veh,world-mesh callback of the player car (item car); calls AddContactTri
0x0011F800,CVehicle::ClipVelocity,function,custom(eax=this),medium,p66_veh,removes velocity along matrix row 2 scaled by +0x13D8
0x0010E610,SetPartTarget,function,custom(ecx=target;edx=car),medium,p66_veh,
0x003EBDC0,g_netStampLead8,data,,low,p66_veh,int init -1 (g_netStampLead+0x8)
0x004A1D8C,g_netClockFlag,data,,low,p66_veh,byte (g_netClock+0x8)

Pack gaps: 0x11BBE0 param1 is the CMeshItem (surface at +0x60), not unnamed; CollectSurfaceCallback sibling was the clue. Pack did not say that CVehicleAudioAI::Load calls CVehicleAudio::FindConfig through a cast, nor point to the vehicleaudio.valuedb.cpp stand-in recipe.
