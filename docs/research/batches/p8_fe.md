Report p8_fe (Sonnet): 3/7 matched

va | size | status | attempts | note
0x000D0860 | 0x29 | NONMATCHING | 8 | wrapper of Func_D0890 (this=EBX). Game: text id in EDX, all four other args on stack, dead push ecx; ours puts two args in EAX/ECX. Tried text-id position x5, CONV_STACK a/b/c, leading dummy params, aligned HarnessEntry.
0x00072290 | 0x2d | MATCH | 1 | FormatOneString(const UTF16*const*arg, fmt, dst); SWStrArg {buf[30]; text}
0x000D2B90 | 0xa7 | NONMATCHING | 2 | only the lea order (dst/src) of the two Utf8ToUnicode calls differs; same known issue as hud_012 FormatInt
0x000D1930 | 0xba | MATCH | 2 | C_vt_003AB538::Func_D1930(float t) (selection bar slide; needs the REAL SetupBar as callee)
0x000D29C0 | 0xc8 | NONMATCHING | 7 | NewestSaveSlot(): semantics verified (index of newest non-empty slot); stack spill pattern/branch order differs
0x000D1830 | 0xf7 | MATCH | 4 | C_vt_003AB538::Func_D1830(bool flag,int index,float x)
0x000D2A90 | 0xf7 | NONMATCHING | 2 | same lea-order-only diff (3 numbers)

New matching rules
- Float-sum reassociation: `y = a + b + 15.0f + (float)i*32.0f` compiles to ((i*32+a)+b)+15; the game's order needs separate statements `y = a+b+15; y += (float)i*32;` (D1830, D1930).
- `int style = (flag != 0);` for a bool param gives `xor ecx,ecx ... test dl,dl ... setne cl`; `int style = flag;` gives movzx.
- CFeSpriteSetup::SetupBar (0xFB810) stand-in: use the real body (#include src/net/net_005.cpp + define g_barHeight, DrawFeBar). A pinned stand-in puts width on the stack / swaps anchor and pivot regs (harness/frontend/widgets/C_vt_003AB558.drv.cpp stand-in is wrong the same way: probably the real cause of MoveBar's "anchor/pivot swapped" NONMATCHING).
- Number->WStrFormat argument pattern (sprintf "%u" -> Utf8ToUnicode(buf,tmp,30); struct {UTF16 buf[30]; const UTF16* text;}, arg = text ? text : buf) appears in 0xD2A90/0xD2B90 and hud_012; the lea order in the Utf8ToUnicode call is unreproducible with the usual stand-ins.
- 0xD29C0 is "newest save slot" (flags = profile.empty at +0x49B, stamps = profile.timestamp); equivalent to a find-newest loop but no loop/array/struct variant reproduced the spills.

Split corrections: none.

Merge items (include/frontend/widgetmgr.h, class C_vt_003AB538, declarations ADDED after Func_D0890):
  void Func_D0860(int textId, int a, int b, bool flag, int c);   // 0xD0860 this=EBX, textId=EDX
  void Func_D1830(bool flag, int index, float x);                 // 0xD1830 this=EAX, flag=DL, index=EDI, x stack
  void Func_D1930(float t);                                       // 0xD1930 this=EAX
Fields of C_vt_003AB538 are reached with Raw<T>(off) (opaque m_data): +0x0C ushort cur, +0x10+i*8 {text ptr, bool highlighted}, +0x38+i*4 CFeSpriteDef*, +0x4C bar sprite, +0x64 float, +0x6C bool, +0x88 CVec2* (list pos; y at +4), +0xF4 float. MERGE ITEM: name these.
New files: src/frontend/widgets/C_vt_003AB538.cpp, src/frontend/screens/C_vt_003AC044.cpp, harness/frontend/widgets/C_vt_003AB538.{drv,wstring}.cpp, harness/frontend/screens/C_vt_003AC044.{drv,wstring}.cpp.
New draw callback decl (local to the TU): void DrawFeMenuText(CFeSpriteDef*, void*); // 0xF29B0 (not decompiled)

symbols.csv rows
0x000D0860,C_vt_003AB538::Func_D0860,function,custom,likely,p8_fe,"this=EBX textId=EDX +4 stack; Func_D0890 with a text-bank string"
0x000D1830,C_vt_003AB538::Func_D1830,function,custom,likely,p8_fe,"this=EAX flag=DL index=EDI x stack; lays out item label"
0x000D1930,C_vt_003AB538::Func_D1930,function,custom,likely,p8_fe,"this=EAX t stack; positions selection bar"
0x000D29C0,NewestSaveSlot,function,cdecl,likely,p8_fe,"index of newest non-empty save slot"
0x000D2A90,FormatThreeNumbers,function,custom,likely,p8_fe,"a=EAX; dst,fmt,b,c stack"
0x000D2B90,FormatTwoNumbers,function,custom,likely,p8_fe,"a=EAX; dst,fmt,b stack"
0x00072290,FormatOneString,function,custom,likely,p8_fe,"arg=EAX fmt=ECX dst=EDX"
0x000F29B0,DrawFeMenuText,function,cdecl,low,p8_fe,"draw callback of the 0xD1830 menu text sprites"
0x00571098,g_fe_571098,data,float,low,p8_fe,"TU-local 640.0 (XCU init 0x2ABEB0), bar start"
0x00571118,g_fe_571118,data,float,low,p8_fe,"TU-local = [0x5710C0]*40+4 (XCU init 0x2AC2F0), bar slide"

Context pack gaps
- Pack gave no hint that SetupBar's existing stand-in (C_vt_003AB558.drv.cpp) has the wrong convention; convprobe match flagged it only when run.
- The harness diff header line follows (not precedes) each function's diff block.
- 0x571098/0x571118 are TU-local XCU statics, not header constants; the pack lists them only as "?".
- variants.py can fail with FileNotFoundError (temp file removal) when another job runs; just rerun.
