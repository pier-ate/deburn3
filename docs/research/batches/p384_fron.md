p384_fron report

va | size | status | attempts | note
0x000D6670 | 0x310 | not-attempted | 0 | FeSlotSlideTo (p=ECX, slot=EDI, u=XMM0, and-esp-16 frame, calls SetupText 0xF9C00 with ret 0xC). Ran out of the 70-call budget after analysing the others. Real body must replace the stand-in in harness/frontend/widgets/C_vt_003AB4D0.drv.cpp (the "0xD6670 / 0xD6980" block); callers Func_E0080/E0250/DF960/E0740 in the same src call it (re-run progress C_vt_003AB4D0 after).
0x000D80E0 | 0x311 | NONMATCHING | 3 compile runs | member Func_D80E0(region, slot), this on the stack, ret 0xC; both loops (100 vehicles with name[6] region letter + IsOnCourse; 73 events with inlined FindTrackIndex/GetTrackRegion + IsEventOnCourse), counters, calls match. Differs: slot=EBP,i=ESI in game vs swapped; game frame 0x14 keeps profile ptr and the unlocked counter in the dead `this`/`slot` arg slots; ours frame 0x28.
0x000C1ED0 | 0x313 | NONMATCHING | 7 (2 builds + 5 variants) | C_vt_003AB540::Func_C1ED0(text=EDX, tag): scroll-up log append (nine unrolled short/long row copies, "%s:" tag via _snprintf+Utf8ToUnicode, FeWrapLine, then Func_C21F0(rows-1) and FeSpriteFunc_1C4A60). Differs: game keeps tag in EBX, rows in [esp+0x14], flag in the dead this slot [esp+0x38], dead strlen result at [esp+0x1c] (frame 0x24); ours rows in EBX, frame 0x20.
0x000E3B70 | 0x313 | NONMATCHING | 6 | DrawFeRowText(spr, ctx): frame 0x44, both Draw2D calls, constants, control flow match. Differs only in CVec2 temporaries: game keeps the grown size in XMM registers and stores r.size after the pos subtraction; ours stores size first and reloads. Tried one expression per statement, named locals grow/grow2/d/h, named ns stored after pos, separate second local (frame +0x20; fixed by reusing one local).

Counts: matched 0 / attempted 3 / assigned 4.
progress.py after: C_vt_003AB4D0 10/27 (was 10/26), C_vt_003AB540 2/4 (was 2/3), C_vt_003AB500 22/53 (was 22/52): no regressions.

New matching rules / observations
- Locals/args sharing: the game stores spilled locals in the dead stack slots of by-then-copied params (D80E0: profile in the `this` slot, counter in the `slot` slot; C1ED0: flag in the `this` slot). Ours allocates new slots: frame 0x14 -> 0x28. Unsolved.
- Stand-in for a function with a pinned CONV_STACK pair plus a custom-register stand-in must pin both args (Draw2DTextA/OutlineA stand-ins got spr=EAX until CONV_STACK(spr) CONV_STACK(ctx) was added).
- A "// FUNCTION:" comment line followed by comment lines and a struct before the function made tryfn report "symbol not found" ("?degrees)@@"): put helper structs and comments ABOVE the // FUNCTION: line, directly followed by the definition.
- harness/frontend/widgets/C_vt_003AB4D0.e1ca0.cpp includes "../../src/cg1/valuedb/valuedb_001.cpp" (wrong depth, silently not compiled: CgsIDToString stayed unresolved). The new d80e0 file includes it with "../../../src/..".

Split corrections: none.

Merge items (header owners)
- include/frontend/C_vt_003AB4D0.h: ADDED `int Func_D80E0(int region, int slot);` declaration (0xD80E0) next to RefreshStatus. Add-only.
- No other shared headers changed. src/frontend/widgets/C_vt_003AB500.cpp now includes frontend/fesprite.h; src/frontend/widgets/C_vt_003AB540.cpp now includes cg1/unicode.h, stdio.h and declares FeSpriteFunc_1C4A60; src/frontend/widgets/C_vt_003AB4D0.cpp includes frontend/randomunlock.h and declares IsOnCourse (0x1579A0, assets_010) and FindVehicle (0x157760, assets_008) locally (neither has a header declaration: candidates for include/assets/).
- Harness files added/changed: harness/frontend/widgets/C_vt_003AB4D0.d80e0.cpp (new), harness/frontend/widgets/C_vt_003AB540.crt.nogl.cpp (new, _snprintf), harness drivers C_vt_003AB4D0/AB540/AB500 .drv.cpp (stand-ins for Draw2DTextA/OutlineA, FeSpriteFunc_1C4A60, Utf8ToUnicode; DrawFeRowText stand-in removed from the AB500 driver).
- Src-side local inline helper TrackRegionOf (FindTrackIndex+GetTrackRegion expanded, as camera_004 does) is in C_vt_003AB4D0.cpp: the game inlines both at 0xD80E0 while 0xE1CA0 calls FindTrackIndex out of line.

Proposed config/symbols.csv rows
0x000D80E0,C_vt_003AB4D0::Func_D80E0,function,thiscall_stack_this_ret0xC,medium,p384_fron,lists region entries on the slot's course (events or vehicles) and counts unlocked/won/reward; returns unlocked count; caller 0xD8530
0x000C1ED0,C_vt_003AB540::Func_C1ED0,function,thiscall_edx_text_stack_this_tag_ret8,medium,p384_fron,appends wrapped text line to the 10-row log scrolling rows up; tag + colon in short column
0x000E3B70,DrawFeRowText,function,cdecl,high,p384_fron,row text draw callback: outline pass (grow params[1]*0.2) then fading pass (params[0], alpha*cos)

Context pack issues
- Pack had no Ghidra pseudo-C despite the header; D80E0's caller 0xD8530 is not in src (not decompiled) so the arg meanings were derived from asm.
- Pack did not list the existing FeSlotSlideTo stand-in in the 4B0 driver (found it in the driver while looking for the callee stand-ins).
- D80E0 callees IsOnCourse/FindVehicle had "no decl" lines: I declared them locally; pack did not mention that tracktables.h FindTrackIndex/GetTrackRegion are meant to be inline here (found via camera_004.cpp).
- Pack's FeWrapLine params in 0xC1ED0 call: first call passes text=EDX while cursor=text; the pack did not mention the 0xC1ED0 body was a log-append variant of 0xC21F0.
