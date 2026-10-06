Report p345_phys (4 assigned, 0 matched, 3 attempted, 1 not attempted)

va | size | status | attempts | note
0x0017EE00 | 0x487 | NONMATCHING | ~8 | CCoronaFx init, written as bool __stdcall FxInit17EE00(CCoronaFx*). Everything after the ambient-tint prelude matches instruction for instruction (only jump offsets differ). Prelude: game hoists 0.001 into xmm4, loads env dwords z,y,x,w and makes three CVec4 temporaries in a different store order; ours loads y,z,x and uses a memory constant.
0x00182CB0 | 0x487 | NONMATCHING | ~5 | FxBurst182CB0(dir=EAX, fx stack, pos, vel, rate, h, bool big), ret 0x18. Setup of the three random ranges (interleaved constant-vector products, k in xmm0) differs, frame 0x134 vs 0x144; loop structure/callee set-up as game.
0x0012FA40 | 0x497 | not-attempted | 0 | out of budget (4 big functions, ~70 calls). Pack has the convention (EAX,ECX + 11 stack dwords, ret 0x2c, CPartDyn member-ish with this=ECX, type=EAX); no code written.
0x0017FB10 | 0x4D4 | NONMATCHING | ~3 | FxSub17FB10 transcribed (3 TransformPoint+SpawnSparksAlongLine calls for m_215==1, else per-point loop). Register homes differ: game fx=EBX car=EDI from the stack at entry, frame 0xf4; ours car EAX / fx EDI, frame 0xd4.

TU progress.py corona: 12/35 matched (was 12/32, no regression).

New matching rules / observations
- Three CVec4 temporaries whose lanes are read once each (game copies an environment CVec4 three times, reading z from the first, y from the second, x from the third) are reproduced by a __forceinline helper returning the CVec4 by value and `FxEnvColour().z + FxEnvColour().y + FxEnvColour().x`; naming one copy instead gives a 4th copy. Declaring the lanes into separate floats first reorders the loads (y,z,x).
- Ten "-1 until first use" ints in one run (0x3F731C..0x3F7340) compile with -1 in EAX and 0 in ESI exactly like the game when written as `if (g_x[i] == -1) g_x[i] = 0;` in the game's order [0,4,5,6,7,9,8,1,2,3]; the zero stays in ESI because m_64584 = 0 shares it. Swapping the if/else arms of `0.001f < sum` into `!(0.001f < sum) {zero} else {compute}` reproduces the game's else-first layout.
- A stdcall function that takes (fx, car) both on the stack: LTCG swaps which one is loaded first unless CONV_STACK is used; with CONV_STACK both loaded from the stack but in the opposite order from the game.

Split corrections: none. (0x17EE00 region: Ghidra shows a bogus function start at 0x17F110 inside it; 0x17EE00 is one function 0x17EE00..0x17F287.)

Merge items (include/physics/corona.h additions, added already)
- bool __stdcall FxInit17EE00(CCoronaFx *fx);   // 0x17EE00
- void __stdcall FxBurst182CB0(const CVec4 *dir, CCoronaFx *fx, const CVec4 *pos, const CVec4 *vel, float rate, float h, bool big);  // 0x182CB0
- Existing decl of FxSub17FB10 kept unchanged; its harness stand-in in harness/physics/corona.drv.cpp was removed (real body now in src).
- New externs defined only in harness/physics/corona.drv.cpp (need real definitions via datadefs): int g_fxMemOff[10] (0x3F731C), float g_fxStamps[2][18][20] (0x5492F0), CRandom g_fxRng (0x60E2F0), float g_fxSparkAcc (0x41A530); also g_environment / g_hudTextures defined there.
- New stand-ins added to corona.drv.cpp: CTexDict::Find, CTrailPool::Clear, CSkidMgr::Init, CScrapeMgr::Init, CSparkPool::Add.
- Layout facts: CSparkPool stride in CCoronaFx is 0xE150 (sizeof(CSparkPool)=0xE130; 0x20 bytes padding); CCoronaFx +0x1890 = 4 sparks pools, +0x39DD0 = 6 CTrail (stride 0xF0, texture ptr at +0xEC in the CTrail padding), +0x90 = 24 sprite layers of 0x100 (views SFxLayer / SFxInitView in src/physics/corona.cpp), +0x64530 = ambient CVec4, +0x64558 = CRandom, +0x64560 = 3 list textures, +0x64578 is a float, +0x64588 = flag bytes.

Proposed symbols.csv rows
0x0017EE00,FxInit17EE00,function,stdcall,likely,p345_phys,CCoronaFx init: lists/pools/layers/sparks/trails reset and textures bound; fx on the stack ret 4
0x00182CB0,FxBurst182CB0,function,custom (dir=EAX; fx/pos/vel/rate/h/big on stack ret 0x18),likely,p345_phys,trail points and sparks along a segment
0x003F731C,g_fxMemOff,data,int[10] (-1 until first use),likely,p345_phys,0x3F731C..0x3F7340
0x005492F0,g_fxStamps,data,float[2][18][20] (one float per 0x50),likely,p345_phys,set to g_worldTime by FxInit17EE00 to 0x549E30
0x0060E2F0,g_fxRng,data,CRandom,likely,p345_phys,seeded 0xFD462907/0x02B9D6F8 by FxInit17EE00
0x0041A530,g_fxSparkAcc,data,float,likely,p345_phys,fractional spark count carried between FxBurst182CB0 calls

Context pack gaps
- Pack lists the ten -1 globals as "g_trailMemoryUsed+N?" with no decl; they are separate ints after g_trailMemoryUsed.
- Pack's "size 0x30b" / split Ghidra function 0x17F110 inside 0x17EE00 not flagged.
- tryfn.py printed the whole TU diff (not only the requested function); I used harness.py --show and parsed blocks.
