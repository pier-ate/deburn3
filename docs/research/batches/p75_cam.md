p75_cam report
va | size | status | attempts | note
0x0015B270 | 0xa4 | MATCH | 4 | C_vt_003A93D0::Fill (virtual slot 2); new class in include/camera/C_vt_003A93D0.h
0x001637C0 | 0xa6 | NONMATCHING | 4 | AddPoint(CCamPathObj*, const CVec4*): identical instrs, EAX/ECX swapped (path/count)
0x00160790 | 0xa7 | MATCH | 3 | BuildSlotPath(CReplaySlot*): first copy is a hand while((*d++=*s++)) loop, strcat for the rest
0x00160AD0 | 0xbe | MATCH | 1 | ClearSlot: six UnregisterValue() calls
0x00163C90 | 0xc3 | MATCH | 1 | CCamPathObj::PosAt (callee 0x163630 = CKey::Hermite stand-in, this=ECX prev=ESI m1=EAX ret=EDI)
0x00159C90 | 0xcf | NONMATCHING | 8 | Solve: stack-slot layout differs only (sc/p/temps order); f in XMM1 reached by hoisting float w = dir->w first
Matched 4 / attempted 6 / assigned 6.

New rules
- Inside an inline_depth(0) region header inlines (Sin/Cos, CVec4 operator*=, Dot) become calls: use static __forceinline local helpers (works) or hand-expanded intrinsics (Dot).
- A float param lands in XMM1 when another float (dir->w) is loaded before its last use: hoist `float w = dir->w;` to the top.
- A class with a vptr and 16-aligned members pads the vptr to 16: pad from 0x10 (m_pad10[off-0x10]).
- Out-of-line header inline taking `&m_mat` for call and then reused: `CMatrix *m = &m_mat; m->GetQuat(..); out->pos = m->row[3]` keeps m in EBX (0x15B270); the same shape probably fixes Export 0x15B100 (same prologue/GetQuat/pos copy, matrix at +0x40 there).
- `asm` register name `cs` is reserved (local named cs -> C2415).
- Place (0x162A30) returns bool (AL = PlaceAt result): Place/PlaceAt prototypes changed void->bool.

Split corrections: none.

Merge items (include/): cameratuning.h: Place/PlaceAt void->bool (src/harness updated), added CKey::Hermite decl (0x163630), BuildSlotPath decl; C_vt_003A93BC.h: CCamPathObj::m_964 and free AddPoint decl; C_vt_003A93D0.h: class C_vt_003A93D0.
Harness: new harness/camera/cameratuning.cgsid.cpp (includes src/cg1/valuedb/valuedb_001.cpp); cameratuning.drv.cpp got Find stand-in, g_valueDB, Hermite stand-in; C_vt_003A93D0.drv.cpp: Solve stand-in removed, Place stand-in + vtable stand-ins added.

symbols.csv rows
0x0015B270,C_vt_003A93D0::Fill,func,this=ecx arg stack ret 4,matched,p75_cam,"virtual slot 2; fills CCamOut from pose, Place when m_dc==0"
0x001637C0,AddPoint,func,path=eax p=edx caller-pop,nonmatching,p75_cam,"append key to CCamPathObj"
0x00160790,BuildSlotPath,func,s=eax,matched,p75_cam,"../Export/ValueDB/Camera/<id>.cfg into slot+0xA8"
0x00160AD0,ClearSlot,func,s=eax,matched,p75_cam,"unregister six slot values"
0x00163630,CKey::Hermite,func,this=ecx prev=esi m1=eax ret=edi stack m0 t ret 8,likely,p75_cam,"cubic segment eval; not decompiled"
0x00163C90,CCamPathObj::PosAt,func,this=edx ret slot=eax t stack ret 4,matched,p75_cam,"point at fraction t of path"

Pack gaps: callee 0x163630's convention (esi/edi register inputs) and that Place returns AL were not stated; the pack's "Solve" ordering in tryfn output is body-before-header (confusing).
