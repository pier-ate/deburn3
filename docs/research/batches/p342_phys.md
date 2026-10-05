Batch p342_phys report (0 matched / 4 attempted / 4 assigned)

va | size | status | attempts | note
0x001820D0 | 0x3e1 | NONMATCHING | 4 | FxSpawnSteam. Convention (kind=EAX, byte "one", ret 0x28), flow, constants, callee set-up match in shape. Differs: 0.5 and 0.75 hoisted into XMM regs at entry (game loads from memory per use), frac->byte conversion in x87 (game: SSE then spill+fld), frame 0xd4 vs 0x114 (game keeps zeroA, dir and three range pairs in separate slots).
0x00127CC0 | 0x3f5 | NONMATCHING | 6 | PartBoxFromVerts. Matches up to and including the four y stores (loops, copies, clamps); the four x re-interpolations differ only in load order (game loads numerator z-c0.z first, we load the denominator first).
0x001298B0 | 0x44d | NONMATCHING | 5 | CPartFx::Func_1298B0. Flow, hand-expanded helpers, calls, audio tail follow the game; t arrives in XMM1 (game XMM3: the game's 1.0/0.0 clamp constants sit in XMM1/XMM2), frame 0xb4 vs 0xa4, clamp spill slots differ.
0x001824C0 | 0x45f | NONMATCHING | 3 | FxSpawnGlass. tbl=EAX, kind=ECX now match; same constant-hoist / x87 frac / frame-size diffs as 0x1820D0.
progress.py corona: 12/32 (unchanged matches); physics_002: 13/41 (unchanged).

New matching rules / findings
- #pragma inline_depth(0) also blocks __forceinline helpers (a static __forceinline helper was emitted as its own function and the harness mapped the FUNCTION address onto it). Put the FUNCTION annotation directly above the target and hand-expand helpers (macro) inside such a region.
- A bool param read as `mov al,[ebp+N]` (byte) means declare it bool; an int made `mov eax,[..]` here (FxSpawnSteam "one").
- A bool passed on to another bool param (zero -> AddSegment force) stays a raw dword push only if declared bool in the callee too.
- CVec4 copy to a field via `CVec4 t = src; dst = t;` (separate fresh local per copy) gives the int-moves + movaps pairs of 0x127CC0; reusing one local with `t = src` gives movaps loads instead.
- Constant hoisting (0.5 / 0.75 at function entry) is NOT explained by use counts: the game's function with the same literal counts keeps them in memory (unsolved; same family as esc17 notes).
- include/physics/corona.h had an #endif in the middle with later additions below it (outside the include guard); I moved the single #endif to the end of the file.

Split corrections: none. Extents looked right for all four.

Merge items for header owners
- include/physics/corona.h: added SFxSteamKind (0x38 stride, size checked), extern g_fxSteamKinds[] (0x3A3648), FxSpawnGlass decl; CHANGED existing FxSpawnSteam declaration: last two params int zero,int one -> bool zero,bool one (callers in src/physics/corona.cpp pass 0/1: fine; harness stand-in removed). Moved the guard's #endif to the file end.
- include/physics/partfx.h: added CPartFx::Func_1298B0(float t) and SPartVert/SPartVertRef/SPartBoxPts/PartBoxFromVerts (before #endif).
- harness/physics/corona.drv.cpp: removed the FxSpawnSteam stand-in (real body in src), defined g_fxSteamKinds[16] (escaped), added CallGlass helper. New harness/physics/corona.streak.cpp = CStreak::AddSegment stand-in (this=EAX,pos=EDX,ret 0x24). harness/physics/physics_002.standins.cpp: added CTrackAudio::Func_14DB50 stand-in; drv: CallBox + Func_1298B0 call.
- config/data: 0x003A3648 g_fxSteamKinds (.rdata table, stride 0x38) needs a data definition in ltcgfull (datadefs.py); 0x00478A48 is a pointer-first struct (vertex array) used by 0x127CC0's caller.

Proposed config/symbols.csv rows
0x001820D0,FxSpawnSteam,func,stdcall(kind=EAX),med,p342_phys,spawns steam puffs into a CStreak; ret 0x28
0x001824C0,FxSpawnGlass,func,stdcall(tbl=EAX;kind=ECX),med,p342_phys,spawns glass shard segments; ret 0x24; caller DoVehicleGlass 0x181130
0x00127CC0,PartBoxFromVerts,func,eax=box;edx=src,med,p342_phys,fits 12-point part box from 16 vertices (stride 0x20); returns box
0x001298B0,CPartFx::Func_1298B0,func,this on stack;t=XMM3;ret 4,med,p342_phys,opens flap parts 0/1 by t and plays creak
0x003A3648,g_fxSteamKinds,data,,med,p342_phys,steam/glass kind table stride 0x38 (stream index <<8 into fx+0x90, ranges)

Context-pack gaps (for ctxpack.py)
- tryfn.py prints the diff of every function in the TU that differs, not only the targets (output thousands of lines); a --only filter or summary mode is needed (I used a scratch filter build/agent_p342_phys/d.py).
- Pack did not say FxSpawnSteam already had a driver stand-in that must be deleted when the real body lands.
- Pack did not list that CTrackAudio::Func_14DB50 needs a stand-in in physics_002's harness (pack said stand-in exists in audio_015.callees.cpp, but that file only has a comment pointing at src).
- 0x1298B0's pose/model field names (+0x8F4, +0x8B4, +0x1010, +0x4B2, +0x2E4) are not in any struct; raw offsets used.
