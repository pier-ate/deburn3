p265_vehi report

va         | size  | status       | attempts | note
0x0018DA00 | 0x317 | NONMATCHING  | 5 | Func_18DA00 (vehiclemodel.cpp). Flow/constants/store order match; callee CMatrix::Rotation (0x11900, src/core/vec4.cpp NONMATCHING) is built axis=ECX/ret slot=EAX (game: axis=EAX, ret slot on stack), shifting all stack slots (frame 0xAC vs 0xBC). Also game does lea edi,[esi+0x1930] after the first row copy.
0x00104E20 | 0x30F | NONMATCHING  | 5 | CPlayerCar::Func_104E20 (vehicle_001.cpp). Structure and all constants match; schedule differs: game keeps this=ESI, slot=EBX, key halves of the 64-bit marker in registers (lo stored each step and re-read for the high half, hi stored once at the end => key NOT aliased with the float tables), no hoisted constant 1; ours hoists bl=1 and stores hi every step. Separate CRandom object removed some reloads but not the rest.
0x001069C0 | 0x339 | MATCH        | 7 | BindMgrObj (C_vt_003B1108.cpp)
0x00106F20 | 0x375 | NONMATCHING  | 6 | CCarView::Func_106F20 (C_vt_003B1108.cpp). Only scheduling: push of &m_70 for NormaliseLook before the row stores (game after 3 stores); game delays each `fsub 0.5` of the random vector until after the next step's integer arithmetic; eax/ecx naming of the wheel-vector lea.
Matched 1 / attempted 4 / assigned 4. Progress before/after: vehicle_001 7/16 -> 7/16 (+1 unmatched fn), C_vt_003B1108 11 -> 12, vehiclemodel 19 -> 19. 0x104D30 (matching) had regressed when the 0x104E20 stand-in was removed (real callee gets the car in EAX); fixed with CONV_STACK(car) in the real body.

NEW RULES
- Polymorphic class + CVec4/CMatrix member: the vptr slot grows to 16 bytes (offsetof of the first member after a virtual became 0x10 even with a 12-byte pad), so offsets drift by 0x10. Use a plain struct for the fields and a separate empty polymorphic struct (CBoxCarVtbl) cast for the virtual call.
- A second call site of an out-of-line callee can flip its convention: MakeBox (this=EAX, mn=EDX, mx=ECX) became stack-this when 0x106F20 inlined the five hull stores + call by hand while BindMgrObj used a helper. Using ONE shared `template<class T> static __forceinline void InitBoxHull(T *o)` for both callers kept the register convention (and BindMgrObj MATCH).
- Hull-init + MakeBox in a bound object: five stores in order tris-planes-first quirk: m_4 (+0x40), m_0 (+0x1C), m_8 (+0x100), m_c (+0x180), m_10 (+0x1A4), then MakeBox(mn=m_1e0, mx=m_1d0): same order as CRumbleTable stores in Func_1068A0.
- (0x1069C0) Register-param homes: part=EBX/car=EDI needed the declaration order (car, part, kind, obj) (R18); the original's call-site arg set-up (part=EAX, car=ECX) is unchanged.
- (0x1069C0) `CVec4 mid = a + b` has no CVec4 operator+(const CVec4&): a tiny `static __forceinline CVec4 BoxSum(a,b){ r.v=_mm_add_ps(a.v,b.v); return r; }` then `BoxSum(e1,e0) * 0.5f` gives the game's xmm0=sum, splat in xmm1 (a local `mid` or a CVec4(_mm_add_ps()) temp did not).
- `CHullVec::Set(x,y,z)` on `(CHullVec*)&m_1e0` (min half) then m_1d0 reproduces the game's lea-edx pointer stores for the box extents (-0.1, 0-w, 0-w / 0.1, w, w); `0.0f - w` (not -w) gives subss.
- Binding a `const CMatrix &tm = *tgt->m_204;` local before `TransformDirection(tm, vec)` fixes the matrix-load-first order (0x106F20).
- .data float tuning constants at 0x3F7368-0x3F7384 (loaded, not folded): file-level non-const `static float` (hconst pattern) reproduces `movss xmm,[0x3f7368]`.

SPLIT CORRECTIONS
- None. Note: 0x104E20 size in the batch is 0x324 but the function ends at 0x10512F (0x30F) followed by its 5-entry jump table at 0x105130-0x105143 (the harness stops at the table, as noted by the pack).
- 0x1069C0 is BindMgrObj but CCarObject/CMgrObj are declared only in surfaces.cpp / entitytable.h; no change needed.

MERGE ITEMS
- No include/ headers changed.
- src/vehicle/surfaces.cpp: BindMgrObj prototype changed (return bool instead of void, parameters reordered to (CCarObject *car, int part, char kind, CMgrObj *obj)) and both call sites updated; harness/vehicle/surfaces.drv.cpp stand-in updated to match (bool return, same order). Any other harness defining BindMgrObj must do the same (only surfaces.drv.cpp did).
- harness/vehicle/vehicle_001.standins.cpp: the 0x104E20 stand-in removed (the real function is now in src/vehicle/vehicle_001.cpp); harness/vehicle/vehicle_001.drv.cpp now defines g_breakerRandScale and calls Func_104E20.
- New harness files: harness/vehicle/vehiclemodel.vec4.cpp (real vec4.cpp with inline_depth(0) for Func_18DA00: Rotation/operator* out of line; Rotation's convention still differs), harness/vehicle/C_vt_003B1108.hull.cpp (real CHull::MakeBox via assets_002.cpp). harness/vehicle/C_vt_003B1108.standins.cpp gained CVehicle::SetVelocity; the drv gained HarnessEntryBind / HarnessEntryBox plus g_64ACE8 and g_breakerRandScale definitions.
- New file-level statics in src/vehicle/vehiclemodel.cpp: kShakeDur..kShakeSpinB (.data 0x3F7368-0x3F7384, 8 floats) - final-link placement of these .data floats is not verified.
- Func_18DA00 still has the old stand-in in harness/vehicle/playercarrumble.standins.cpp (unchanged, fine).

SYMBOLS.CSV
(none new: all four addresses already present). Suggested note updates:
0x0018DA00,Func_18DA00,function,custom(racer=ESI),low,p265_veh,decompiled NONMATCHING: replay model wobble (m_54/m_58, m_5c/m_60 sin/cos pairs, rot*m_1930 about pivot m_50->+0xE88); constants .data 0x3F7368-0x3F7384
(optional new data rows)
0x003F7368,g_kShakeDur,data,float 1.25,low,p265_veh,.data tuning float of Func_18DA00
0x003F737C,g_kShakeDurB,data,float 0.75,low,p265_veh,.data tuning float of Func_18DA00

PACK ISSUES
- ctxpack said Func_109270/Func_1068A0-style callee takes "stack[+4]" but listed BindMgrObj's `push esi` as a callee-saved push; it is actually the stack argument of 0x109270 (obj arrives in ESI and is not saved).
- Pack lacked the CBodyReset/CRumbleTable hull layout (it was in the same TU, src/vehicle/C_vt_003B1108.cpp ~line 370) and the existing BindMgrObj declaration/stand-in in surfaces.cpp / surfaces.drv.cpp (found by grep).
- tryfn.py prints each function's diff block BEFORE its header line; easy to misread as the next function's diff (scratch: build/agent_p265_vehi/show.py prints the right block).
- Pack's "Rotation ... can be included as the real callee" is misleading: the real Rotation is NONMATCHING in convention (ret slot register), so call sites in aligned frames cannot match through it.
