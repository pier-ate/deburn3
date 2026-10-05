Batch p241_rend report

va | size | status | attempts | note
0x00040660 | 0x1b8 | NONMATCHING | 8 | UpdateViewBlock (__fastcall(int unused, void *block, CGraphicsManager *gm), gm pushed, ret 4). Whole body, calls (0x40310 real callee, 0x1c8f70 real callee via include of src/cg1/movie/movie_005.cpp), inlined GetTransform x2 / GetViewport / XGMatrixTranspose all match; only ~6 lines of entry scheduling differ (game stores pos[1] before computing pos[2], issues push esi and the g_pD3DDevice load later). Re-reading the desc pointer (rt+4) at each use instead of caching it fixed the register homes (block in EDX, rt in EBX).
0x0002F480 | 0x1c8 | NONMATCHING | 8 | CGraphicsManager::SetSplitViews (this=ESI). Logic, constants, calls and slot offsets all right (views 0 and 1 at this+n*0xA0, top/bottom or left/right halves, same ratio/aspect pair); ~81 diff lines are frame layout: game has ratio/aspect at [esp+4]/[esp+8], rects at [esp+0xc]/[esp+0x1c], stores first.x/y before the branch with no push edi. RwRect rects[2] gave the best result (88 -> 81).
0x0004D130 | 0x1e0 | NONMATCHING | 8 | CBoostBarWidget::UpdateBoostMessage (this=EDI, idx=EAX, src=EDX, now stack, dt=XMM3, ret 4). With named CVec2 at/pivot locals the body matched closely (idx EAX, had BL) but InitGlow lost its 3rd scratch register (R11) and stopped matching (regression); shipped version uses float[2] arrays so InitGlow still matches, at the cost of an ESP frame with idx in EBP. Unsolved: how the game gets an EBP frame (padding for InitGlow's realign) without a limiting CVec2 local.
0x00040310 | 0x1e2 | NONMATCHING | 8 | BuildTexProjMatrix (__stdcall(const CMatrix *cam /*EAX*/, CGraphicsManager *gm /*stack*/, CMatrix *out /*ECX*/), ret 4). Same maths op-for-op (CVec4 operator*(float), Vec4Add, Dot, local CMatrix block-copied out); 93 diff lines of scheduling: game loads rows 0/2 into xmm3/xmm5 and does both -0.5/size divides before anything else and stores tx right after its dot; ours interleaves.
BONUS 0x00040500 | 0x?? | MATCH | 3 | ReflectView: replaced the hand TransposeStore with XGMatrixTranspose (xgraphicsltcg.lib, inlined) and passed the view+0x580 address expression twice instead of a `vp` local (the local put vp in EAX; the game keeps it in EDX).

Counts: 0 of 4 assigned matched (+1 bonus MATCH); 4 NONMATCHING (all close).
progress.py: water 4/8 -> 5/10; radialblur 14/21 -> 14/22; C_vt_003AB368 9/13 -> 9/14. No regressions (InitGlow 0x4B1C0 kept by using float arrays in 0x4D130; it regressed with CVec2 locals).

New matching rules
- The 4x4 transpose with unpcklps/unpckhps + movlps/movhps stores in water.cpp (0x40500, 0x40660) is XGMatrixTranspose inlined from xgraphicsltcg.lib, same as p230 found for radialblur.
- Inlined d3d8ltcg D3DDevice_GetTransform = memcpy of device+0xC60+state*0x40 (rep movsd 16 dwords); D3DDevice_GetViewport = six dwords at device+0xEE0 (so 0x40660 copies view, projection and viewport). Stand-ins (harness/render/water.d3d.cpp) are __forceinline copies + address pin.
- A pointer read through a struct held in a register (`*(SRtDesc **)(rt + 4)`) must be re-read at each use to give the game's register homes when stores through other pointers sit between (a cached local moved the block param from EDX to EBX).
- `if (a > b)` vs `if (b < a)` flip jle/jge and the operand order of the cmp: match the game's `cmp cl,[mem]`/`cmp [mem],cl` by writing the operand that is in the register first.
- A bool computed from a pointer loaded into a named local (`CBoostSprite *old = m->spr; bool had = old != 0;`) gives `mov ebx,[mem]; test ebx,ebx; setne bl` (bool in BL, param stays in EAX); `bool had = m->spr != 0;` gives `cmp [mem],0; setne al` and pushes the EAX param into EBX.
- Stack-param order trick: for `__stdcall f(a, b, c)` with a=EAX, c=ECX, b on the stack, the game's `lea ecx / push gm / lea eax` order comes from declaring (cam, gm, out): right-to-left setup, register params anywhere (R18).
- Real callee of a stand-in-less LTCG function: the water driver can #include "../../src/cg1/movie/movie_005.cpp" (CLightRig::GetShaderLighting, this=EAX/out=ECX).
- R11 observation: a named CVec2 at/pivot in a caller costs InitGlow (0x4B1C0) its third scratch register, but the game's 0x4D130 passes three scratch regs from an EBP frame; so the game's locals are not CVec2 objects in that body (or sit in an inline helper that gives no limit). Unsolved.

Split corrections
- none.

Merge items (include/ additions)
- include/render/water.h: added `void __stdcall BuildTexProjMatrix(const struct CMatrix *cam, class CGraphicsManager *gm, struct CMatrix *out);   // 0x40310`.
- include/render/boostwidget.h (owned by this TU only; used nowhere else): added SBoostMsg, SBoostMsgSrc, SBoostRef and `bool CBoostBarWidget::UpdateBoostMessage(int idx, const SBoostMsgSrc *src, float now, float dt)`; replaced the padding `_pad56B[0x690-0x56B]` with m_baseY (+0x56C), SBoostMsg m_msgs[7] (+0x570), m_msgList (+0x688), m_ref (+0x68C); offset checks for m_partner (0x690) and m_full (0x6A8) kept.
- Harness: new harness/render/C_vt_003AB368.alloc.cpp (CFeTexDict::Alloc real-body stand-in); driver gained MsgHelper (ALIGN_PROVIDER, calls UpdateBoostMessage) and tuning-float definitions; the driver's own InitGlow call was removed (its only caller is 0x4D2E2). water.drv.cpp: removed the UpdateViewBlock stand-in + PIN (the real one is in water.cpp) and #includes src/cg1/movie/movie_005.cpp; water.d3d.cpp gained GetTransform/GetViewport stand-ins; radialblur.drv.cpp calls SetSplitViews.

Proposed config/symbols.csv rows (addresses not checked against the file; check before adding)
0x00040310,BuildTexProjMatrix,function,__stdcall(cam=EAX;out=ECX;gm=stack) ret 4,medium,p241_rend,texture projection matrix of the water view from camera matrix and target size (+0x9A0/+0x9A4 floats)
0x0004D130,CBoostBarWidget::UpdateBoostMessage,function,this=EDI idx=EAX src=EDX dt=XMM3 now=stack ret 4,medium,p241_rend,boost-bar pop-up message state machine (7 messages at widget+0x570 stride 0x28)
0x0054F3D0,g_boostMsgX,data,float,low,p241_rend,glow x of a new boost message
0x0054F400,g_boostMsgSlide,data,float,low,p241_rend,slide speed of boost message 2
0x0054F428,g_boostMsgRise,data,float,low,p241_rend,slide speed of the other boost messages
0x0054F49C,g_boostMsgDrop,data,float,low,p241_rend,y offset of a new boost message
0x003F73D0,g_boostMsgRange,data,float,low,p241_rend,5.0 divisor in boost message 2 slide

Pack problems / missing
- 0x40660/0x40310 names were "?" / unnamed; the pack gave no hint that the 0x40660 prologue copies come from inlined D3DDevice_GetTransform/GetViewport (device+0xC60/0xCA0/0xEE0) or that the 6-dword copy is a viewport.
- GetShaderLighting had "no stand-in" but the real src body is the right callee; the pack could suggest `#include` of it.
- The tool says "float on stack" for UpdateBoostMessage without saying which of the two floats (the stack one is the time threshold compared with a memory operand; XMM3 is dt).
- Friction: build/variants/<tu>/ output names (0_A.out, ...) are shared by all agents working the same TU; tools/variants.py should prefix the agent/task name.
- tryfn prints nothing for a function the driver never calls (symbol not found); worth a clearer "add a call in the driver" hint.
