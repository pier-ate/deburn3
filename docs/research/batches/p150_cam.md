p150_cam report
va | size | status | attempts | note
0x00162F60 | 0xd7 | MATCH | 2 | Emit(ctl=ESI, s, look): CMatrix basis; branch-1 stores through a local `CVec4 *at = &m->row[2]` (else the compiler addresses via ESI+0x24)
0x00162350 | 0xe4 | MATCH | 2 | RecipExtent(const CVec4 *ab) -> CVec4; per axis `if (Abs(d) <= 1.52588e-05f) r = FLT_MAX; else r = 1/d` (if/else; the ternary and `eps < Abs` forms give the reversed block layout)
0x001631E0 | 0xf4 | NONMATCHING | 4 | SnapToGroundShort (segment y+5..y): logic/calls identical; game has hidden return ptr on the stack (-> EBX) and FLT_MAX hoisted into XMM4 at entry, Cast this in EDI; ours: return slot in EDI, FLT_MAX in memory
0x0015B170 | 0xf7 | MATCH | 1 | CFlowSnapshot::Apply via an SSnapView field view (8 CVec4 assigns, 2 ints, 16-byte struct, CVec4, 8 ints, byte); the symbol must be annotated ?Apply@CFlowSnapshot@@QAEXPAX@Z
0x001630D0 | 0x101 | NONMATCHING | 4 | SnapToGround (segment y+30..y-30): same as 0x1631E0

New rules / findings
- ReadyB() (include/world/worldstream.h) is the inlined `(m_loadedB==m_wantB || slot != m_loadedB % m_numB) && 0<=slot<m_numB; state==2` section lookup in these two functions.
- Local `CVec4 *at = &row[2]` pointer makes stores in one branch use EDI-based addressing (Emit).
- A stand-in that is a leaf with no clobbers keeps ECX/ESI differently; use `%`/shift to clobber EAX/ECX/EDX without touching XMM (WorldSectionAt stand-in in cameratuning.drv.cpp).
- Open: struct-return where the game keeps the hidden pointer on the stack and re-homes it to EBX (CallSnap helper with escaping CVec4 + ALIGN_PROVIDER did not reproduce it); explicit `CVec4 *out` param does keep it on the stack but gives a movaps copy instead of the game's int copies.

Split corrections: none.

Merge items (header additions, all in include/camera/cameratuning.h): SubjectEye (0x162D70, not decompiled), RecipExtent, CShotTree::Cast (0x1AFC90 this=EDI, ret 0xC), SnapToGround, SnapToGroundShort. Harness: cameratuning.drv.cpp now defines g_vecX/Y/Z, g_vecOrigin, g_camUp, g_worldStreams, WorldSectionAt, CShotTree::Cast, SubjectEye stand-ins (Emit stand-in removed: real now). C_vt_003A93D0.drv.cpp gained HarnessEntryApply.

symbols.csv rows
0x00162F60,CamCtl_Emit,function,custom(esi=ctl;stack s,look),medium,p150_cam,builds camera basis from look dir
0x00162350,RecipExtent,function,custom(ecx=ab;eax=ret slot),medium,p150_cam,per-axis 1/(b-a) with FLT_MAX for ~0
0x001630D0,SnapToGround,function,custom(eax=pos;ecx=stream;stack ret slot),low,p150_cam,vertical +-30 cast through the lighting block
0x001631E0,SnapToGroundShort,function,custom(eax=pos;ecx=stream;stack ret slot),low,p150_cam,vertical 5..0 cast
0x00162D70,SubjectEye,function,custom(eax=s;stack out),low,p150_cam,not decompiled
0x001AFC90,CShotTree_Cast,function,custom(edi=this;stack seg,cb,range;ret 0xC),low,p150_cam,not decompiled

Pack gaps: none significant (hidden return pointer convention for CVec4-returning targets not stated; CShotTree/0x1AFC90 had no decl; Apply's map symbol needed lookup).
