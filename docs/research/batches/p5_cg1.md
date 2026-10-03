Batch p5_cg1: 10 MATCH / 12 attempted / 12 assigned (harness MATCH = per-function evidence only)

va         | size | status       | attempts | note
0x001C1BF0 | 0x57 | MATCH        | 7  | CFeSpriteDef::SetupStyledText(float,float,float height,int style,text,scale,anchor,pivot,colour,font)
0x001C4EE0 | 0x57 | MATCH        | 1  | SetupStyledTextB, same shape with g_2dTextDrawB
0x001C1C50 | 0x59 | MATCH        | 1  | CFeSpriteDef::SetupCaptionText(float,float,float height,text,colour,anchor,pivot,font,int extra), draw = 0x1C23E0
0x001C4F40 | 0x59 | MATCH        | 1  | SetupCaptionTextB, draw = 0x1C5500
0x001B0EA0 | 0x5B | NONMATCHING  | 8  | CBoxCorners::Build: orig spills this (push ecx/esi/edi, no frame); ours gets EBP frame + and esp
0x001C1930 | 0x62 | MATCH        | 1  | Draw2DSprite -> 0x1C75C0 Draw2DFlatRects(rects EAX, colour ECX, origin, count)
0x001C15A0 | 0x65 | MATCH        | 1  | CFeNode::AddChildAt(pos EDI, size ESI, colour stack), this=EDX
0x001B0FE0 | 0x66 | MATCH        | 2  | TriangleNormal (cross of (b-a),(c-a), out-of-line Normalise)
0x001C1530 | 0x6A | MATCH        | 5  | CFeNode::AddChild() default child (0,0)/(1,1)/white, this=EDX
0x001B02B0 | 0x73 | MATCH        | 2  | CFixupHeader::Fixup (relocation of +0x20/+0x24 and the 16-byte records)
0x001B0C00 | 0x78 | NONMATCHING  | 8  | ClipTriangleToBox: stand-in 0x1B09C0 bounds land in XMM4/5 not XMM6/7; first return-0 block at the end
0x001C0FE0 | 0x80 | MATCH        | 1  | MeasureFontAdvance(font=EDI, text=EDX) -> XMM0 (sum of glyph advances * font->texSize.x)

Note: 0x1C1BF0 count: first attempts were spent finding the convention; the three siblings reused the final form.

NEW MATCHING RULES
- A callee that reads XMM2 which its caller passes straight through (SetupFontText: height=XMM2): declare the wrapper with two unused leading floats then the real float
  (`float u0, float u1, float height, ...`). LTCG gives the three floats XMM0/XMM1/XMM2 and the wrapper never touches XMM2. A lone float param
  (first or last) stays on the stack; an uninitialised local compiles to a garbage movss.
- The callers' set-up wrapper `textScale = CVec2(a,b)` temp gives the EBP frame (no `and esp`) seen in these wrappers: use a named CVec2 local, then
  `textScale = *(CFeTextScale *)&ts;` (a plain {x,y} struct local gives an esp-based frame).
- A stand-in that is a "real body" of an LTCG callee must keep its own sub-calls out of line: SetupFontText stand-in with MeasureFontText as
  `__declspec(noinline)` and CONV_STACK on the five stack args gives the original this=ESI font=EAX convention (convprobe SAME); the shared
  widget_standins.h FE_FONTTEXT version inlines the measure and comes out with 4 stack args, so wrappers calling it differ. Do NOT add an aligned
  escaping local to that stand-in (it moves this/ret to ret 0x18 and `and esp`).
- List pop/push (0x1C1530/0x1C15A0): `CFeBlock *u = kids.used; if (!u) block->next = u; else { block->next = u; u->prev = block; }` reproduces the diamond
  with both arms storing ECX; `block->next = kids.used; if (block->next) ...` and the variant with a literal 0 do not.
- Loop pair with identical bodies (0x1B02B0): write `if (flag) { if (i < count) do {..} while (i < count); return; } if (count > 0) do {..} while (i < count);`
  (flag != 0 first; the second test is a plain `> 0`). Ghidra's `if (flag == 0)` polarity gives swapped je/jne.
- inline_depth(0) around a function that calls an out-of-line header inline also stops Vec4Sub/Vec4Cross inlining: write those out with intrinsics.
- Function reading two slab bounds in XMM6/XMM7 (0x1B09C0): stand-in with the real body shape (side classify + lerp) gave XMM4/XMM5; not solved.

SPLIT CORRECTIONS
- none. (0x1B0C00's callee 0x1B09C0 is an undecompiled 0x232-byte polygon-vs-slab clipper in the same TU; 0x1C75C0 is Draw2DFlatRects in render2d_006.)

MERGE ITEMS (headers; additions only)
- include/frontend/feicons.h: CFeSpriteDef::SetupStyledText/SetupStyledTextB/SetupCaptionText/SetupCaptionTextB, DrawFeCaptionText (0x1C23E0), DrawFeCaptionTextB (0x1C5500).
- include/cg1/fenode.h: CFeNode::AddChild(), CFeNode::AddChildAt(pos,size,colour), MeasureFontAdvance, Draw2DFlatRects (0x1C75C0, should be defined in render2d_006 later).
- new include/cg1/math_001.h (CBoxBasis, CBoxCorners, TriangleNormal, CFixupHeader/CFixupRecord, CAabb, ClipPolyAxis decl, ClipTriangleToBox).
- harness: harness/cg1/render2d/render2d_005.drv.cpp now defines its own g_font, g_2dTextDraw(B) stubs, SetupFontText stand-in, Draw2DFlatRects stand-in, DrawFeCaptionText(B) stubs;
  new harness/cg1/math/math_001.drv.cpp (ClipPolyAxis stand-in, PIN_METHOD for Build).
- src/cg1/render2d/render2d_005.cpp includes render/eatrax.h (CFont). feicons.h/fenode.h line endings were normalised to LF by the edit script.

PROPOSED config/symbols.csv ROWS
0x001C0FE0,MeasureFontAdvance,func,"font=edi text=edx ret=xmm0",likely,p5_cg1,"render2d_005; sum of glyph advances * font scale"
0x001C1530,CFeNode_AddChild,func,"this=edx ret=eax",likely,p5_cg1,"render2d_005; default child node"
0x001C15A0,CFeNode_AddChildAt,func,"this=edx pos=edi size=esi colour=stack ret=eax ret4",likely,p5_cg1,"render2d_005"
0x001C1930,Draw2DSprite,func,"spr=stack",likely,p5_cg1,"render2d_005; coloured rectangle draw callback"
0x001C1BF0,CFeSpriteDef_SetupStyledText,func,"style=eax text=edx scale=edi this=stack height=xmm2 ret0x14",likely,p5_cg1,"render2d_005; g_2dTextDraw[style]"
0x001C1C50,CFeSpriteDef_SetupCaptionText,func,"text=eax colour=ecx this=stack height=xmm2 ret0x14",likely,p5_cg1,"render2d_005; draw 0x1C23E0"
0x001C4EE0,CFeSpriteDef_SetupStyledTextB,func,"style=eax text=edx scale=edi this=stack height=xmm2 ret0x14",likely,p5_cg1,"render2d_005; g_2dTextDrawB[style]"
0x001C4F40,CFeSpriteDef_SetupCaptionTextB,func,"text=eax colour=ecx this=stack height=xmm2 ret0x14",likely,p5_cg1,"render2d_005; draw 0x1C5500"
0x001B02B0,CFixupHeader_Fixup,func,"this=ecx",likely,p5_cg1,"math_001; offsets to pointers (+0x20,+0x24 and records)"
0x001B0C00,ClipTriangleToBox,func,"tri=eax out=edi box=esi ret=eax",likely,p5_cg1,"math_001; clip a triangle to an AABB on x,z,y"
0x001B0EA0,CBoxCorners_Build,func,"this=ecx box=stack ret4",likely,p5_cg1,"math_001; 8 corners of a parallelepiped"
0x001B0FE0,TriangleNormal,func,"a=eax b=ecx c=stack ret=esi-slot",likely,p5_cg1,"math_001; unit normal of a triangle"
0x001B09C0,ClipPolyAxis,func,"lo=xmm6 hi=xmm7 dst src n axis=stack",likely,p5_cg1,"math_001; polygon vs slab clip (not decompiled)"
0x001C75C0,Draw2DFlatRects,func,"rects=eax colour=ecx origin count=stack",likely,p5_cg1,"render2d_006; untextured rectangles"
0x001C23E0,DrawFeCaptionText,func,"spr ctx",guess,p5_cg1,"draw callback of SetupCaptionText"
0x001C5500,DrawFeCaptionTextB,func,"spr ctx",guess,p5_cg1,"draw callback of SetupCaptionTextB"

CONTEXT PACK GAPS
- Float params passed through in XMM2 (SetupFontText height) are not shown in the convention line of wrappers (regs[...] has no xmm entry); had to infer from the caller.
- The pack's "callees" for 0x1C75C0 was `?`; it is Draw2DFlatRects (twod.h declares only Draw2DRects 0x1C7430).
- Pack lists widget_standins.h FE_FONTTEXT as the SetupFontText stand-in but its convention differs from the original (4 stack args) when the measure call is inlined.
- convprobe `match` could not pick a target by an ambiguous substring (SetupCaptionText vs ...B); pass the full mangled name.
- tools/variants.py is slow (~30s per variant); output blocks in harness.py --show are printed BEFORE their target's header line (easy to misread).
