# h1c: vehicle/playercarrumble, vehicle/surfaces, vehicle/vehiclemodel (2026-12-22)

Result: 4 MATCH, 2 improved, 2 tried without gain, 8 of the 16 not attempted (diff viewed at most).
playercarrumble 39 -> 43 of 56 at score 0, vehiclemodel 29/34 (same), surfaces 24/37 (same, not edited). 0 lost, 0 worse.
Checked with tools/tuscore.py --cmp against build/agent_h1c/{playercarrumble,surfaces,vehiclemodel}.base.json.
traffic/traffic_001, traffic/C_vt_003B1188, vehicle/vehicle_001 and vehicle/crashprops build after the header edits and
the matched total did not drop. Other TUs that include vtcar.h / vehiclesim.h were NOT rebuilt, and no whole-program
link was run. All results are harness matches only.

va | size | status (old -> new score) | attempts | note
0x122D00 | 756  | MATCH (96 -> 0)       | 45 | CSurfaceId setter; loop 2 a struct copy with src stepped last
0x123790 | 549  | MATCH (92 -> 0)       | 13 | no `tri` pointer local, each argument re-read from the list
0x1239C0 | 1540 | MATCH (171 -> 0)      | 25 | no tri / cl / p locals; memberwise CRow3 operator=; wheel record pointer for the topY sum
0x11BE50 | 1594 | MATCH (64 -> 0)       | 45 | 0x10DCA0 expanded inline; 0x123000 a member; StepsInHalves helper; x = x + dt; lit flag set per arm
0x11F890 | -    | NONMATCHING (89 -> 28) | 40 | matrix pointer re-read per use; ride position as one intrinsic expression. Left: `mov ecx,eax` + second xorps at 0x1440, hit.normal load above the matrix copy
0x18D790 | -    | NONMATCHING (57 -> 27) | 25 | `unsigned short idx` with its address passed, `mode` local. Left: registers before the KeyAcquire call (game mode=EDI, idx=EAX)
0x113890 | -    | NONMATCHING (40)      | 5  | helper-signature forms 40-59, no gain
0x11AEF0 | -    | NONMATCHING (189)     | 3  | SetType(0) / CSurfaceId surf 189; without CONV_EXPOSE 256
0x18C510 | -    | not-attempted (15)    | 0  | notes read, diff viewed; heavily tried before (esc288, f38h, f42a)
0x111750, 0x109EA0, 0x110420, 0x114910 | not-attempted | diff viewed only (37, 139, 73, 97)
0x110AF0, 0x18E3E0, 0x18CBC0 | not-attempted | 182, 153, 181

## Files changed (exact list for landing)
include/vehicle/vtcar.h                              (CSurfaceId added)
include/vehicle/vehiclesim.h                         (CVehicle::CrashStep declared)
src/vehicle/playercarrumble.cpp
src/vehicle/vehiclemodel.cpp
harness/vehicle/playercarrumble.drv.cpp              (0x123000 pin is a member pointer)
harness/vehicle/playercarrumble.modes.nogl.cpp       (NEW: storage for g_teamRules2, g_crashRules2P, g_envSlotValue)

## New rules
1. Surface-id setter `word &= 0xFF00; word |= type` (CSurfaceId) leaves `lea eax,[..]; mov byte ptr [eax],imm` after
   folding, and `and byte ptr [m],0` for type 0 (0x122D00). Bit-field, byte member, reference setter, memcpy and
   constructor forms all fold the address. Its getter `word & 0xFF` gives `xor edx,edx; mov dl,[m]; and edx,0xff` (0x123790).
2. No named pointer into an array across calls: `car->list->tris[i].row[k]` per argument. The pointer lets c2 share
   loads across the call and moves every register home (0x123790 92 -> 0; 0x1239C0 171 -> 76; 0x11F890's matrix pointer 89 -> 44).
3. Memberwise operator= on a 3-float struct: folded .x load plus a `lea` for .y/.z; a plain struct copy forms the address first (0x1239C0 76 -> 6).
4. A sum of two memory operands reads in source order only through one record pointer (0x1239C0 6 -> 0).
5. `x = x + dt` instead of `x += dt` moves the add/store below the next member's load and test (0x11BE50 64 -> 52).
6. Game `jbe skip; jmp set` = the statement written in both arms of an if / else if (0x11BE50).
7. Game `mov byte [half],1; jmp body; L: mov al,[half]; test al,al` = an inline bool helper with a `bool &` parameter,
   `return half = true;` in one arm and `return half;` at the end (0x11BE50 18 -> 0).
8. `xor edx,edx` before a thiscall-shaped call = our declaration is __fastcall with a dummy EDX: declare a member (0x11BE50).
9. `xor eax,eax; mov ax,[m]` with a dword store to a slot = a real `unsigned short` local whose address is passed. An
   `unsigned` local with a cast pointer gives movzx (0x18D790 57 -> 27; the matched KeyAcquire 0x174960 has the same shape).
10. Undefined harness globals resolve to one address, so a function can agree on every instruction and still fail on
   an inconsistent address map: give each one storage in a .nogl.cpp (0x11BE50, score 4 -> MATCH).

## Merge items
- src/traffic/traffic_001.cpp lines 15 and 189, harness/traffic/traffic_001.tow.cpp lines 33-38: call
  `((CVehicle *)car)->CrashStep(dt)` instead of Mvp_CrashParts_123000(car, 0, dt); this should also remove the extra
  `xor edx,edx` in PoolCarUpdate 0x120F30 (not tested). Then delete the forwarder of that name in
  playercarrumble.cpp. Until then the forwarder is an extra function the game does not have.
- 0x109EA0 (f43g's item, NOT landed): 0.09 / 1440000 are .data floats filled by a static initialiser in the game;
  g_contactSlideImpulse / g_contactRestSpin are still `static const float`. f43g: no score lever.
- Whole-program link: 0x123000's symbol changed to CVehicle::CrashStep; check it and 0x11BE50 / 0x10DD20 in the next ltcgfull run.

## Leads (NONMATCHING functions with `and r,0xff`, possible CSurfaceId getters; untested; build/agent_h1c/andzero.py)
0x3BA10 render/skids, 0x453F0 render/sparks, 0x13DE10 audio/vehicleaudio, 0x185360 / 0x186030 / 0x187E40 physics/corona,
0x1A28B0 world/trafficmodels, 0x33130 / 0x367C0 / 0x17F7E0 render_006, 0x34130 render_007, 0xFBE20 / 0xFBE80 net_009, 0x103FB0 net.
Rule 2 is the first thing to try on 0x109EA0, 0x114910, 0x110420, 0x110AF0, 0x18E3E0, 0x18CBC0.

## Behaviour bugs
None found. Split corrections: none.

## Proposed config/symbols.csv rows
None (0x123000 is already CVehicle::CrashStep there).
