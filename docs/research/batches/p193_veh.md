p193_veh report

va | size | status | attempts | note
0x00116CB0 | 0x174 | MATCH | 7 | DrawStreamDebug(CDebugDisplay*) in src/vehicle/vehicle_006.cpp (WorldSectionAt on a movaps copy of the CVec4, ReadyB, WalkMesh per arm with early return, one shared draw tail)
0x0018E890 | 0x1c0 | NONMATCHING | 7 | UpdateRaceResults(CRaceResults*) __stdcall, src/vehicle/vehicle_011.cpp. Logic and control flow right; only register allocation differs (outer racer in EDX not ECX, link regs EDI/EBX swapped, last slot compare jg/jmp layout). Permuter candidate.
0x00117520 | 0x1ca | NONMATCHING | 8 | UnpackQuat in src/vehicle/playercarrumble.cpp (body = former race_002 stand-in). ~12 SSE ops differ: x*sin/y*cos multiply order and the xmm7 temps for x*x,y*y, ww squared as mulss xmm3,xmm3. Everything else identical. Permuter candidate.
0x0011BC60 | 0x1de | NONMATCHING | 3 | CVehicle::Func_11BC60 in playercarrumble.cpp. Zero constant hoisted into EBX (original has none, sub esp 0x2c vs our 0x28), rest then shifts. Loop (do-while) shape kept. Permuter candidate.
0x00119D60 | 0x1e0 | not-attempted | 0 | out of tool-call budget (virtual slot 8 of C_vt_003B1160; CCarView-derived, this=ECX, ret 4)

TU results: vehicle_006 5/6 (was 4/5 matching + new), vehicle_011 1/3, playercarrumble 19/29 (no regression; 2 new NONMATCHING).

New matching rules
- WalkMesh 0x1AFF70 params are (mesh, pos, fn, ctx): pushes were ctx, fn, &pos, mesh. worldstream.cpp names them (mesh, fn, a, b) with the same types; the order of the last two names is swapped in my declarations (types identical, so no conflict).
- Failure paths of an inlined ReadyB that jump past the rest of the function (to the epilogue) = `if (!blk) return;` in each arm, then a single shared tail after the if/else; arms with the call + push constants tail-merge only in that shape (a draw block duplicated in each arm hoists a zero into EBX).
- `CVec4 query; query = pos;` (movaps) as the copy passed by pointer to WorldSectionAt; `CVec4 query = pos;` gives four integer moves.
- ICF applies to harness stand-ins: BeginDebugDraw and ResetAlphaBlend stand-ins gave "addresses map inconsistently" until each got a distinct body.
- UnpackQuat: constants split in separate statements (ka = k*c1; a = ka*c2) stop folding; hoisting `k2 = k*2` before the float math puts lea/test before cvtsi2ss as in the original; writing q.x/q.y/q.z/q.w (named struct fields) reproduces the early w store and the x,y stores before the z compare. Else branch zeros as three separate statements (x,y,z order).
- Vcall through a gamemode pointer read once into a local (`CGameMode *gm = s ? s->peer : 0; if (s && gm && gm->Slot44())`) keeps `this` in ECX (mov eax,[ecx]; call [eax+0xb0]).

Split corrections: none.

Merge items for header owners
- include/vehicle/raceresults.h: added `void __stdcall UpdateRaceResults(CRaceResults *r);` (0x18E890). Only an addition.
- WalkMesh (0x1AFF70, `void __stdcall WalkMesh(int mesh, void *pos, void *fn, void *ctx)`) is declared locally in vehicle_006.cpp, playercarrumble.cpp and worldstream.cpp; it belongs in include/world/worldstream.h. g_contactLock (0x478A30), g_debugVertCount (0x4A1DA4), g_debugVertCountB (0x4A1DA8), g_debugVerts (0x5A7770), g_random478A38 (CRandom at 0x478A38) are extern-declared in src .cpp files; need a header and a data definition owner.
- include/game/racers.h CRaceProgress: fields at progress+0x68 (int keyA), +0x9C (int keyB), +0xC8 (back pointer to racer), +0x4 (int rank2) are used through the raw view SRacerRankView in vehicle_011.cpp; racer+0x1198+0x19A8 (byte) is another racer field. CVehicle (vehiclesim.h) lacks +0x1D0 vel, +0x200 contacts, +0x11D0 hull poses[6], +0x1351 flag; SPlayerCarView in playercarrumble.cpp is the local overlay (CVtCar already has m_contacts).
- include/race/placement.h declaration of UnpackQuat is unchanged (CQuat UnpackQuat(unsigned)). harness/race/race_002.unpackquat.cpp stand-in still stands (race_002 does not link playercarrumble.cpp).

Files touched
- src/vehicle/vehicle_006.cpp (+DrawStreamDebug and externs), src/vehicle/vehicle_011.cpp (+UpdateRaceResults, SRacerRankView, includes), src/vehicle/playercarrumble.cpp (+UnpackQuat, Func_11BC60, SPlayerCarView; includes race/placement.h, stddef.h), include/vehicle/raceresults.h.
- harness/vehicle/vehicle_006.drv.cpp (stand-ins for WorldSectionAt, WalkMesh, callbacks, Begin/Reset debug draw, SetVSConstant4, RwXbDrawWithState; globals), harness/vehicle/vehicle_011.drv.cpp (g_session, UpdateRaceResults call), harness/vehicle/playercarrumble.drv.cpp (HarnessEntry8/9 UnpackQuat callers, g_contactLock), harness/vehicle/playercarrumble.standins.cpp (REMOVED the CVehicle::Func_11BC60 stand-in since it is now defined in the src file; added WalkMesh stand-in).

Proposed symbols.csv rows (addresses not yet in the file; verify before adding)
0x00116CB0,DrawStreamDebug,function,custom(eax=CDebugDisplay*),likely,decomp,debug pass: walks the streamed mesh under racer 0 with callbacks 0x116A10/0x116520 then draws queued verts
0x0018E890,UpdateRaceResults,function,stdcall,likely,decomp,every 30th call recomputes racer ranks (+0x10D0/+0x10D4) and localSlot; ret 4
0x00117520,UnpackQuat,function,custom(edi=packed eax=ret slot),likely,decomp,unit quaternion from 32-bit packed rotation
0x0011BC60,CVehicle::Func_11BC60,function,custom(eax=a esi=this),likely,decomp,collects contact tris around the player car via WalkMesh + PlayerContactCallback; adds 6 hull poses
0x001AFF70,WalkMesh,function,stdcall,likely,decomp,(mesh pos fn ctx) ret 0x10; walks a streamed block mesh calling fn
0x00116A10,StreamDebugCallbackTris,function,cdecl,guess,disasm,WalkMesh callback of DrawStreamDebug (uses CRandom 0x478A38)
0x00116520,StreamDebugCallbackLines,function,cdecl,guess,disasm,WalkMesh callback of DrawStreamDebug (ctx = CDebugDisplay+0x14)
0x004A1DA4,g_debugVertCount,data,int,guess,disasm,vertices queued by the debug WalkMesh callbacks
0x004A1DA8,g_debugVertCountB,data,int,guess,disasm,zeroed with the seed in DrawStreamDebug
0x005A7770,g_debugVerts,data,char[],guess,disasm,0x20-byte debug vertices drawn via 0x1D7D50

Context pack gaps
- vehicle_006 pack listed WorldSectionAt callee stand-ins but not that 0x1AFF70 is WalkMesh (declared in src/world/worldstream.cpp:26 as a local decl with different param order meaning); ctxpack could grep src for the address in comments.
- Pack showed the 0x116CB0 caller's `this` as eax but not that the pointer is CDebugDisplay+0x710 (had to read harness driver).
- 0x1de/0x119d60: pack did not list that harness/vehicle/playercarrumble.standins.cpp already had a stand-in for the target (0x11BC60), which must be removed when the real body is added.
- For 0x18E890 the pack named no callee/field types for racer+0x1198 (progress+0xC8 back-pointer); CRaceProgress pad hides it.
