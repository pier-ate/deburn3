p2_gm report (src/gamemodes/gamemodes_007.cpp, harness/gamemodes/gamemodes_007.drv.cpp)
Result: 11 MATCH / 12 attempted / 12 assigned; TU 23/24 matched after (12/12 prior still match).

va | size | status | attempts | note
0x00024DF0 | 0x3a | MATCH | 2 | C_vt_003A9D50::ResetForRace; stand-in CGameMode::ResetForRace must clobber ECX (g_fp()), moderules.standins HAVE_RESETFORRACE
0x00025930 | 0x3c | MATCH | 2 | C_vt_003A9B18::Slot13; write (((n<=1)-1U)&3)+9 literally
0x000276C0 | 0x3d | MATCH | 2 | CModeSlots::ResetSlots (pinned thiscall)
0x00024960 | 0x44 | MATCH | 1 | C_vt_003A9048::OnV20 (slot 20, ret 4)
0x00027670 | 0x44 | MATCH | 2 | CModeSlots::ResetSlotsAndFlag; `return m_05 = true;`
0x000248F0 | 0x47 | MATCH | 1 | C_vt_003A9048::V09
0x00024770 | 0x4d | MATCH | 1 | C_vt_003A9048::V01
0x000269D0 | 0x56 | MATCH | 2 | C_vt_003A9170::V33; needed g_60EA24 escaped in harness_escape (otherwise its store sinks)
0x000271F0 | 0x60 | MATCH | 2 | C_vt_003A9B18::V09; if/else with two full Notify pairs
0x00026CC0 | 0x62 | MATCH | 1 | C_vt_003A9B18::Func_26CC0 (real body replaces the old stand-in; V01 0x243D0 still MATCH); needs PIN_METHOD to survive /OPT:REF
0x00027170 | 0x62 | MATCH | 1 | C_vt_003A9770::Slot13 (needs a dummy instance g_m5 to keep the vtable)
0x000278B0 | 0x62 | NONMATCHING | 9 | OnRaceEvent(a,b) ret 8: callee-saved regs rotated (this=EDI,b=ESI vs orig this=ESI,b=EDI) and `test eax,eax` vs `test al,al` after slot-65 call (original slot returns bool; header declares int). Best form: player local hoisted, m_slots[player] used twice. Not tried: casting BothKindZero result to char/bool, changing slot 65 return type.

New rules
- A stand-in whose `this` must arrive in EDX: start the body with `g_sink <<= g_sh;` (busy ECX at entry) then read this-> fields; plain bodies get ECX.
- A base-class stand-in called from a method that keeps `this` in ESI must clobber ECX (g_fp()); a sink-only stand-in lets LTCG keep this in ECX (24DF0 compiled without push esi).
- A harness global written by the target but never read (g_60EA24) is sunk to the end of the function: add it to harness_escape.
- A same-TU method that LTCG inlines (Func_26CC0 into V01) still needs PIN_METHOD plus a FUNCTION annotation with the mangled symbol (not `Class::Name`) to be found by the harness.
- Helper reached from several mode classes: put it on one shared base (CModeSlots) and pin it (PIN_METHOD) or LTCG moves this off ECX (this ended up in EAX / on the stack with ret 4).

Split corrections: none.

Merge items (include/gamemodes/modes007.h, which only this TU and its driver include): added SModeSlot, CModeSlots (: CGameModeB, slots at +0x20, m_40/m_45/m_46/m_48), C_vt_003A9770, extern g_60EA24 (0x0060EA24); C_vt_003A9048 and C_vt_003A9B18 now derive from CModeSlots (was CGameMode / CGameModeB; C_vt_003A9B18 lost m_pad20); C_vt_003A9170 gained m_44 float and m_52 (pad shrunk); C_vt_003A9D50 gained ResetForRace, m_4c. Not an addition-only change, but no other file includes the header.

symbols.csv rows (only addresses not in the file; verify before adding)
0x000279C0,SModeSlot::Release,function,custom(this=EDX),medium,p2_gm,clears slot and resets racer rumble/out flag; stand-in only
0x00027A60,SModeSlot::Check,function,custom(this=EDX; ret AL),medium,p2_gm,stand-in only
0x00027920,SModeSlot::Activate,function,custom(this=ESI),medium,p2_gm,stand-in only
0x000276C0,CModeSlots::ResetSlots,function,thiscall,high,p2_gm,returns true
0x00027670,CModeSlots::ResetSlotsAndFlag,function,thiscall,high,p2_gm,also sets m_05
0x0060EA24,g_60EA24,data,int,low,p2_gm,set to 1/2/5 by the slot helpers and 0x269D0

Context pack gaps
- Pack gave `C_vt_003A9B18::Func_26CC0` as the symbol: the harness needs the mangled name in the FUNCTION annotation.
- Pack lists callees 0x279C0/0x27A60/0x27920 as "not decompiled" with no stand-in: needed to write EDX/ESI-convention stand-ins (this=EDX needs the busy-ECX trick).
- Pack did not say that the slot-65 BothKindZero return is bool in the original (test al).
- 0x1394/0x16D8 racer offsets (progress+0x2C4 numLaps / +0x608) are unnamed in CRaceProgress; raw casts used.
