p543_rend report

va | size | status | attempts | note
0x00034130 | 0x15F7 (batch said 0x1610) | NONMATCHING | 4 compile-and-compare runs | CStreak::DrawList(CStreakList *list), this=EDI, ret 4. Complete compiling body (src/render/render_007.cpp). Structure follows the game: 926 instructions (game 995), call census equal (14 operator=, 10 operator-, 5 Lerp, 5 Normalise, 3 TransformDirection, 3 Dot, TransformPoint, 2 SetVertexShaderConstant1, RwXbDrawWithState), switch order 0,1,5,2,3,4, case 4 rolled 4-iteration loop. Left: our build keeps this AND list on the stack (ret 8, `mov ebx,[ebp+8]`) where the game has this=EDI (ret 4); the positional diff is then unreadable (frame 0x534 vs 0x598). No other function in render_007 regressed (progress render_007: 7/15, was 7/14).

Tried: (1) first build; (2) driver calls DrawList from a noinline helper with no aligned locals; (3) Update's CVec4 local moved to its own helper so HarnessEntry is unaligned; (4) operator*=(float) hand-expanded at cases 0 and 1 (the game inlines it there; ours called 0x...1060 out of line under the harness budget): frame 0x524 -> 0x534. None moved `this` into EDI.
Untried ideas for the next agent: why LTCG gives the all-stack convention (--dump shows the caller pushes `this` twice: push eax / push eax); try ALIGN_PROVIDER/CONV_ALIGN_* variants, strength-reduced colour pointers (game keeps 4 separate colour pointers + a uv pointer as stack IVs, ours indexes g_streakVerts[n+k]), the game's separate sq2/c61/c62 constants copies (movaps copies at 0x368->0x538, 0x1c8->0x38), the 2 CVec2-style int copies of view->invWindow and g_graphicsManager+0x9A0/0x9A4.

New matching rules / observations
- CVec4 operator=(const CVec4&) is this=ECX, o pushed, hidden result slot in EAX (ret 4); operator- is this pushed, slot in EAX; Lerp(a,b,t) stack args + slot EAX; `pos.v = TransformPoint(m, pos).v` gives the game's direct movaps copy where `pos = ...` would call operator=.
- A 4-element rotation table the game neither constructs (no `vector constructor iterator` call) nor indexes by a CVec4 ctor = `__m128 rot[4]` viewed as CVec4; only `CVec4 off[4]` has the ctor call (0x11000 with 0x1A9C40).
- Out-of-line vs inline CVec4 helpers mix inside one body: operator=, operator-, operator*=(CVec4), Normalise, Dot, TransformPoint/Direction, Lerp are calls; operator*(float), operator*(CVec4) and the cases' `colour *= float` are expanded. Under the driver's -inlT56 budget `colour *= float` still called out of line until hand-expanded (StreakScale helper, intrinsics body of the header).
- Sin/Cos via fld/fsin/fstp and `fld c; fmul inner; fmul s; fadd st0,st0; fadd outer` for `t+t+outer` where t = cos*inner*sin (x87 math appears next to asm Sin/Cos).

Split corrections
- None. 0x34130-0x35727 is one function (the batch size 0x1610 includes the 0x35728 jump table and padding; end of code 0x35727).

Merge items (header owners)
- include/render/trails.h: ADDED `void DrawList(CStreakList *list);` to struct CStreak (0x34130). Nothing changed or removed.
- harness/render/render_007.drv.cpp: HARNESS-LINK d3d8ltcg.lib line added, CallUpdate/CallDrawList noinline helpers, g_currentView definition + escape array.
- harness/render/render_007.draw.nogl.cpp (new): RwXbDrawWithState stand-in without /GL. Other drivers that define RwXbDrawWithState (render_006, fe3d, render_016) are separate TUs; none includes render_007.cpp (not grepped beyond harness/render; if a driver ever #includes src/render/render_007.cpp it needs this stand-in and g_currentView).
- src/render/render_007.cpp defines g_streakVerts[256] (0x004D9430, 0x20-byte CStreakVertex; array length is a placeholder: the real buffer end is unknown) and declares g_currentView (0x4D6520, defined elsewhere in the game; defined in the driver for the harness). Local view structs (CStreakDrawView, CStreakViewCameraView, CStreakRwCameraView) are private to the .cpp.

Proposed config/symbols.csv rows (only addresses not already present)
0x004D9430,g_streakVerts,data,CStreakVertex[],likely,p543_rend,0x20-byte pre-transformed quad vertices (x y z w=1 diffuse u v) filled by CStreak::DrawList 0x34130 and drawn by RwXbDrawWithState 0x1D7D50

(0x00034130 already exists as DrawStreakList; suggest renaming to CStreak::DrawList, convention this=EDI list=stack ret 4.)

Context pack gaps
- The pack's field list for g_currentView (+0x50.. +0x90) did not name them; cg1/viewcamera.h knows m_invWindow +0x50 and m_camera +0x58 (RwCamera near/far/zScale/zShift at +0x84/+0x88/+0x8C/+0x90, viewWindow +0x68) and the pack could cross-reference it.
- The pack's globals list names 0x4D6790/0x4D6B10 etc. as CGraphicsManager fields of the wrong struct view: they are the 4x4 view matrix at gm+0x620 and the world matrix at gm+0x500 (copied each iteration), ints at gm+0x998/0x99C, floats at gm+0x9A0/0x9A4.
- tools/xbedis.py stops at ~705 lines per call (needed a second call from 0x35127 for the tail); tryfn prints each function's diff BEFORE its status header line.
