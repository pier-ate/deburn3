p7_fe report

va | size | status | attempts | note
0x000C3C70 | 0x27 | MATCH | 1 | C_vt_003AB518::IsDone
0x000C3CA0 | 0x52 | MATCH | 8 | C_vt_003AB518::NextSprite (this=ESI); needed `if(!s[slot]) s[slot]=Alloc(); cur=s[slot];` merged form + `int tex=g_feTextureId` first
0x000C40C0 | 0xa2 | MATCH | 1 | FeCentreNodes(CFeNode*a /*eax*/, CFeNode*b /*ecx*/): function-local static half = g_fe_570418*0.5f; named CVec2 locals
0x000C3550 | 0xc2 | NONMATCHING | 4 | Slot0: final `value += step` is addss xmm0,[mem] in game, mine reloads into xmm1
0x000C3620 | 0xcc | NONMATCHING | 8 | Release: 2 register choices in the inlined root-block unlink tail (ecx reuse); rest identical
0x000F0E70 | 0x27 | MATCH | 1 | C_vt_003AB558::SetupDefault(items=ECX, list=EDX, width stack), this=ESI
0x000F1F90 | 0x29 | NONMATCHING | 6 | only RefreshItem width arrives XMM0 from my stand-in vs XMM5 in the game
0x000F1FC0 | 0x4f | NONMATCHING | 6 | same XMM5 issue + game pushes EDI before first branch
0x000F1320 | 0xe1 | NONMATCHING | 8 | MoveBar: frame now matches (sub esp,0x18) but constant/zero reg scheduling and anchor/pivot slot order differ

Matched 3 + 1 = 4 of 9 (C_vt_003AB518 3/5 in progress.py; C_vt_003AB558 1/4).

New matching rules
- Merged-branch form: `if (!arr[i]) arr[i] = Alloc(...); cur = arr[i];` yields the game's reload of arr[i] in the already-filled path; the `if/else` forms with `cur = s` reuse EAX (0xC3CA0).
- A stand-in leaf that only calls g_feClob gets this in ESI/EAX not ECX; to force this=ECX (e.g. CFeNode::FreeChildren) store (int)this first AND PIN_METHOD it (0xC3620).
- Alignment-mode frame without `and esp` (push ebp/mov ebp,esp/sub esp,0x18): needs the callee stand-in (SetupBar) to hold a named CVec2 local and >=2 noinline caller helpers with aligned CVec2 locals; an aligned local in HarnessEntry itself moved SetItemDisabled's bool param to the stack (0xF1320).
- Float param in XMM5 (RefreshItem 0xF1160): stand-ins with various live-float shapes always gave XMM0 or the stack; real body needed (see below).

Split corrections: none.

Merge items (include/frontend/widgetmgr.h, additions only)
- C_vt_003AB518: `void NextSprite();  // 0xC3CA0` and `void Func_C36F0(int arg);  // 0xC36F0 this=EAX, arg stack, ret 4`
- C_vt_003AB558: SetupDefault(CMenuItem*,CFeListPos*,float), SetItemDisabled(int,bool), SetFlags(bool,bool), MoveBar(float)
- Local externs (no header): g_fe_570418 (0x570418 float), g_fe_572148 (0x572148 float), g_fe_572168 (0x572168 float); 0x754800/0x7547FC are the guard/value of a function-local static in 0xC40C0.

Proposed symbols.csv rows
0x000C3CA0,C_vt_003AB518::NextSprite,function,custom(this=ESI),medium,p7_fe,steps through 32 cached sprites
0x000C40C0,FeCentreNodes,function,custom(eax=a;ecx=b),medium,p7_fe,centres two nodes around half of g_fe_570418
0x000F0E70,C_vt_003AB558::SetupDefault,function,custom(this=ESI;ecx=items;edx=list),medium,p7_fe,Setup(84;240;30;40)
0x000F1F90,C_vt_003AB558::SetItemDisabled,function,custom(this=EAX;edx=index;cl=disabled),medium,p7_fe,
0x000F1FC0,C_vt_003AB558::SetFlags,function,custom(this=ESI;al=a;cl=b),medium,p7_fe,
0x000F1320,C_vt_003AB558::MoveBar,function,custom(this=EAX;t stack),medium,p7_fe,highlight bar via SetupBar
0x00570418,g_fe_570418,data,float,low,p7_fe,screen half-width base used by 0xC40C0
0x00572148,g_fe_572148,data,float,low,p7_fe,
0x00572168,g_fe_572168,data,float,low,p7_fe,

Pack issues
- Pack listed 0xC36F0 (Func_C36F0) callee as not decompiled with no stand-in; I added one in harness/frontend/widgets/C_vt_003AB518.drv.cpp.
- RefreshItem 0xF1160 XMM5 width could not be reproduced by any stand-in (only the real body would); no existing stand-in does either.
- Item struct CMenuItem.enabled is at +4 (0xF1F90 stores !disabled); list ptr at widget+0xC is CFeListPos* (pos,count).
