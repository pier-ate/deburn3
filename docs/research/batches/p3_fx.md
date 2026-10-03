Report p3_fx (7 MATCH / 12 attempted / 12 assigned)

va | size | status | attempts | note
0x0017DA40 | 0x6d | MATCH | 2 | void __stdcall BreakerAddTracked(CBreakerState*(EAX), char *car(EDI), char *obj, bool hit); __stdcall gives ret 8 (plain free fn gave plain ret)
0x0017B030 | 0x6f | NONMATCHING | 5 | SFxObj::FlushItems; only the loop tail differs: original mov edx,[m]; dec edx; mov eax,edx; cmp eax,edi; store; ours dec/jne
0x0017ADD0 | 0x7c | MATCH | 1 | CFxSlot::NewRecord real body (ring buffer of 16 records); driver stand-in removed
0x0017E030 | 0x83 | NONMATCHING | 5 | CrashBreakersLeft; only one address mode differs ([esi+ebx+0x4f4] vs ours [ebx+esi+0x4f4]); needs CONV_STACK(state) and the m_4fa branch first
0x0017AAC0 | 0x84 | NONMATCHING | 8 | FxContactsAddAll; ours biases the table pointer to field b (+4) instead of a; original re-reads a->type for the 2nd compare (we CSE it); prologue mov order
0x0017AEC0 | 0x8f | MATCH | 1 | SFxObj::ClassifyAxes (this=ESI); three angles vs g_vecUp via 0xFF160 (stand-in AngleBetween: a=EAX,b=ECX,XMM0)
0x0017DEB0 | 0x9a | MATCH | 2 | unsigned char BreakerPlayedCount(state=EBX, slot=EAX); `if (n > 0) n--` (unsigned > 0 gives jbe)
0x0017DB20 | 0xb2 | NONMATCHING | 8 | BreakerSlotShare; __stdcall + volatile slot gives right stack/ret 4 and loop; total/pointer registers swapped (ebx/ebp), (slot==0) neg/sbb vs xor+cmp-mem+sete
0x0017D980 | 0xbc | MATCH | 1 | BreakerAddCar(state=EAX, car=EBX); inline FindCar loop (for i<state->m_numCars, return -1) + lane-key table search
0x0017BAA0 | 0xbe | MATCH | 4 | SFxObj::UpdateTilt (this=ESI); see rules
0x0017B8B0 | 0xca | MATCH | 1 | SFxObj::UpdateBoost (this=ECX); MaxF(m_1c0, rec->d)
0x0017DF50 | 0xd4 | NONMATCHING | 8 | BreakerId body written as BreakerIdBody (so callers keep the stand-in BreakerId); body/loop shape matches, only entry regs differ (ours state=ECX car=EAX, orig state=EAX car=ECX)

Previously matching functions in both TUs stay matching (fx progress now C_vt_003B122C 10/14, fx_001 8/10; BreakerRefresh still MATCH using the BreakerId stand-in).
hud/hud_001 showed 1/6 at the end of my run: not mine (cg1/twod.h D3DDevice_SetPalette redefinition error appears when including hud headers; another agent is editing twod.h). I avoided including hud/crashbreakerwidget.h for that reason.

New matching rules
- Float vec copy where the original has movaps but the function must call Length() out of line: use #pragma inline_depth(0) around it (placed BEFORE the // FUNCTION line, or the tool parses "inline_depth" as the symbol) but write the copies as `_mm_store_ps((float*)&dst, src.v)` and `CVec4 v; v.v = src.v;`: operator= would otherwise be called out of line too. The store-before-load order of the original came out only with _mm_store_ps.
- `unsigned char n; if (n > 0) n--;` gives `test al,al; jbe`; `if (n)` gives je.
- Free function `__stdcall f(T *state, volatile int slot)` -> state in ESI, slot reloaded from [esp+N] at every use, ret 4 (volatile on a parameter in the definition only is legal C++).
- Inlined search helper `for (i<n) if (a[i]==x) return i; return -1;` followed by `if (r != -1)` leaves the original's dead `cmp ecx,-1`; n hoisted outside the loop (BreakerId) vs `i < s->m_numCars` re-read each iteration (BreakerAddCar) are two different source shapes, both seen in one TU.
- Two header structs that are views of one object (CFxSlot + CFxList) need one full-layout struct (SFxObj) to write natural member functions.
- Real-body callee whose convention differs from the original: keep the harness stand-in for the callers and give the real body another name (BreakerIdBody) so already matching callers do not regress.

Split corrections
- none (all 12 start addresses were real function starts and the sizes agree with the pack).

Merge items for header owners (all ADDITIONS appended to include/fx/fxtypes.h by me; no existing declaration changed)
- fxtypes.h: added #include "core/vec4.h"; structs SFxCarVecs/SFxCarData(unused, can be deleted)/SFxCar/SFxObj (full layout of the fx object incl. methods FlushItems/ClassifyAxes/UpdateTilt/UpdateBoost), SFxEnt, SFxContact, g_fxContacts, g_fxContactCount, FxContactsAddAll, AngleBetween (stand-in only, 0xFF160), SLaneKey, g_laneKeys, g_laneValues, g_breakerIdBase, g_breakerRandScale, BreakerAddCar, BreakerAddTracked, BreakerSlotShare, BreakerPlayedCount, BreakerIdBody, CrashBreakersLeft (identical redeclaration of hud/crashbreakerwidget.h).
- g_laneKeys (0x4D2408) / g_laneValues (0x4D2A08) lie inside g_race (+0x2B268 / +0x2B868, in CInput); fxtypes.h declares them as separate externs for the harness only. The owner of raceobj.h/CInput should replace them with real fields before the full link.
- 0x647C00 (g_breakerIdBase, int table indexed by byte at car+0x176) and 0x54F46C (g_breakerRandScale, float) are .data globals with no owner yet.
- CBreakerState (existing) hides fields behind pads: +0x4F4 per-slot flag bytes (CrashBreakersLeft), +0x4F8 bool (BreakerSlotShare), +0x4FB bool (read at 0x1983C3). m_numAwards[8] at 0x4F2 overlaps these; its layout comment looks wrong.
- CFxSlot::m_114 is int in the header but a CFxRecord* in practice (SFxObj has it right).

Proposed config/symbols.csv rows
0x0017D980,BreakerAddCar,function,"custom(eax=state ebx=car)",medium,p3_fx,"adds a car to the Crash Breaker state; looks up lane key table 0x4D2408"
0x0017DA40,BreakerAddTracked,function,"custom(eax=state edi=car stack=obj,hit ret 8)",medium,p3_fx,"adds a tracked car with hit flag and base value from table 0x647C00"
0x0017DB20,BreakerSlotShare,function,"custom(esi=state stack=slot ret 4)",medium,p3_fx,"sum of BreakerId over tracked cars scaled by the slot time share when +0x4F8 set"
0x0017DEB0,BreakerPlayedCount,function,"custom(eax=slot ebx=state ret=al)",medium,p3_fx,"number of tracked cars with times[slot][i]>0 minus one"
0x0017E030,CrashBreakersLeft,function,"custom(esi=slot stack=state ret 4)",medium,p3_fx,"breakers left for a slot in replay mode; clamped at 0"
0x0017AAC0,FxContactsAddAll,function,cdecl,medium,p3_fx,"for each active contact of two car-type entities adds each owner to the other's list at car+0x13F4+0x2480"
0x0017AEC0,SFxObj::ClassifyAxes,function,"this=esi ret=eax",medium,p3_fx,"which of 6 orientations the object axes are within 40 deg of g_vecUp"
0x0017B030,SFxObj::FlushItems,function,"this=ecx",low,p3_fx,"emits records for each pending car item"
0x0017B8B0,SFxObj::UpdateBoost,function,"this=ecx",medium,p3_fx,"max-merges record type 0x19 with m_1c0"
0x0017BAA0,SFxObj::UpdateTilt,function,"this=esi",medium,p3_fx,"sets m_1f1/m_1f2 flags from car vec length vs 5.0"
0x000FF160,AngleBetween,function,"custom(eax=a ecx=b ret=xmm0)",medium,p3_fx,"angle in degrees between two CVec4 (acos of normalised dot); aligned frame; src/net/C_vt_003AC6E8.cpp"
(0x0017DF50 and 0x0017ADD0 are already in the file; 0x0017ADD0 is now a real matching body, not stand-in only.)

Context pack deficiencies
- 0x17AAC0: the pack gave a table base with no struct; entry fields are +0 (a), +4 (b), +8 (active) at 0x731FC4.
- 0x17B030: the pack did not say the callee NewRecord receives the caller's ECX, i.e. CFxList and CFxSlot are the same object.
- CrashBreakersLeft already has a differently-shaped declaration (__stdcall, 2 args) in hud/crashbreakerwidget.h and a stand-in in harness/hud/hud_001.standins.cpp; the pack did not list stand-ins of functions in the batch itself.
- 0xFF160 (AngleBetween) had no decl or description.
- tools/xbedis.py with an unaligned start address prints nothing and no error.
