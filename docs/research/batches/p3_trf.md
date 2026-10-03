Report p3_trf (traffic car helpers)

va         | size | status       | attempts | note
0x00125D70 | 0xa9 | MATCH        | 1 | Func_125D70 (free __stdcall car, flag, limit): tilt check via AngleBetween
0x00125B30 | 0xba | MATCH        | 1 | C_vt_003B1188::Arm (slot 2), new class deriving CVtCar
0x001214A0 | 0xbf | NONMATCHING  | 5 | CGearbox::Init; scheduler groups the 2nd reset block's int stores, orig keeps source order
0x001253C0 | 0xcd | MATCH        | 2 | CCarView::Func_1253C0(bool); operand order `id == type[i]` decides cmp direction
0x00121EB0 | 0xcf | NONMATCHING  | 8 | CInertiaView::Init; only the m_basis load placement differs (orig after the diagonal stores)
0x00121C90 | 0xd1 | MATCH        | 6 | CWheelRec::Reset; zero vector via a named local `CVec4 zero` (E variant) matched
0x00122C20 | 0xdf | MATCH        | 1 | CopyTrailState (stdcall dst,src returns dst); member-wise copy loops
0x00125BF0 | 0xfb | NONMATCHING  | 8 | C_vt_003B1188::Reset; per-part zero loop strength-reduced to base +0xD60 vs orig +0xD50
0x00120AA0 | 0xff | MATCH        | 7 | FixSideVelocity(a=ECX,b=EAX); re-deref a->m_matrix->row[0] at each use (no row reference local)

Counts: 5 MATCH (125D70,125B30,1253C0,121C90,122C20) + 120AA0 = 6 MATCH, 3 NONMATCHING of 9.
TU progress: C_vt_003B1188 10/14 (was 5), traffic_001 4/7 (was 3). No regressions.

New matching rules
- A zero CVec4 written to two fields: `CVec4 zero; zero.v = _mm_setzero_ps(); m_00 = zero; m_10 = zero;` after memset gives the original's xorps/movaps ordering; `m_00.v = _mm_setzero_ps()` direct did not (0x121C90).
- Repeating `a->m_matrix->row[0]` at each use (Dot and operator*) matched where a `CVec4 &r = ...` local did not (register choice of the scalar splat temp, 0x120AA0). Both the plain repeated form and a one-local-then-repeat form matched.
- A stand-in for a by-value-returning callee with ret slot=EAX and a=EDX, b on stack, ret 4: make it a leaf (no g_clob call) so the hidden ret pointer stays in EAX, declare __stdcall for callee-pop, and put `g_x <<= g_sh;` first to busy ECX so `a` lands in EDX (0x109040).
- CMat3-style struct (3 CVec4) copied as `r = *p` needs a user operator= doing per-row CVec4 assignment to get movaps pairs instead of rep movsd; `CMat3 r = *p` always gives rep movsd.
- Member `this` arrived on the stack (ret 8) in CInertiaView::Init when the copies used rep movsd; with the movaps operator= it became EAX->ESI as in the original.
- `if (id == layout->m_partType[i])` (constant on the left) reproduces `cmp edi,[edx]`; the swapped form emits `cmp [edx],edi` (0x1253C0, same as gamemodes_003).
- Struct assignment of a 3-byte element array / 16-byte int element array / CVec4 array / short array / 12-byte element array inside one function reproduces 0x122C20's four different copy loops with plain `dst->m_x[i] = src->m_x[i]` loops and a 28-byte header struct assigned once (rep movsd 7).

Split corrections
- None needed. Note the pack's flowrecord labels: 0x739798 is g_flowRecords[1]+0x1038 (not +0x103C), 0x7397A9 is g_flowRecords[1]+0x1049 (m_1049), 0x73979C is g_flowRecords[1]+0x103C (m_slot), 0x738748 is g_flowRecords[0]+0x1038 (the unnamed pad1038 counter).

Merge items (header owners)
- include/traffic/carview.h (only traffic TUs include it; edited in place, not just added): CCarView gained m_E0 (+0xE0), m_170 (+0x170), m_198 (+0x198), m_def (+0xCC0, CCarDef*); CCarDamageView gained m_F78[16] (+0xF78); CGearbox gained m_38,m_40,m_58,m_5C,m_60,m_68,m_6C,m_74..m_90,Init(CCarView*),ClearState(); Func_1253C0 changed from (int) to (bool) (stand-in in harness/traffic/traffic_001.standins.cpp updated); new decls Func_125D70, FixSideVelocity, CMat3, Mat3Transpose, Mat3Mul, CInertiaView, CWheelRec. m_38 is volatile (an attempt for 0x1214A0; harmless but can be dropped).
- include/traffic/c_vt_003b1188.h: NEW (CTrailState, CopyTrailState, class C_vt_003B1188 : CVtCar with non-virtual Arm/Reset).
- include/gamemodes/carparts.h: ADDED `struct CCarDamage;` forward decl and CPartEffects::Func_12FEE0(CCarDef*, CCarDamage*) (0x12FEE0, this=EAX, ret 8).
- Harness: harness/traffic/C_vt_003B1188.{drv,standins}.cpp extended (AngleBetween, Mat3Transpose, Mat3Mul, CVtCar::Reset, CPartEffects::Func_12FEE0, CFlowRecord::Func_164080 stand-ins; g_flowRecords[2], g_vecUp); harness/traffic/traffic_001.drv.cpp calls Init and FixSideVelocity.

Proposed symbols.csv rows (kind/convention/confidence/source/notes)
0x00125D70,Func_125D70,func,stdcall,medium,p3_trf,car tilt check (car; flag; limit): AngleBetween(m_170 or a wheel vec; up) < limit
0x00125B30,C_vt_003B1188::Arm,func,thiscall,medium,p3_trf,slot 2; arms the car and notifies g_flowRecords[0/1] via Func_164080
0x00125BF0,C_vt_003B1188::Reset,func,thiscall,medium,p3_trf,slot 3; Reset + wheel slots + trail state copy from the car definition +0x1060
0x001253C0,CCarView::Func_1253C0,func,thiscall(esi),medium,p3_trf,marks every wheel/part state 0/1 to 2 and sets float table (bool arg)
0x00121EB0,CInertiaView::Init,func,custom(eax xmm0 xmm1 stack),medium,p3_trf,diagonal inertia (a b c) and world tensor R*I*R^T
0x00121C90,CWheelRec::Reset,func,custom(edx),medium,p3_trf,memset 0xC0 wheel record and set up vector/-1
0x00122C20,CopyTrailState,func,stdcall,high,p3_trf,member-wise copy of the 0x600 trail state block; returns dst
0x001214A0,CGearbox::Init,func,custom(eax stack),medium,p3_trf,clears gearbox state and counts ratios>0; stores owner at +0x90
0x00120AA0,FixSideVelocity,func,custom(ecx eax),medium,p3_trf,removes velocity component along each car's matrix row0 (x1.5)
0x00108F90,Mat3Transpose,func,custom(eax),low,p3_trf,in-place 3x3 transpose (stand-in only)
0x00109040,Mat3Mul,func,custom(eax ret slot edx stack),low,p3_trf,3x3 matrix product a*b (stand-in only)
0x0012FEE0,CPartEffects::Func_12FEE0,func,custom(eax stack stack),low,p3_trf,binds effects object to def and damage state (stand-in only)

Context pack corrections
- 0x125B30 is called through the vtable of an object whose vtable pack says "C_vt_003B1188"; no class existed: I created class C_vt_003B1188 : CVtCar.
- Pack's flowrecord global labels ([2]+0x1 for 0x7397A9 etc.) are wrong (stride 0x1050: that is [1]+0x1049).
- 0x122C20's "regs[ecx]" is just the alignment `push ecx` artefact: it is a pure __stdcall(dst, src).
- Harness diff columns: LEFT = original, RIGHT = ours (not stated in the pack).
