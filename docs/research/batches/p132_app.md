p132_app report
va | size | status | attempts | note
0x00014170 | 0x51 | MATCH | 3 | DrawDebugString (__fastcall dummy first param gives ret 0x10 + EDX text); callee 0x1C1250 stand-in needs PIN_FUNC (stdcall, font first)
0x00013B20 | 0x5d | MATCH | 1 | FillInvalidIds(int*): 30 explicit p[i]=-1 stores, index 2 skipped
0x00012400 | 0x76 | MATCH | 1 | OnlinePadAxis16Active (Value(16))
0x00012480 | 0x76 | MATCH | 1 | OnlinePadAxis18Active (Value(18))
0x00012500 | 0x76 | MATCH | 1 | OnlinePadAxis17Active (Value(17))
0x00011FB0 | 0x8e | MATCH | 1 | OnlinePadAxis14Latch(char *obj): Value(14) edge latch at obj+0x24C (null-checked)

New rules: CPad::Value(i) reads device->value at 0x44+4*i (0x7C=14, 0x84=16, 0x88=17, 0x8C=18).
Split corrections: none.
Merge items: added decls in include/app/boottask.h (OnlinePadAxis16/18/17Active, OnlinePadAxis14Latch).
symbols.csv rows:
0x00011FB0,OnlinePadAxis14Latch,func,"obj=ecx",likely,src/app/boottask.cpp,matched
0x00012400,OnlinePadAxis16Active,func,"",likely,src/app/boottask.cpp,matched
0x00012480,OnlinePadAxis18Active,func,"",likely,src/app/boottask.cpp,matched
0x00012500,OnlinePadAxis17Active,func,"",likely,src/app/boottask.cpp,matched
0x00013B20,FillInvalidIds,func,"p=eax",likely,src/app/app_001.cpp,matched
0x00014170,DrawDebugString,func,"text=edx ret 0x10",likely,src/app/app_002.cpp,matched
0x001C1250,DrawFontString,func,"stdcall ret 0x18 (font,text,a,b,size,pos)",guess,src/app/app_002.cpp,placeholder
Pack gaps: none notable (0x1C1250 had no decl; declared locally in app_002.cpp).
