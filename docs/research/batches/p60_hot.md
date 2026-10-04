p60_hot report
va | size | status | attempts | note
0x0001BE60 | 0x168 | NONMATCHING | 5 | ApplyProfile: everything lines up except the UpdateGoals call (game passes record in EDX; 0x1D1D0 IsGoalDone is a real leaf, not decompiled, so UpdateGoals keeps the harness convention). Tail (MaxF/pow/Floor/Max/Min) matches shifted.
0x00153F80 | 0x175 (task said 0x18c) | NONMATCHING | 6 | CMusicPlayer::Func_153F80 (now returns bool): build hoists constant 0 into EBP; 20/23 TU
0x001C7430 | 0x18f | NONMATCHING | 5 | Draw2DRects: vertex writes use one base reg; game uses EDX (v0.pos) + EAX=v+0x54, origin in ESI
0x000AC760 | 0x1bc | NONMATCHING | 4 | Func_AC760: structure right; game hoists mov ecx,&m_w0E70 above the BuddyTranslateError branch and shares a fail stub
0x000674A0 | 0x161 (task said 0x1c8) | NONMATCHING | 1 | FlowOptionsResult: cases/switch line up; needs and-esp frame (aligned callees 0x828F0/0x82FC0) in the driver
Counts: 0 matched / 5 attempted / 5 assigned. No regressions: audio_020 20/23, profile_001 8/10, render2d_006 7/13, C_vt_003AC0F0 8/10, C_vt_003AC148 2/3, C_vt_003AD188 35/36.

New rules / findings
- Inlined SetMode(0) in 0x153F80 reads m_mode twice (volatile): `int old = m_mode; ... if (m_mode == 0) return;` open-coded; header SetMode single-reads.
- Min/Max (core/maths.h) were out-of-line in ApplyProfile; local static __forceinline copies expand (MaxI/MinI in profile_001.cpp). Min(Max(g,0),100) with the first result left in the global-memory qword operand = `int t = Max(g, 0); g = Min(t, 100);`.
- MaxF(x, 0.0f) operand order: x first, 0 second (xorps before the int->float).
- Draw2DRects vertex = {CVec2 pos; CVec2 uv; unsigned colour; unsigned pad} (24 bytes; the harness twod.standins struct {x,y,z,colour,u,v} has the wrong field names); v1/v3 are copies of v0/v2 fields read back from memory; temps `origin + corner` are CVec2 operator+ results (ebp-based under an ALIGN_PROVIDER helper).
- Func_AC760's inline of CSfxPlayer::Func_141440 (start cue) = hand-written if(!started){started=true; if(enabled) Play(...true) else Play(...false)}.
- 0x211E70 is a 5-arg buddy request (ref, name, 2, BuddyBlockCallback, &g_buddyClient), declared BuddyApiBlockEx.

Split corrections
- 0x153F80: function ends at 0x1540F5 (0x175 bytes), not 0x18C.  0x674A0: ends at 0x67601 (0x161), jump table at 0x67604 / byte map at 0x67620.

Merge items (headers)
- include/audio/musicplayer.h: CMusicPlayer::Func_153F80 now returns bool (was void); harness/audio/C_vt_003AD188.release.cpp stand-in updated.
- include/audio/musicplayerdata.h: added CMusicPlayerImpl::Func_1543B0 (this=ESI).
- include/cg1/buddyclient.h: added BuddyApiBlockEx (0x211E70).
- Harness: removed stand-ins of Func_AC760 (C_vt_003AC0F0.drv.cpp) and FlowOptionsResult (C_vt_003AC148.drv.cpp); added callee stand-ins there; render2d_006.drv.cpp gained g_2dState/g_2dCorners/g_2dUVs/Set2DPrimitive and an aligned DrawRectsAligned helper. harness/render/twod.standins.cpp still has its own Draw2DRects stand-in (different TU users) untouched.

symbols.csv rows
0x0001B3A0,ProfileFn_1B3A0,func,list=edx,likely,p60_hot,ApplyProfile callee (g_vehicleUnlocked in EDX)
0x0001BBE0,ProfileFn_1BBE0,func,record=eax,likely,p60_hot,ApplyProfile callee
0x0001C340,ProfileFn_1C340,func,record on stack ret 4,likely,p60_hot,ApplyProfile callee
0x0001D4C0,ProfileFn_1D4C0,func,record on stack ret 4,likely,p60_hot,ApplyProfile callee
0x0001C9D0,ProfileFn_1C9D0,func,record on stack ret 4,likely,p60_hot,ApplyProfile callee
0x0001D1D0,IsGoalDone,func,record=edx goal=edi,likely,p60_hot,leaf with jump table; table 0x39FBB0 and thresholds 0x39FC00
0x001C6A20,Set2DPrimitive,func,prim=esi,likely,p60_hot,Draw2DRects callee (arg 0)
0x00211E70,BuddyApiBlockEx,func,cdecl 5 args,likely,p60_hot,(ref name 2 BuddyBlockCallback client)
0x001543B0,CMusicPlayerImpl::Func_1543B0,func,this=esi,likely,p60_hot,failure tail of Func_153F80

Context pack gaps
- ApplyProfile callee conventions were listed, but not that 0x1D1D0 (UpdateGoals' IsGoalDone) is itself a switch leaf; the pack marks UpdateGoals NONMATCHING without saying why.
- Draw2DRects parameters: the pack listed regs[eax ecx] stack[+4,+8,+c] but not the vertex layout; existing harness struct names were wrong.
- 0x1C6A20 was given as address 0x1c6a20 only; it is 0x1C6A20 (the symbols row above has a typo-safe 0x001C6A20 variant; use 0x001C6A20 only).
