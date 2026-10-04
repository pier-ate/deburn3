esc18: audit of every __asm in src/ (and the asm helpers in include/)
=====================================================================
Result: no (c) forced matches found apart from the two dead-asm convention pins, which are now the
sanctioned CONV_STACK_THIS() macro. Every live asm block is (a) Criterion's hand-written inline asm
(the core/maths.h helper family or one-off SSE routines). No match lost: 28 TUs re-run with progress.py
(the 14 listed + boottask, app_001/002/003, audio_019, camera_008, radialblur, render_007/022,
vehicle_004/006/008, hud_007/010), compared per function with before: 0 lost, 0 gained.

Class: a = hand asm in the original, b = intrinsic spelled in asm, c = forced match.

file | va | class | action | match kept?
ai/ai_014.cpp | 0x16FB50 (NM) | a: core Abs expanded (fld/fabs/fstp through [esp+4], 0x16FB91); inline_depth(0) | HAND-ASM note, #else Abs() | yes (still NM, 4/9)
ai/ai_016.cpp | 0x175860 (NM) | a: core MinF expanded (movss store+reload same reg, 0x175909); inline_depth(0) | HAND-ASM note, #else MinF() | yes (22/42)
camera/C_vt_003A93D0.cpp | 0x159C90 (NM) | a: core Sin/Cos expanded (0x159CAC); inline_depth(0) | HAND-ASM note, #else Sin/Cos; deleted unused SinInl/CosInl copies | yes (5/7)
cg1/math/math_001.cpp | 0x1B0420 | a: AbsVec (0xFF090) expanded; MaxZeroVec4 `mov edi, offset g_zeroVec4; maxps [edi]` | HAND-ASM notes, #else _mm_andnot_ps/_mm_max_ps | yes (MATCH)
cg1/math/math_001.cpp | 0x1B23F0 | a: naked; mov ebx,0 / mov edx,0, EBP frame, CH/CL counters, cmovne | HAND-ASM note, #if _M_IX86 around the naked fn, scalar C FrustumTest in #else | yes (MATCH)
cg1/render2d/render2d_006.cpp | MinU in 0x1C81C0/0x1C75C0 (NM) | a: mov ebx,eax; sub (dead); cmova (0x1C821B); VC7.1 never emits cmov | HAND-ASM note, #else ternary | yes (11/24)
core/loadqueue.cpp | 0x11240 (NM) | c-ish: dead `if (0) __asm mov eax,this` (convention pin, emits nothing) | -> CONV_STACK_THIS() (core/conv.h) | yes (3/5)
render/skids.cpp | 0x3B2B0 | same | -> CONV_STACK_THIS() | yes (MATCH, 7/10)
frontend/widgets/C_vt_003AB5A8.cpp | 0xCD780 | a: cmp eax,0; cmovne eax,[esp+8]; byte store/reload | HAND-ASM note, #else _mm_movemask_ps | yes (MATCH)
net/C_vt_003AC6E8.cpp | 0xFF090 | a: mask via [esp+0xC], mov esi,[ebp+8]; andps [esi] | HAND-ASM note, #else _mm_andnot_ps | yes (MATCH)
physics/physics_002.cpp | 0x1292B0 | a: pointer spilled and reloaded at once into ESI, maxps/minps [esi]/[edi] | HAND-ASM note, #else _mm_min/max_ps | yes (MATCH)
profile/profile_001.cpp | 0x1BE60, 0x1B760 | a: MMX Min/Max (0x1BF64), duplicate of core/maths.h Min/Max | asm copies removed: `static __forceinline int MaxI(a,b){return Max(a,b);}` | yes (both MATCH, 28/33)
render/render_008.cpp | 0x38C00 | a: EBP frame w/o locals, XMM4-7 pinned, dec ecx/jnz | HAND-ASM note, #else intrinsic loop | yes (MATCH)
render/water.cpp | 0x40AE0 | a: lea edi reload after rep movsd, int-reg float moves | HAND-ASM note, #else C transpose | yes (MATCH)
vehicle/playercarrumble.cpp | 0x1205E0 (NM) | a: core Abs expanded (0x120635); inline_depth(0) | HAND-ASM note, #else Abs() | yes (16/22)

No (b) found: every intrinsic form tried produces different code (see rules). No ASM-FORCED annotations needed.

include/ (outside the task list, done because the port needs it): portable #else bodies under
#if defined(_M_IX86) for core/maths.h (13 helpers: Min Max Abs AbsInt Sin Cos Tan ATan2 MinF MaxF ClampF
Floor Sqrt; HAND-ASM header note), core/conv.h (CONV_STACK_THIS/ASM empty off x86), core/vec4.h (operator-,
Lerp), core/matrix.h (operator*, operator*=, TransformPoint, TransformDirection), core/ftoi.h,
audio/dspfilter.h (MinSS), render/radialblur.h (CosF), vehicle/collisionhull.h (Vec4Min/Max),
vehicle/debugdisplay.h. hud/hudmath.h MinInt/MaxInt: asm copies replaced by __forceinline wrappers of core
Min / Max(b,a) (hud_007 2/3, hud_010 2/7 identical per function). Portable branches syntax-checked with
the XDK cl (/Zs, wrapper TU: <xtl.h> then #undef _M_IX86, then the src file): 17 TUs clean.
Not wrapped: harness/common/xmmparam.h (harness only).

New matching rules (ltcg-matching.md "Inline asm: when and how"; RULES.md one line)
- VC 7.1 never emits MMX or cmov. fabsf/sinf/cosf/atan2f/sqrtf (XDK math.h float overloads, /Oi) are
  inline x87 but keep results on the x87 stack (fcomip, fused chains); _mm_min_ss stays in registers;
  abs() is cdq/xor/sub in registers. Evidence: research/esc18/intrinsic_forms.cpp (/FAs).
- In context: research/esc18/maths_intrinsics.h (core/maths.h with intrinsic bodies) drops app/boottask
  16/16 -> 2/16, render/C_vt_003AB368 -> 2/11, 0xFEFD0 and 0x7B6C0 -> differ. The asm helpers are the source.
- Hand-asm fingerprints: MMX/emms, cmovcc, mov reg,0 / cmp reg,0, immediate store-reload of a named operand,
  `mov edi, offset global; op [edi]`, EBP frame with no locals + dec/jnz loop, byte-register counters.
- To force a header helper inline where /Ob1 calls it out of line: a __forceinline wrapper that only calls
  the helper (0x1BE60: wrapper MATCH, direct `Max(` differs). Not under inline_depth(0): there the asm is
  spelled out in the body with a HAND-ASM note.
- `// FUNCTION:` must be directly followed by the signature (tools read the name from it); put
  `#if defined(_M_IX86)` above the annotation, not between it and the signature (math_001 dropped to 7/12
  until moved).

Split corrections: none.

Merge items for header owners
- net/C_vt_003AC6E8.cpp AbsVec (0xFF090) and math_001 AbsVec4 are one helper: move AbsVec into core/vec4.h as
  an `inline` (0xFF090 is its out-of-line copy) and drop AbsVec4. Check net TU placement first.
- render_008 TransformPointsSSE (0x38C00) is the out-of-line copy of vehicle/debugdisplay.h
  DebugTransformPoints: one inline in core/matrix.h, HEADER_INLINE in render_008 (already noted in the header).
- physics_002 ClampToBounds and collisionhull.h Vec4Min/Vec4Max, math_001 MaxZeroVec4: same maxps/minps helper
  shape; candidates for one core/vec4.h pair.
- audio/dspfilter.h MinSS == core MinF; render/radialblur.h CosF == core Cos; render2d_006 MinU could move
  to core/maths.h (unsigned cmova min, also the clamp idiom of 0x1C8510). Try as forceinline wrappers.
- core/ftoi.h FloatToInt belongs in core/maths.h (existing TODO).

symbols.csv rows: none new.
