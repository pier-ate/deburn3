p62_new report
va | size | status | attempts | note
0x0019DFD0 | 0x182 | NONMATCHING | 6 | CTrafficAxle::Follow. Frame 0x58 vs 0x48; game keeps q1 in BX and loads pooled 2.0 after the 4 point loads. Needs #pragma inline_depth(0) (Normalise/Length/Dot out of line) so Vec4Add/operator/ helpers can't be used; hand-expanded intrinsics. Permuter candidate.
0x000B4770 | 0x1b2 | not-compiling | 0 | FeStatsScreenStart(void*) __stdcall. src/online/online_003.cpp complete; driver harness/online/online_003.drv.cpp lacks the include defining CFont/CFontGlyph (stand-in SetupFontText copy from C_vt_003AB538.drv). Never compared.
0x0018AF90 | 0x1be | NONMATCHING | 8 | UpdateSparks(SSparkParticle*, float) __stdcall (caller 0x17F375 pushes 0x60E200 array, dt). Only XMM1/XMM2 numbering of pos/vel in the first step differs.
0x0007CD40 | 0x1ee | MATCH | 8 | FeProfileScreenStart(C_vt_003ABEF4*) this=ESI, returns bool. tools/progress.py not run (budget); TU is new, nothing else in it.

New rules
- A stand-in param that must land in EBX (not ESI/EDI): give it fewer uses than two other locals (use the locals 3x, the param 2x); one-param stand-ins default to ESI (ResetProfile 0x1B5C0).
- Rolled 3-iteration pointer-walk loop: char counter + do/while; heap bump written as `r = g_heap; g_heap += n; *row++ = r;` (screens_016).
- A function-local static with a dynamic initialiser inside a TU makes tryfn "symbol ambiguous" if its struct is local to the function (mangled ctor name contains the function name): define the struct at file scope.
- float param on the stack where LTCG chose XMM3: CONV_STACK(dt) in src (UpdateSparks).
- A `cat > file` with no heredoc in a chained shell command hangs and locks the file; the whole command ran in background.

Split corrections: none. 0x7CD40 class is C_vt_003ABEF4 (g_screenMgr+0x1810, 0x55ABA0) and shares its screen with screens_017's FeProfileNameEntered.

Merge items (new headers only, no existing declaration changed)
- include/frontend/screens_016.h (new): FeProfileScreenStart, SProfileScreenView.
- Needed (not added): declarations for FeStatsScreenStart / UpdateSparks are defined in src with no header (UpdateSparks, SSparkParticle, g_sparkKinds[0x41A560], g_sparkFlags[0x7547E0] live in src/world/world_002.cpp; g_feHelp 0x46889C in src/online/online_003.cpp).
- harness/frontend/screens/screens_016.drv.cpp uses screen_standins.h with SS_R7B.

symbols.csv rows
0x0007CD40,FeProfileScreenStart,func,esi=screen,likely,p62_new,C_vt_003ABEF4 (g_screenMgr+0x1810) start; MATCH
0x0018AF90,UpdateSparks,func,stdcall,likely,p62_new,spark particles (5 x 0x30) caller 0x17F375; NONMATCHING xmm regs
0x000B4770,FeStatsScreenStart,func,stdcall,likely,p62_new,stats screen start; caller 0x6E2E5; unverified
0x0019DFD0,CTrafficAxle::Follow,func,esi=this,likely,p62_new,NONMATCHING
0x0041A560,g_sparkKinds,data,int[3],likely,p62_new,0x17 0x18 0x19
0x007547E0,g_sparkFlags,data,char[3],likely,p62_new,
0x0046889C,g_feHelp,data,CFeHelpText,likely,p62_new,one help line (text, list pos/count)

Context pack gaps
- 0x7CD40's this type (C_vt_003ABEF4) and 0xB4770's SetupFontText arg meanings were not stated; found via caller address 0x55ABA0 = g_screenMgr+0x1810 and sibling C_vt_003AC0C0.cpp.
- Pack showed no callee decl/convention for 0x181A80 (11 stack args + EAX, ret 0x2C) and gave only 70 asm lines of 0xB4770.
