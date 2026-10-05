Batch p314_audi report

va | size | status | attempts | note
0x00150E80 | 0x435 | NONMATCHING | 3 | CTrackAudio::Func_150E80(bool active), this+active on stack, ret 8. Structure, calls, block order, constants match. Differs only in the zero-register: game hoists EBX=0 after the numLocal test (cmp byte [..],bl; mov byte [..],bl; null tests as cmp r,bl; edi=6) where ours hoists EBX=1 at entry and uses imm/test forms. Same cause as 0x14DB50/0x14D8A0. char vs bool flags: identical code.
0x00147800 | 0x4AE (batch said 0x4DC) | NONMATCHING | 5 | AssignAmbientSlot. Float/x87 maths, rand step, switch + jump table (cases 1..11) match. Differs: game keeps zero in EDI (byte zero stores are imm), ours in EBX (bl stores); frame 0x18 (game) vs 0x1c (ours: extra 8-byte CgsID temp). Id passed to FindSound as {lo,hi} dword pair matches the stores.
0x0013EA20 | 0x4BB (batch said 0x518; jump tables 0x13EEDC-0x13EF37 follow) | NONMATCHING | 2 | CAudioGame::Func_13EA20(), this on the stack, ret 4 (staged prepare state machine on m_04, stages 1..11, 23/24 = ready). Jump table, stage order, calls, ret match; frame 0x84 vs 0x88, game hoists edi=11, string buffer layout differs.
0x00146530 | 0x531 | not-attempted | 0 | AmbientSlotUpdate: budget (70 tool calls) ran out after the three above. Notes: real signature is (CAmbientVoice *v, float level, const CVec4 *A=[ebp+0x10], const CVec4 *B=[ebp+0x14], const CVec4 *C=[ebp+0x18], const CVec4 *D=[ebp+0x1c], float dist=[ebp+0x20]); existing decl audio014.h:94 has void*/int types, [ebp+0x20] is a float. Body: kind byte v+4 (0 = free, 1 = playing with voice v+0), timer v+6 (0x3c), CSoundParams ctor out-of-line (0x1CD180), "cardry1"/"bstpsl0%i"/"bstpss0%i"/"bstpss01" sounds, 2x CVec4 NormaliseFast + Dot (0x13C60), x87 fabs, rand()%4+1, sprintf, PlayVoice 0x1CD8D0 result stored to *[ebp+8]. and esp,-16 frame.

New matching rules
- A flag byte tested as `if (b)` loads AL and `test al,al` for char AND bool; the game's `cmp byte [m], bl` form only appears when a zero constant register (bl) was hoisted: it is the same unsolved zero-hoist cause as 0x14DB50 (entry-block `cmp reg,1` makes VC hoist 1 instead).
- Passing a CgsID by pointer to FindSound(const CgsID*) from a __int64 local pads the frame; keeping the id in a `struct { unsigned lo, hi; }` local and casting the pointer gives the game's two-dword stores and 4-aligned slot (0x147800).
- A 12-char sprintf buffer next to an 8-byte id: name[16] reproduces the game's slot layout (id at +0, name at +8) in 0x147800.
- CgsID constants passed by address into .rdata (0x39C770/0x39C778) are `static const CgsID` values {lo=0xCF400000,hi=0xBEADEA07}, {0x315C0000, 0xB8C9123D}.

Split corrections
- none (0x147800 ends 0x147CAE, jump table 0x147CB0-0x147CDB; 0x13EA20 ends 0x13EEDB, tables 0x13EEDC-0x13EF37).

Merge items for header owners (additions only)
- include/audio/audiogame.h: CAudioGame1150::Func_14B600() (0x14B600, this on stack, ret 4); CAudioGame::Func_13EA20() (0x13EA20).
- include/audio/musicplayer.h: CMusicPlayer::Func_153BE0(int) (0x153BE0, this=EAX, ret 4).
- src/audio/C_vt_003AD188.cpp local struct CAmbientSlots gained Reset() (0x145F00); the TODO(merge) about audio014.h still applies.
- audio014.h:94 AmbientSlotUpdate prototype should become (CAmbientVoice*, float, const CVec4*x4, float) when 0x146530 is decompiled.
- Harness files touched: harness/audio/audio_015.callees.cpp (removed Func_150E80 stand-in, now defined in src), harness/audio/audio_014.p290.cpp (removed AssignAmbientSlot stand-in, now defined in src); new harness/audio/audio_015.p314.cpp, audio_015.sprintf.nogl.cpp, C_vt_003AD188.p314.cpp; C_vt_003AD188.release.cpp got CAmbientSlots::Reset; C_vt_003AD188.drv.cpp calls Func_13EA20.
- src/audio/audio_015.cpp now includes cg1/audioengine.h, app/feloadtask.h, stdio.h.

Proposed config/symbols.csv rows
0x00150E80,CTrackAudio::Func_150E80,func,this=stack active=stack ret8,nonmatching,src/audio/audio_015.cpp,fades and restarts the two crash streams (p314_audi)
0x00147800,AssignAmbientSlot,func,driver=eax carId=ecx racer=edx slot=esi,nonmatching,src/audio/audio_014.cpp,hands a traffic car to an ambient slot; switch on the car type (p314_audi)
0x0013EA20,CAudioGame::Func_13EA20,func,this=stack ret4,nonmatching,src/audio/C_vt_003AD188.cpp,staged audio prepare state machine (m_04 1..11; CB3World::Prepare) (p314_audi)
0x0039C770,kSqueakSoundA,data,,medium,p314_audi,CgsID constant for the squeak sound (case 7 of AssignAmbientSlot)
0x0039C778,kSqueakSoundB,data,,medium,p314_audi,CgsID constant for the rails sound (case 7 of AssignAmbientSlot)

Context pack corrections
- Batch listed sizes 0x4dc / 0x518 for 0x147800 / 0x13EA20; real ends are 0x147cae / 0x13eedb (pack note already said so).
- 0x13EA20: the pack lists no `this` (shows "stack[+4]" only); it is a member with this=0x40E120 on the stack (CAudioGame). Callee 0x153BE0 shows 3 stack slots but only one arg (push 5) is passed.
- The pack's tryfn run prints every function of the TU; build/agent_p314_audi/t.sh filters one target's block.
- Pack did not say that CAmbientSlots in C_vt_003AD188.cpp is a local stub struct (audio014.h cannot be included there).
