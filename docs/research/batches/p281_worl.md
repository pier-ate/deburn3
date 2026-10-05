Batch p281_worl (src/world/trafficmodels.cpp, TU 0x19EBA0-0x1A6B40)

va         | size  | status         | attempts | note
0x0019EBA0 | 0x484 | MATCH          | 4  | SplineBasis(p0,p1,p2,p3,pos,tan): 8 rows = p0*B[r][0]+p1*B[r][1]+p2*B[r][2]+p3*B[r][3] over g_splineBasis[8][4] (0x417390, .data, non-const global). Written as 8 unrolled macro rows with locals t3,t2,t1,t0 in that order (the game multiplies p3 first), CONV_STACK(p3), CONV_STACK(pos) (p3=[ebp+8], pos=[ebp+0xc]; p0=ESI, p1=EDX, p2=ECX, tan=EDI). A loop version gets rolled (wrong).
0x0019FFA0 | 0x44A | NONMATCHING   | 6  | CTrafficCar::GetFrame (declared on CTrafficCar and CTrafficRoute, defined as CTrafficCar). Structure, callees (GetX/GetZ out of line, SplineBasis, BuildRouteFrame) and convention (t,out on stack via CONV_STACK + __declspec(noinline) so UpdateFrame keeps calling it) right; frame 0x1a4 vs 0x1b4, locals in other slots (see annotation). UpdateFrame 0x19FF80 still MATCHES.
0x001A3470 | 0x47F | NONMATCHING   | 2  | StepLaneSpan: full decompile (edge-bit set arm + FindLink/RunLink loop, clear arm releasing cars, FreeRoute expanded); span arrives in ECX not EAX, arm layout reversed. Diff is large (333 lines); not iterated further (budget).
0x001A6070 | 0x51D | not-attempted  | 0  | RunLink: spawn loop along a link (RNG steps through g_trafficRandom, ParamAt, CanUse/PickSlot/GetTypeInfo/PickSpawnEntry/Pick, SpawnOnLink 14 stack args, route setup with idiv ring cursor, distance check vs 160 then Remove). Read but not written: out of tool budget.

Progress (progress.py trafficmodels): 27/57 matching (was 26/54).

NEW RULES
- Inlined header asm helpers (Min/Max/Lerp) that the game expands in place while CVec4::GetX/GetZ stay out of line: with the real header inlines VC inlines GetX/GetZ and calls Min/Max out of line (the opposite). The sanctioned way is inline_depth(0) around the function and the asm spelled out (HAND-ASM), as done in GetFrame. A static __forceinline wrapper around a header inline does NOT inline the inner helper under inline_depth(0).
- Under inline_depth(0), `CVec4 a[4]` calls the vector constructor iterator and a local struct of CVec4 gets a ctor symbol (harness "symbol ambiguous"): use raw __m128 arrays.
- inline_depth(0) does not stop LTCG inlining a big callee into its caller (UpdateFrame inlined GetFrame): use __declspec(noinline) on the definition, plus CONV_STACK on the params to keep the declared stack convention (without CONV_STACK the noinline function took t in XMM1).
- 4 weighted CVec4 sums in the unrolled "matrix * vectors" shape (movss [esp+c]; lea ebx; movss; shufps; mulps per term) = header operator*(float) on separate locals declared p3-first, then _mm_add_ps chain ((t0+t1)+t2)+t3; constants come from a non-const global array read with constant indexes.
- tools/harness.py --show prints a function's diff BEFORE its status header line (the block after a header belongs to the next function's header).

SPLIT CORRECTIONS
- None. (0x19FFA0 begins right after UpdateFrame 0x19FF80, which pads to 0x19FFA0.)

MERGE ITEMS
- include/traffic/trafficcar.h:44 declares CTrafficRoute::GetFrame; the function is now defined as CTrafficCar::GetFrame (include/world/trafficlight.h:56). Callers through CTrafficRoute* (traffic_004.cpp:140, traffic_005.cpp:122, harness stand-ins in harness/traffic/traffic_004.drv.cpp:48 and traffic_005.drv.cpp:18) still use the CTrafficRoute symbol: ltcgfull needs a one-line forwarder (esc13 style) or the callers cast to CTrafficCar*. Not done here (shared headers).
- New non-static symbols in src/world/trafficmodels.cpp: float g_splineBasis[8][4] (0x417390), SplineBasis(...) (0x19EBA0), CTrafficCar::GetFrame. SplineBasis has no header declaration (only called from GetFrame).
- Harness edits (existing files): harness/world/trafficmodels.drv.cpp lost its GetFrame stand-in (now real); harness/world/trafficmodels.span.cpp wrapped in #if 0 (StepLaneSpan now real); new harness/world/trafficmodels.link.cpp (FindLinkAtOrBefore stand-in, copy of the matching body). The RunLink stand-in in trafficmodels.standins.cpp is still in use.
- Other TUs' drivers that #include src/world/trafficmodels.cpp (none found by grep of the batch; not exhaustively checked) would now get duplicate GetFrame/StepLaneSpan definitions from their own stand-ins.

SYMBOLS.CSV PROPOSALS (only addresses not already present; verify)
0x00417390,g_splineBasis,data,,medium,p281_worl,8x4 floats: cubic spline weight rows used by SplineBasis (0x19EBA0)
0x0019EBA0,SplineBasis,function,custom(ecx=p2 edx=p1 esi=p0 edi=tan; stack p3 pos),high,p281_worl,harness MATCH

PACK GAPS / ERRORS
- Pack lists the GetFrame stand-in only via grep; it did not say the stand-in sits in harness/world/trafficmodels.drv.cpp (a duplicate once the real function is added). ctxpack should flag "stand-in for a function being decompiled in this batch" explicitly.
- Pack says 0x19EBA0 has no name and no struct fits; the second stack arg and EDI are two output CMatrix (pos/tangent weights) and ECX/EDX/ESI/stack are four CVec4 control points.
- The "CRoadNode / CWorldStream (guess)" struct matches for 0x19EBA0 and 0x1A6070 are wrong (pure noise); only offsets 0,0x10,0x20,0x30 are CMatrix rows.
- Pack gave FindLinkAtOrBefore "no stand-in" while StepLaneSpan needs one in this TU's harness.
