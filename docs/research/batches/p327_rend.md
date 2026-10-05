Report p327_rend (4 assigned, 0 MATCH, 3 attempted NONMATCHING, 1 not attempted)

va | size | status | attempts | note
0x0004AE40 | 0x380 | NONMATCHING | ~5 | DrawBoostFlames: prologue, replay test, Set2DTexture, mode switch match. Game builds corners/uvs with 2 `vector constructor iterator` calls (0x11000, CVec2 ctor 0x1A9C40, unreproducible per pilot-core.md) so the diff is positional after it. Game keeps frame at [ebp-4] and spr in EDI; ours keeps frame in a register.
0x0004BFC0 | 0x3cd | NONMATCHING | 8 | CBoostBarWidget::Init: everything matches (call set-up of CHudWidget::Init/InitFlame/CreateNode, msgs 2-6, stores) except the m_slidePos copy (game: x via [ebx+0x6A0], y via EDI=&m_slidePos loaded after the pool-index movsx/imul; ours loads EDI first). Good permuter candidate.
0x00032020 | 0x3ac | NONMATCHING | 1 | BuildEffectDome (placeholder name): inlined D3DVertexBuffer_Lock shape, index/vertex copies and call shape match; game strides six separate vertex pointers in the ring loop and has a 0xABC frame (ours 0xAA8, indexed). One compile only; needs variants/permuter.
0x0003FA20 | 0x3e2 | not-attempted | 0 | water.cpp, needs ~8 stand-ins (SetRenderTarget, SetScreenSpaceOffset, SetTransform, Clear, XGMatrixMultiply, ...) in an aligned driver; out of batch budget.

New matching rules / findings
- A stand-in with `player` stored to a byte field (m_player) and used first there goes to the stack; to get player=EAX, nPools=ECX for CHudWidget::Init copy the real shape: `g_sink <<= nPools;` first, then field stores, then a Register(player, m_owner, nPools, nSprites, nTexts+1) call with a CHudWidget::Register stand-in (this=ECX, owner=EDX, player=EAX via `g_sink = player; g_esc = owner; g_sink <<= (int)this`).
- Unrolled constant-index struct init (7 msg slots): load the text pointer into a local FIRST, then store level, spr, next, text in that order reproduces the game's schedule for slots 2-6 (0x4BFC0); slots 0 and 1 need different statement orders (text,spr,next,...,level / spr,text,next,level).
- m_flames.m_level in include/render/boostwidget.h (+0x524 in CBoostFlames) is wrong: widget+0x524 = flames+0x504 = m_500[1] (the x scale DrawBoostFlames reads). Init writes m_500[1].
- CBoostFlames::m_518 is a byte[4] (frame, shade, mode 0/1/2, half-size flag) but declared bool[4]; DrawBoostFlames reads it through an unsigned char cast (mode compares with 1/2).
- DrawBoostFlames/switch: `switch (mode) { case 2: ...; case 1: ...; }` reproduces the game's dispatch (dec/je, dec/jne) and block order (mode 2 block first).

Split corrections: none.

Merge items (include/)
- include/render/boostwidget.h (I own this TU's header use): added #include "core/random.h"; replaced _pad550/_pad564/_pad56B with CRandom m_rng (0x550), CVec2 m_flamePos (0x558), bool m_564..m_569, m_56B (offsets unchanged; CheckOffset_CBoostBarWidget3 added); changed CBoostBarWidget::Init return type void -> bool (no other users in src/harness besides the driver).
- No other shared header changed.

Files touched: src/render/C_vt_003AB368.cpp (DrawBoostFlames, InitBoostMsg*, Init, callee decls), src/render/render_004.cpp (BuildEffectDome + SDomeVert/Ring decls), harness/render/C_vt_003AB368.drv.cpp (removed DrawBoostFlames stub, InitHelper), harness/render/C_vt_003AB368.flames.cpp (new: stand-ins for 0x48C00/0x4A740/0x488A0/0x496E0/0x49AD0/0x49FD0/0x4A470, Set2DStateA/Mode, IsShowingReplay, CHudWidget::Init/Register/SetPoolLayers, CSpriteLayer::CreateNode, g_race/g_raceState/g_textBank), harness/render/render_004.drv.cpp (dome globals, call).
progress.py: C_vt_003AB368 9/16 (no regression; 9 matched before of 14), render_004 3/5 (3 before of 4).

Proposed symbols.csv rows
0x00032020,BuildEffectDome,func,cdecl,likely,p327_rend,builds 33x8 vertex dome into g_domeRings and uploads vertices+1344 indices (pass 0/1)
0x0004AE40,DrawBoostFlames,func,cdecl,likely,p327_rend,HudDrawFn callback (spr, &spr->u -> CBoostFlames*)
0x00048C00,BoostFlameEdge,func,custom,guess,p327_rend,stack spr/level/small + x in XMM2
0x0004A740,BoostFlameDrawA,func,cdecl,guess,p327_rend,(params table spr particles count level small)
0x000488A0,BoostFlameFrame,func,custom,guess,p327_rend,frame=ECX spr=ESI x=XMM2 glow on stack
0x000496E0,BoostFlameSide0,func,cdecl,guess,p327_rend,(spr y v)
0x00049AD0,BoostFlameSide1,func,custom,guess,p327_rend,spr=EDI (y v) on stack
0x00049FD0,BoostFlameSide2,func,custom,guess,p327_rend,y=XMM5 (spr v4 v0) on stack
0x0004A470,BoostFlameSide3,func,cdecl,guess,p327_rend,(spr y v)
0x003FCB10,g_boostFlameParamsA,data,,guess,p327_rend,float table passed to 0x4A740
0x003FCB60,g_boostFlameParamsB,data,,guess,p327_rend,float table passed to 0x4A740
0x00460938,g_boostFlameTex,data,,guess,p327_rend,C2DTexture* bound by DrawBoostFlames
0x004D7060,g_domeRings,data,,likely,p327_rend,33 rings x 8 vertices x 0x20 bytes

Context pack issues
- Pack lists 0x4BFC0's CHudWidget::Init stand-ins but not that the stand-in needs a Register call to get player=EAX.
- Pack says CBoostFlames m_level at +0x524 without noting it is widget-relative; header comment misleading.
- Pack did not show callee of 0x4AE40 vector-constructor ctor (0x11000) as unreproducible.
- tryfn prints diffs before the status line of the function, so the diff block for a function is the one ABOVE its status row.
