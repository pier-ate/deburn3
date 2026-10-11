Batch p448_play (2 functions assigned, 2 attempted, 0 MATCH, 2 NONMATCHING, both real harness-visible source)

va | size | status | attempts | note
0x001A8640 | 0x5E7 | NONMATCHING | 6 | CTrafficDriver::UpdateTrailerPosition (this=EDI), src/traffic/traffic_003.cpp. Prologue, hitch-flag branch layout, vector maths, Normalise fallbacks, wheel roll wrap, racer loop all agree with the game. Remaining diff: the game keeps the matrix pointer in a stack slot ([esp+0x14], spilled at entry, so the first `at` is `add esi,0x20` from it and 4 bytes of frame sit below it) where ours keeps the matrix in ESI and addresses [esi+0x20]. Tried: matrix pointer local, assignment (movaps) copies for old/mid, if/else flag chain, old before tgt, separate at pointers per stretch. Permuter candidate.
0x00125E20 | 0x6FB | NONMATCHING | 1 | Func_125E20(CVehicle *car) (car=ESI), src/traffic/C_vt_003B1188.cpp (wheel friction forces of the crash step). First attempt only (budget): game car=ESI, frame 0x1e8; ours car=EBX, frame 0x1f8; stand-in Rotation 0x11900 got axis in ECX (game: EAX + pushed slot) and the first spin store/clamp is folded. Body follows the disassembly (every constant and field checked); logic is behaviour-faithful.

Real extents: both match the pack (0x1A8640 ends 0x1A8C26 ret, 0x125E20 ends 0x12651A ret).

Edits outside the two TUs (all small, needed to retire the MVP traps)
- include/traffic/trafficcar.h: ADDED `void UpdateTrailerPosition();` to CTrafficDriver.
- include/vehicle/vehiclesim.h: ADDED `void Func_125E20(CVehicle *car);`.
- src/world/trafficmodels.cpp (B3_MVP region): removed the Mvp_TrafficDriverPost_1A8640 declaration; the call is now ((CTrafficDriver *)list[i])->UpdateTrailerPosition().
- src/vehicle/playercarrumble.cpp (B3_MVP region): removed the Mvp_Func_125E20 declaration; the call is now Func_125E20(car). The MVP caller convention changes with it (the trap was __stdcall; the real one is ESI/caller-pop, chosen by LTCG).
- harness/traffic/traffic_003.axle.cpp: stand-ins CTrafficAxle::Advance (EAX) and Follow (ESI, stack target, ret 4) + core/conv.h include; harness/traffic/traffic_003.drv.cpp: HarnessEntryTrailer.
- harness/traffic/C_vt_003B1188.wheels.cpp (new): out-of-line Rotation/operator*/TransformPoint (vec4.cpp, app_001.cpp), real TorqueAt body, VelocityAt stand-in, g_frameTime and g_crashWheelLever definitions; drv.cpp: HarnessEntryWheels + prototype.
- No existing declaration changed. TU regression check: traffic_003 still 3 matches (Remove, ReleaseRoute, InitalisePosition) + the same 3 NONMATCHING; C_vt_003B1188 14/28 as before (the "symbol not found" rows are the pre-existing MVP-only drafts).

New rules / notes
- A bool flag the game fills by an if/else chain with the else-arms laid out first (`test; jne L1; mov [f],0; jmp end; L1: ...`) = `if (!(a)) f = false; else if (!b) f = false; else if (c) f = true; else f = false;` (the compact `f = false; if (a) {if (b) f = ..}` puts the store first). Matched the game's flag layout exactly (0x1A8640).
- `CVec4 old; old = x;` (assignment) gives the movaps copy the game uses; `CVec4 old = x;` gives four integer moves (confirmed again on old/mid in 0x1A8640).
- A matrix pointer local `CMatrix *m = &m_matrix;` (used in the removed-lead copy and the final negation) made `this` arrive in EDI directly as in the game (without it the prologue had push edi / mov edi,eax).
- CTrafficAxle copy `ax[1] = *(CTrafficAxle *)((char *)p + 0x30)` reproduces the game's member-wise copy (movaps x2, 3 dwords, word, 2 bytes); the driver byte is saved and restored around it.
- 0x1A8640 calls Advance on axle 1 twice (the second `mov eax,esi` is still edi+0x30) and then stores the dir to axle 0: source quirk of the original, kept.
- 0x125E20: front wheels (index < 2) use the body matrix turned by the steering angle (+0x1164, degrees) and constants 60/2.3/150000; rear wheels the plain body matrix and 12 and speed*0.025 clamped to [0.5,1] times 6/500000. The friction curve is an integral of sin over the slip angle; frac = min(1, |t1*len/(steep*roll*k5)|), ang = 0.4 - 0.8*frac.

Split corrections: none.

Merge items
- include/traffic/trafficcar.h (owner of traffic headers): the new UpdateTrailerPosition declaration; CTrafficDriver::m_10c is really the lead vehicle (CTrafficDriver *), typed int (cast used).
- include/vehicle/vehiclesim.h: new Func_125E20 declaration.
- 0x3EBF84 (g_crashWheelLever, float 0.1, .data) and 0x60EA1C g_frameTime are declared `extern` in src/traffic/C_vt_003B1188.cpp with address comments; if the MVP link does not alias 0x3EBF84, give it a real definition (0.1f) in a data TU.

Proposed config/symbols.csv rows
0x00125E20,Func_125E20,func,thiscall-esi,low,p448_play,crash step wheel friction forces (car=ESI; src/traffic/C_vt_003B1188.cpp)
0x003EBF84,g_crashWheelLever,data,,low,p448_play,float 0.1 lever above the ground for the wheel friction forces (0x125E20)

(0x1A8640 already in symbols.csv as CB3TrafficVehicle::UpdateTrailerPosition; the src name is CTrafficDriver::UpdateTrailerPosition.)

Context pack gaps
- The pack gave no mapping of the frame offsets to pre-push esp (the [esp+N] re-basing for 0x125E20 had to be done by hand); a "stack slot map" would help.
- No existing stand-ins for Rotation/operator*/TransformPoint/TorqueAt/VelocityAt were listed for the TU (they are in other TUs' files); the pack listed them only as "stand-in <other file>".
- The pack did not say that CCarEntity::ApplyImpulse is a header inline (expanded here), nor that MVP callers (trafficmodels.cpp:3442, playercarrumble.cpp:4105) held trap declarations to retire.
