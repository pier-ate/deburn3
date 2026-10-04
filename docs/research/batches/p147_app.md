Batch p147_app report

va | size | status | attempts | note
0x00014760 | 0xfc  | MATCH | 3 | CFeLoader::Reset (virtual slot 0 of 0x3A9E7C), src/app/feloadtask.cpp
0x000151D0 | 0x105 | NONMATCHING | ~9 (over budget by variants) | CFeLoader::StreamReady; only diff: pointer stores at +0x26C/+0x270/+0x274 (game: size load first, read=base, end=base+size, then reload read for write; ours hoists write before end store)
0x00012930 | 0x187 | MATCH | 3 | CBootTask::UpdateFade(SBootFadeA *a /*EAX*/, SBootFadeB *b /*stack*/), this=ESI, ret 4
0x00012790 | 0x196 | NONMATCHING | 7 | CBootTask::Start (virtual slot 1); only diff: `return false` (raceStartDelay > 0) block is at the very end in the game, inline here; float hoist order matches

New matching rules
- Float constants: when the game's hoist order is "xorps xmm0 first, 5.0 into xmm1" write the zero store (m_228) before the 5.0 store (m_22c) in the source; store order in asm stays 22c,228 (R8b/permutation of source order).
- `comiss` orientation: `if (x > 0) {A} else B` vs `if (x <= 0) B else A` give different compare operand order; the game's `movss xmm0,[m]; comiss xmm0,xmm1(0); jbe else` is `x > 0.0f`, and `comiss 1.0,[m]; jbe` is `1.0f > x`.
- Two-case state dispatches (`sub eax,edx; je X; sub eax,2; jne end; <case 2 block>; jmp end; X: <case 0 block>`) are `switch` with ascending case labels, not if/else-if.
- A stand-in with this=EDI, heap=EAX, flags=ECX (CXmvMovie::Open): `int t = g_shift << flags;` first (flags as shift count -> ECX), then use `t` and `this` after two g_fp() calls.
- A member struct memset via inline rep stos reloads the size global only if the global's address escapes in the driver (harness_escape).

Split corrections: none.

Merge items (headers; additions / signature fixes)
- include/cg1/xmvmovie.h: CXmvMovie::Open parameters reordered to (heap, flags, const char *file, float frameTime) (the game pushes the file last-pushed = first stack param; frame time 0x3d08ab86 = 1/29.97). Updated src/cg1/movie/moviectl.cpp definition, harness/cg1/movie/moviectl.drv.cpp call, and harness/app/feloadtask.drv.cpp stand-in. moviectl progress unchanged (2/3).
- include/app/feloader.h: added `void Reset();` (0x14760) to CFeLoader.
- include/app/feloadtask.h: added externs g_feMovieNames (0x383600), g_feMovieSizes (0x383C18), g_feMovieName (0x420C64), g_feStreamBytes (0x3FA62C), g_feMovieGroup (0x3C8388), g_feMovieCfg (0x3C8384).
- include/app/boottask.h: forward decls SBootFadeA/B, CBootTask::UpdateFade (0x12930), extern int g_bootKeepView (0x4A1C70).
- New harness file harness/app/feloadtask.valuedb.cpp (includes the real ValueDB registry stand-in from harness/audio/vehicleaudio.valuedb.cpp; it also supplies sprintf and g_valueDB for feloadtask).
- harness/app/boottask.drv.cpp: removed the CBootTask::Start stand-in (now real), StartRace stand-in now pinned this=ECX with clobbers.

Proposed symbols.csv rows
0x00014760,CFeLoader::Reset,function,thiscall,medium,p147_app,virtual slot 0 of 0x3A9E7C; resets the loader state and registers the movie Gain value
0x000151D0,CFeLoader::StreamReady,function,custom(esi=this),medium,p147_app,opens the current movie file one step per call
0x00012930,CBootTask::UpdateFade,function,custom(eax=a;esi=this;stack=b;ret 4),medium,p147_app,boot screen fade level 0..1 from pad axis 0
0x00012790,CBootTask::Start,function,thiscall,medium,p147_app,virtual slot 1 of 0x3A9154
0x004A1C70,g_bootKeepView,data,int,low,p147_app,non-zero keeps the camera preset in CBootTask::Start
0x004A1C7B,s_feMovieGainRegistered,data,bool,low,p147_app,static flag in CFeLoader::Reset
0x003C8384,g_feMovieCfg,data,const char *,high,p147_app,"../export/ValueDB/Sound/Movie.cfg"
0x003C8388,g_feMovieGroup,data,const char *,high,p147_app,"Sound/Front End"
0x00383600,g_feMovieNames,data,const char *[],medium,p147_app,sprintf formats of movie file names
0x00383C18,g_feMovieSizes,data,int[],low,p147_app,per-movie height/size table read on both PAL and NTSC paths
0x00420C64,g_feMovieName,data,char[],medium,p147_app,formatted movie file name
0x003FA62C,g_feStreamBytes,data,unsigned,low,p147_app,size of the loader's packet buffer

Context pack notes
- Pack listed 0x12930's convention without naming the args: eax = racer+0x10 (A, +0x40 -> src with count at +0xC), stack = racer+0x90 (B); caller 0x12ac0 has `mov edi,[0x73a1a8]; lea ebx,[edi+0x10]; add edi,0x90`.
- Pack's CXmvMovie::Open signature had float/file swapped vs the original push order.
- 0x12790/0x12930 fields lie inside CBootTask's m_sub range (0x1D0..0x244): header's CBootSub size 0x74 is wrong or the "sub" is smaller; used a cpp-local view struct.
- CMenuFlow::m_968 is private; accessed via pointer cast.
