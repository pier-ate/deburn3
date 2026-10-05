p301_vehi report

va | size | status | attempts | note
0x00117F90 | 0x474 | NONMATCHING | 7 | CVehicle::Func_117F90 (player car input update, slot 9 of C_vt_003B1160). Whole body written; only diff left: xmm2 (0.1f) reloaded after the out-of-line CPad::Button16 call (harness copy of Button16 is an inline COMDAT, LTCG treats it as clobbering all XMM). Offsets after that shift. Not a source problem as far as I can tell.
0x00111CD0 | 0x494 | not-attempted | 0 | budget (large asm; not read)
0x0010CD10 | 0x4A7 | NONMATCHING | 6 | Func_10CD10 (__stdcall, index=EAX, table/unused/dt on stack, ret 0xC). Full logic written. Diffs: game computes record pointer in each arm of the bare-wheel test and stores f[6] once at the join; game keeps record in EDI and session mode in a stack slot.
0x0011AEF0 | 0xCE6 | not-attempted | 0 | budget (large; real extent 0x11AEF0-0x11BBD6 per pack)

New files: harness/vehicle/playercarrumble.p301.cpp, harness/vehicle/crashprops.p301.cpp (stand-ins); driver additions in playercarrumble.drv.cpp (PIN_METHOD Func_117F90) and crashprops.drv.cpp (HarnessEntry5).
TU progress after: crashprops 10/13 (was 10/12), playercarrumble 20/40 (was 20/39); no regression.

New matching rules / findings
- Call-site ctl pointer: the game keeps `lea ebx,[ebp+0x13fc]` for Receive/button bytes but all other control floats are plain [ebp+off] members: use direct members for bytes (c->m_13FC |= 4) and cast &member only for the Receive call; going through a CCarControls* local made the button byte reloaded after unrelated byte stores.
- Packed pad bytes: 5-bit throttle/3-bit brake use (unsigned) casts (x87 + _ftol2); steering byte uses (int) cast (cvttss2si). (unsigned char)(int) casts gave `sub` instead of `add`.
- A header-inline method called out of line (CPad::Button16) from a harness COMDAT copy makes the caller reload constants held in XMM across the call; src needs #pragma inline_depth(0) around the caller to keep it out of line.
- Unused middle stack param + int param: CONV_STACK(unused) alone is enough; CONV_STACK(table) needed too to get `mov ebx,[ebp+8]` at entry.

Split corrections: none new (pack's note about 0x11AEF0 extent 0x11AEF0-0x11BBD6 stands).

Merge items for header owners
- include/vehicle/vehiclesim.h: added `void Func_117F90();` to CVehicle.
- include/vehicle/crashprops.h: added `void __stdcall Func_10CD10(int index, CRecordTable *table, int unused, float dt);`.

Proposed config/symbols.csv rows
0x00117F90,CVehicle::Func_117F90,function,thiscall,medium,p301_vehi,player car input update; virtual slot 9 of C_vt_003B1160; tail-calls 0x11ECF0
0x0010CD10,Func_10CD10,function,stdcall,medium,p301_vehi,crash-prop trigger per racer slot car; index=EAX table/unused/dt on stack ret 0xC; caller 0x10D1C0
0x0012B390,Func_12B390,function,stdcall,low,p301_vehi,stdcall one arg (racer+0x390); called by 0x10CD10

Pack gaps
- ctxpack did not list that app_006's Button16 is only an inline COMDAT in the harness (no non-inline stand-in possible), nor the g_raceState/g_slotCars definitions needed by crashprops.
- ctxpack field table for 0x117F90 gave no struct for +0x1580/+0x13F4 (both racer pointers); I defined local views in the src.
- Pack said 0x117F90 callee Receive had no stand-in: I wrote one (playercarrumble.p301.cpp).
