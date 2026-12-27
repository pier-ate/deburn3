# Matching notes: src/audio/trackaudio.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float g_k39CC00    = 0.85f;`
0x0039CC00 (q37x: the copy all code reads)

`extern const float g_k39D074    = 0.42f;`
0x0039D074 (q37x: the copy all code reads; from ambientreset.cpp)

The file's own values (q37x: in front of the code, as their texts stand behind those of the functions in the game).

`const char *g_soundCrashCfg = "../export/ValueDB/Sound/Crash.cfg";`
0x003EC328 (q27x: nothing reads it)

(q27x) Groups of crash sound tunables; nothing reads these 22, the code names its groups itself.

`const char *g_soundCrashStreamGroup = "Sound/Crash Stream/";`
0x003EC3C4 (q27x: nothing reads it)

`float g_crashSoundTuning[14] = {`
0x003EC3CC (q27x: nothing reads them)

`float g_audio3EC420 = 1.0f;`
0x003EC420 (q27x: nothing reads it)

## 0x0014A6B0 CTrackAudio::Jitter

FUNCTION: 0x0014a6b0
A random factor around 1: 1 +- amount (this=EAX; the generator is the alarm picker's).
esc147: the generator is stepped through an `int *`, not the named members. The code is the same, but
LTCG's summary of a store through a plain pointer is "may write any escaped object", so every caller
reloads params.m_sound from its slot after the call (the game's `mov reg,[esp+N]` before the
sample-rate fild); member stores are field-typed and let the callers keep the sound in a register.

b3x: 0x14A6F0 reads 0x54F46C (the scale of CRandom::Float, compiled in hudboostbar.cpp), not this file's krRandomIntToUnit

## 0x0014A710 CAudioGame1150::Func_14A710

FUNCTION: 0x0014a710 (MATCH l1a 96 -> 0 in 12 builds: the source order read off the game's register chains. The allocator met the
stores in source order and gave each constant the lowest free XMM register; the scheduler interleaved the chains afterwards. So the
constants that pass through one register stand in that order in the source, and the group order follows from which registers were
busy (0x5AC .. 0x5E4 around the first 1.0 / 0.8 / 0.5 / 1.2, 0x610 before 0x5F8, 0x680 before 0x684). i1a unchanged: about 1,000 store orders climbed in a cut-down file from ascending offsets
end level with this order and with other registers; h11a no change, 9 forms (member / array / setter stores: only the statement order counts); h6a unchanged: the stores written in the game's exact order 196, with literals or with named constants
alike. f42n 185 -> 96 (stmtsweep x3, 667 = 667 insns, all eight pooled constants now hoisted to the entry like the game's): stores 0x5AC/0x5E4/0x5A8/0x610 moved after 0x1B8, then 0x600 after 0x598, 0x628 after 0x618; the emitted store order is the scheduler's value grouping, in neither form the game's; 185;w49af re-read, no change: the cause is the scheduler grouping same-value stores (ours emits [esi+0x5ac] and [esi+0x5e4] back to back from one XMM0 load, the game keeps source order and CSEs each constant across the stores in between, rotating XMM4/5/1/7), not the source statement order; f23a: what differs is the XMM home of each constant, not the code: the heavy constants agree (1.0 XMM0, 0.8 XMM1, 1.2 XMM2, 0.5 then 1000 XMM3, 1.1 then 500 XMM4, 0.0 XMM5, 0.7 XMM6, 0.75 XMM7 = most uses first, lowest free register), but the game gives the one- to three-use constants of the first 24 stores rotating registers (4,5,4,7,0,7,4,5,0,6,7,4,5,0,2,6,7,4,5) and reloads 100 / 1.3 / 0.2 / 800 / 0.3 per use, where ours puts them all in XMM0 and shares 100 and 99; with every constant in XMM0 our scheduler then groups the stores by value, the game's stay in source order; tried f23a (build/agent_f23a): AssignRef on all 133 float stores (stores in source order, loads still XMM0: 199), a void reference setter (185), docs/research/batches/f23a.md; all stores, the 8 RegisterFloat calls and their arguments are in the original order, but the game hoists eight pooled constants (0.4 0.6 0.8 100 0.015 1.3 0.02 0.5) into XMM4/5/1/7/0/6/2/3 up front and reuses registers, ours reloads XMM0 per store and numbers the registers differently; tried: straight store list, eight named const-float locals (identical output))
Loads the track-audio block's tuning defaults (cue distances, volumes, pitch windows) and registers
the Max/Min Impulse and Volume values of eight cue groups with the value database (this=EAX).

## 0x0014B3D0 CAudioGame1150::Init

FUNCTION: 0x0014b3d0 (w8b MATCH: the 0x53C store after 0x554 (found by moving each constant store through the list, build/agent_w8b/gen1.py: 15.0 is then one of the three entry-hoisted constants, as in the game); history of the earlier NONMATCHING attempts: float store/load schedule of the 0x528-0x574 block and the 0x514/0x518 zero; the game's emitted order as source gives one XMM0 for all constants, the source here (pairs +4 then +0 per 16-byte group) gives the game's XMM0/XMM2/XMM3 rotation but a different schedule; the game zeroes 0x514/0x518 with its own xor eax,eax, ours BL/EBX; tried: Fld<void *> pair, inline Clear(), struct-copy zero, __int64 zero, memset 8 (gives the xor eax but a lea ecx base), offset-sorted, column-first orders; suspect: the 0x528 block is 5 x 16-byte records initialised by an inline ctor/helper, and 0x514 a late-expanded memset; best score 35; esc586 23 -> 13: the second half of the 0x528 block stored 528, 538, 548, 550, 530, 540 (permuter swap_adjacent + a one-move search, build/agent_esc586/gen14.py); left: the own xor eax for 0x514/0x518 (float 0.0f pair 65, chained 20) and the 0x530/0x538/0x540/0x550 XMM rotation; w2d 13 -> 2: the 0x514/0x518 zero as the 8-byte `char` loop gives the game's own xor eax, plus the 0x544 store moved and 0x530/0x538 swapped)
Sets the track audio block to its start-up state: clears the voices and flags, loads the default
distances/volumes of the cue windows and the replay listener gain (this=ESI).

`for (int k = 0; k < 8; k++)`
esc222: the 8-byte loop clear (unrolled to two dword stores with its own xor)

`Fld < float > (this, 0x53C) = 15.0f;`
w8b: after 0x554 the entry-hoisted constants are 55 / 15 / 0.6 as in the game (2 -> MATCH)

`Fld < float > (this, 0x544) = 5.5f;`
w2d (permuter): after 0x554, 6 -> 4

## 0x0014B600 CAudioGame1150::Func_14B600

FUNCTION: 0x0014b600 Func_14B600
(esc382 MATCH: the driver's CFeStreamVoice::Open stand-in replaced by the real 0x1CB6C0 body, with
convention-shaped stand-ins for its own callees 0x1CB5B0/0x1CBB50/0x1CBBC0 (this=ESI) and 0x1CBD50
(harness/audio/trackaudio.p314.cpp): Open then takes c in EDI and this in EAX as in the game. History:
(was 97.4%: the game's FindSound takes id in EBX (`push eax; mov ebx,&id; ...; xor ebx,ebx`), so after Func_14C4E0 the game zeroes EAX for the bool stores; our link passes FindSound's id on the stack and keeps zero in EBX; MakeSoundPath's name arrives in ESI in the game (stack in ours); the first 0x520/0x524 seed pair is stored high word first in the game (ours: the u64 store, low first); tried for MakeSoundPath: stand-in with dir/ext/out/p4 pinned to the stack, no change; esc375 150 -> 8: FindSound now takes id in EBX (0x14E960's CueStart wrapper, esc57); the game keeps BOTH seed pairs (the first is a dead store): the first pair through an `int *seed` pointer (high word first), the second through Fld, so MSVC can't see one address and keeps it (both through seed: 71, u64 store: dropped); 0x514/0x518 is an 8-byte loop clear (esc222: its own `xor edx,edx`); left: the bool-store zero `xor eax,eax` scheduled one pair earlier than the game, and `xor edi,edi` vs ours ESI before the 0x1CB6C0 call; best score 8; esc381 8 -> 1: the second seed pair through its own `int *seed2 = &t->m_randA` (members, Fld<unsigned>, an unsigned first pointer, t->m_randA as the first pointer: all 8; first pair through the members: 87). Left: CFeStreamVoice::Open's c (the last `0`) is EDI in the game, ESI in our stand-in (standinaudit DIFF:regs; harness/audio/trackaudio.p314.cpp): a real-shaped stand-in body put c on the stack (30), path kept live to the end 2; the real body passes c on in EAX to 0x1CBD50 and pushes it to 0x1CBBC0, so copying it with those callees is the next step; best score 1)
The track audio load step (g_trackAudio, polled until it returns true). State (+0x00) 1/0x17/0x18 loads
the prop bank into +0x880 ("sound\crashmod.awd" in a replay, else MakeSoundPath("g_crsh04")), registers the
prop impulse/volume values from "Sound/Tracks/<track>.cfg", finds the track sounds, resets the voices,
the six loops and the crash stream (+0x884, "tracks\crash%d.rws"); state 2 opens the road-rage/crash-mode
stream (+0x888) for mode type 6 or sub-type 3..5; state 3 waits for it. Other states return true.

esc381: the second pair through its own pointer as well (8 -> 1: the bool-store zero then
comes after it as in the game); through Fld/the members it stays 8.

## 0x0014C4E0 CTrackAudio::Func_14C4E0

esc215: assigned whole, then the translation row (no row-by-row copy from a temporary: that loads
all three rows before storing them).

esc66 (esc44 wrapper): called straight from Update's aligned body, CLayeredLoop::Update 0x152290's callee
CLayeredLoop::Start 0x152330 lost EBX in the final link (tools/ebxhunt.py).

## 0x0014CEC0 CAudioGame1150::Release

Calls Func_150D40 (this=EBX) through a wrapper that holds no aligned object, so the callers' aligned
frames do not re-home its EBX `this` on the stack (esc44).

## 0x0014D0F0 CTrackCar::Func_14D0F0

FUNCTION: 0x0014d0f0 (matches with the ddc src/drivers (esc239); earlier notes: the game copies m_speed through XMM0 (movss) where ours uses an EDX int copy, which then swaps ECX/EDX in the later m_racer reloads; tried: no pin, CONV_STACK(ta), level/scale locals, m_life read first (64->40), helper SetTrackLoop, level*scale, level hoisted to the top; esc215: SetTrackLoop store orders value/volume/pos/pad34 (70), same with the life local (43), 0x14E7D0's order value/pad34/volume/pos without the life local (64); suspect: the original level value crosses something (a branch or a float use) that keeps it in XMM; best score 40)

## 0x0014D2C0 CTrackAudio::Func_14D2C0

Two calls (the compiler merges their tails), not one call with a ?: argument (62 -> 2).

## 0x0014DDF0 CTrackAudio::Func_14DDF0

FUNCTION: 0x0014ddf0
h2h 272 -> MATCH: each case stores params.m_volume itself (the draft's `volume = -1` local took XMM0 from t; an
unknown id keeps the constructor's -1), the fade is one inline over a window record, the cone test goes through an
inline member call (the position pointer in EAX), and the distance is m_maxDistance, not m_minDistance.
Starts the rock-slide / crash scrape cue of the car's body-part sound record: its 64-bit sound-class id
picks the id table (indexed by the state byte +0x8C1) and the fade window (+0x730..+0x7AC) that gives the
volume (this=EAX, car on the stack, t=XMM0, ret 4). Plays at the car, jittered pitch; in a replay only where a
local racer's listener faces the car, farther and quieter.

## 0x0014E510 CTrackAudio::Func_14E510

FUNCTION: 0x0014e510
History (esc215 145 -> 122:pos now arrives in EAX as in the game (pos read into params first, record read as c->recs[idx].field with no rec pointer, id first, generator stepped through `int *seed` as in Jitter); left: ours keeps zero in EBX (push ebx) where the game uses EDX, the game loads the id into EDI/EAX early and stores it after the params zeros (ours loads/stores half by half), 1.0f hoisted in XMM4, the m_randB store after the fild; tried: id after the early returns (137), a rec reference (139), fmul order g_breakerRandScale/[+0x7B0] swapped in source (no change: the compiler picks it); earlier: decl order (idx,pos), m_pos struct copy, px/py/pz locals, id as two dwords; best score 122; now 88. esc374: the zero in EBX is the FindSound stand-in's fault: standinaudit DIFF:regs, ours id=EDI (game EBX, the caller's `push ebx; lea ebx,[esp+0x20]` around the call), so the caller keeps its zero in EBX and tests the result with `cmp eax,ebx`. Tried in the driver stand-in: a pre-loop `g_coreSink = (int)id` (88), extra after-loop uses of f (93, flags into ECX); in the source, `CSound *sound` local for the null test (88). Next: a FindSound stand-in with id=EBX for all three callers 0x14B600/0x14DDF0/0x14E510. esc375 88 -> 6: the real cause was 0x14E960's own CVec4 pos (esc57: an aligned object takes EBX from every function below it, so the shared FindSound body took id on the stack and the own body put it in EDI): 0x14E960 calls this through the CueStart forceinline wrapper (FindSound now this=EAX, id=EBX, flags pushed, ret 4 as in the game), and CONV_STACK_THIS() here keeps the game's this-on-the-stack that the R11-limited call gave; then `float r = (float)(unsigned)m_randA * g_breakerRandScale;` as a local gives the game's fmul order (8 -> 6). Left: the m_randA store one instruction after the level fmul in the game; tried (all 6): Jitter's `int *seed` step, the rand step split around the level statement, an `int ra` local stored after level; `(m7B0 * level)` grouping 46; writing g_breakerRandScale in the driver: no change; esc378 (all 6): level computed after the rand step, the step as one expression `(a << 16) + ((a >> 16) + b)` (before or after level), ClampF inlined into level; best score 6; esc381 MATCH: level is maths.h's inline LerpF (its two-statement body; the hand split `level = (b - a) * frac; level += a;` matches too), which sinks the m_randA store below the fmul; tried with no gain: `a + (b - a) * frac`, a `t = ClampF(..)` local)
Starts a cue's one-shot voice once its window has opened: ramps the level along the window, picks a
random detune and plays it with fixed mix levels (this on the stack, pos=EAX, idx=ECX, ret 0xC).

esc381: maths.h's LerpF (`d = (b - a) * t; return d + a;`, two statements) lets the m_randA store
sink below the x87 fmul as in the game; the one-expression `(b - a) * frac + a` stores it first.

esc375: the random scale as its own local gives the game's fmul order (scale, then [+0x7B0]).

## 0x0014E780 CTrackAudio::Func_14E780

FUNCTION: 0x0014e780  (matches with the ddc src/drivers (esc239); earlier notes: block layout; the game's compare chain keeps the shared handler's body right after the type==5 test, ours puts it at the end; tried: switch, if-chains in 4 shapes, gotos, ordering of the handlers; esc22: the cmp chain is an if-chain (a switch gives a jump table), and the calls here convert flag with setne because Func_150040/150260 take bool: making them char moves pos to the stack in the stand-ins, so fix the callee stand-in conventions first; esc33: block layout now equal to the game with one goto label per handler placed in the LAST test that reaches it (types 5 and 6); left: the convention, game flag=ECX/type=EDX/3 stack dwords, ours type=ECX and flag on the stack (ret 0x10); with the || chain it was type=ESI/flag=DL; sv61_03: block layout and the 3 stack dwords are now right, the rest is the callee entries: ours calls Func_150040/150260 with pos+flag on the stack (push esi; push edx; ret 8 in the callees: `push ebx; mov ebx,[esp+0x5c]`), the game passes pos in EBX and only flag (push ecx); suspect: fix 0x150040/0x150260's own convention (pos must arrive in EBX direct, R7d/R11), then flag/type registers here follow; best score 35; esc105: fixed by calling this from the 16-aligned 0x14E960 through the CueDispatch forceinline wrapper (pos now EBX in the callees, 3 stack dwords, ret 0xc): 36 -> 9, left only flag/type in EDX/ECX where the game has ECX/EDX; tried: local flag copy, CONV_STACK(t) (both 9); esc122: declaration (type, flag) everywhere (9, registers unchanged: the body's allocation decides; game sites set EDX up before CL, so (flag, type) stays), driver flag constant 1 (9), no CONV_STACK_THIS / CONV_STACK(pos) (25-27))
Dispatches on the cue type (0,1,4,5 one handler; 2,3,6 the other).

## 0x0014E7D0 CTrackAudio::Func_14E7D0

esc105: the 16-aligned Func_14E960 (its own CVec4 pos copy) calls the dispatcher through a wrapper with no
aligned object, so 0x150040/0x150260 below keep pos in EBX (esc44).

esc375: the same wrapper for the one-shot cue starter, so FindSound 0x1C9E50 below it keeps id in EBX (esc57).

## 0x0014E960 CTrackAudio::Func_14E960

FUNCTION: 0x0014e960
(formerly not matching: matches with the ddc src/drivers (esc239); earlier notes: only the Func_14E780 call differs: the game passes flag=CL, type=EDX, ours (that callee's own convention is : type in ESI, flag in DL) type=ESI, flag=DL; everything else, incl. the two jump tables and the pos copy, matches; tried: type local before the pos copy, bool flag on 0x14E780 (moves flag to the stack), int flag on 0x14E780 (this fn 17->15 but 0x14E780 worse, reverted); sv54_07: the other diff is the Func_14E510 call, game pos=EAX (lea eax), ours pos=EDX: also the callee's own  convention; suspect: fix 0x14E510/0x14E780 entries first, this body is right; best score 17; esc105: 0x14E780 called through CueDispatch (no aligned object) 17 -> 15; esc215: 0x14E510's entry now pos=EAX (15 -> 9), left only the 0x14E780 flag/type registers; best score 9)
Starts the sound of a cue from the types of its two emitters (0-4 / 5-6 / car).

## 0x0014EB00 CTrackAudio::Func_14EB00

FUNCTION: 0x0014eb00 ?Func_14EB00@CTrackAudio@@QAEXPBUCVec4@@M@Z
esc147: pitch spill = the harness FindBankSound calling non-/GL code; m_sound reload = Jitter's `int *`
generator step (0x14A6B0); `rateScale` local = the game's x87 product; one Play after the if/else: the
compiler duplicates the call and epilogue into both arms itself (two Play calls in the source get the
Play register set-up hoisted above the branch, with EDI pushed in the prologue).
Plays the cue whose time window is at +0x5E0 once, at position `pos`: volume and pitch fade
across the window as `time` advances; in a replay it is louder and reaches farther.

## 0x0014EEA0 CTrackAudio::Func_14EEA0

FUNCTION: 0x0014eea0
esc147: the params.m_sound reload after Jitter comes from Jitter stepping its generator through an `int *`.
Starts the one-shot track cue at `pos` once its time window (0x6A0..0x6A4) has opened and the retrigger
counter (0x8C8) is clear; the volume/pitch are interpolated across the window and the next retrigger
delay (20..39) is drawn from the random generator. In replays it only plays if a local view sees `pos`.

## 0x0014F690 CTrackAudio::Func_14F690

FUNCTION: 0x0014f690
h1h 129 -> MATCH, with two behaviour bugs fixed: the copies' second random offset goes to m_z (not m_vy) and
Jitter * vol to m_volume (not m_20) (0x14FA25, 0x14FA49: 123). The generator step is CRandom::Int() on
`(CRandom *)&m_randA` written at each use (34; through one named pointer 133), the first product in a named local
(28), and the offset built one statement per operation (`d *= 4; d -= 2`: 0; one expression 28).
Starts the one-shot cue of the window m_700..m_704 (state byte +0x8C7 = 20), fading volume and pitch along
the window; louder when +0x8DF is set; in a replay it plays only where a local racer's listener faces pos
(farther, quieter). The first voice also keeps two jittered copies (+0x8C2 once-flag, pitch scales +0x7B8 and
+0x7C0) with x and z offset by a random amount (this and t on the stack, pos=EAX, ret 8).

## 0x0014FC80 CTrackAudio::Func_14FC80

FUNCTION: 0x0014fc80
Like Func_14ECB0 for the cue whose time window is at +0x610: fades its volume and pitch across the window
and starts the one-shot sound (this=EAX, pos=EBX, t=XMM0).
esc43: convention this=EAX, pos=EBX (cone flag scoped inside the replay block keeps 0x14FC30's MATCH).
esc147: pitch spill = the harness FindBankSound calling non-/GL code (SOUNDCORE_FINDBANK_NOGL); m_sound
reload = Jitter's `int *` generator step (0x14A6B0); `rateScale` local = the game's x87 product.

## 0x0014FE60 CTrackAudio::Func_14FE60

FUNCTION: 0x0014fe60
Like Func_14ECB0 for the cue whose time window is at +0x628: fades its volume and pitch across the window
and starts the one-shot sound (this=EAX, pos=EBX, t=XMM0).
esc43: convention this=EAX, pos=EBX (cone flag scoped inside the replay block keeps 0x14FC30's MATCH).
esc147: the pitch spill before the ctor is the harness FindBankSound calling non-/GL code
(SOUNDCORE_FINDBANK_NOGL); the m_sound reload after Jitter is Jitter's `int *` generator step (0x14A6B0);
the `rateScale` local gives the game's `fmul st(1)` / `fstp st(0)` product.

## 0x00150480 CTrackAudio::Func_150480

FUNCTION: 0x00150480
esc147: the m_sound reload after Jitter is Jitter's `int *` generator step (0x14A6B0); the volume is a
multiply per arm of `if (useVolumeA)` (a select-then-multiply `(flag ? a : b) * level` is sunk past the ctor).
Starts the one-shot fade-in voice: once the fade time has come, ramps volume and pitch along the
time between m_680 and m_684 (this=EAX, pos=EDX, time=XMM0, useVolumeA on the stack, ret 4).

## 0x00150670 CTrackAudio::Func_150670

FUNCTION: 0x00150670
esc615: the game builds its CSoundParams twice (Play path, SetParams path) in one 0x50 frame slot: one
object, declared once without defaults (CSoundParamsSlot) and constructed in each path with an explicit
constructor call. VC7.1 never shares a frame slot between two scoped aggregate locals (two locals: 0x9c
frame, score 66, also with non-escaping stand-ins or an inline helper); `= CSoundParams()` copies a temporary (356).
Rumble/scrape loop of the local racers' cars (this on the stack, ret 4): while a flagged racer's
car record shows no active emitter the loop voice (+0x864) is started, ramped up to its ceiling
(+0x7D8) and then follows the car; otherwise it ramps down and is stopped. Stops it when no local
racer is flagged.

## 0x00150AF0 CSoundParams::UpdateFade

The game calls CVec4::Length (0x13C10) out of line here (this=EAX); a wrapper keeps it a call. `inline`
makes it a COMDAT like the real out-of-line copy, so callers assume the full clobber set (R8, esc174).

## 0x00150E80 CTrackAudio::Func_150E80

FUNCTION: 0x00150e80 Func_150E80
esc384 MATCH (22 -> 0): the stream-state test reads `state` once for 1 and then re-reads
At<CStreamVoice *>(0x884)->state for 4 and 0 (the game's `mov ecx,eax` copy); `s->state` through the local
pointer CSEs into one register. History (was NONMATCHING): structure, calls, ret 8, block order and constants match; the game hoists EBX=0 after the numLocal test (cmp byte [..],bl, mov byte [..],bl, null tests as cmp r,bl; edi=6) where ours hoists EBX=1 at entry and uses imm/test forms; same zero-register cause as 0x14DB50; tried: char flags, bool flags; esc32: the entry compare `g_numLocalRacers > 1` pins its constant in EBX at entry (`>= 2` pins 2 instead), while the game keeps it as an immediate and gives EBX to 0; esc215: CChannelLevels::SetLevel stand-in unpinned + noinline (orig this=ECX, channel=EAX, ret 4): 322 -> 317)
esc382: 110 -> 22 with no change here: the driver's CFeStreamVoice::Open is now the real 0x1CB6C0 body
(see 0x14B600).
Fades and (re)starts the two crash streams (this and `active` on the stack, ret 8): keeps the
replay/crash stream levels in step with the clock, restarts the stream file when it stops.

esc632: g_audio3EC418, not 0.7f (game mulss [0x3EC418] at 0x150F77/0x150FA1/0x151132;
its .data value is 0.7 but Func_14A710 overwrites it with g_audio3EC41C = 2.0 at 0x14AE03).

`((CChannelLevels *) At < CStreamVoice * > (0x884))->SetLevel(At < bool > (0x8C0), left * (At < float > (0x834) * g_audio3EC418));`
esc632

## 0x00151490 CTrackAudio::Func_151490

`float jitter = (float)(unsigned)m_randA * g_breakerRandScale * g_k3A69C4 * 2.0f + 1.0f - g_k3A69C4;`
b3x: 0x151602 reads 0x54F46C

Link-only escape (p572, esc229 linkctx.py kind 2). /OPT:REF drops the array.

The louder and the quieter cue are the same sound; the game has the id twice (0x39CBA0, 0x39CBA8). i8t: at file scope,
because /OPT:ICF folds two equal function-local static constants into one.

## 0x00151990 CTrackAudio::Func_151990

FUNCTION: 0x00151990 (harness MATCH since esc35 escape fix; old note: only scheduling of the velocity copy: the game loads g_audio3EC408 and pushes it between the velocity stores (EAX/push interleaved) while ours loads it after all three stores; racer addressing, convention, calls match (reading pos through a `const CVec3f *pp = &racer->m_pos` pointer makes the induction pointer racer+0x48 like the game: try it on 0x151B70/0x151D30); tried: z-first, active-first, CVec3f copy, pointer-walk racer, pp pointer)
Keeps the car-alarm loop voice (+0x868) running: while a local racer's car is flagged, it
randomly (one pick in g_audio3EC404, additive generator) starts the loop, then follows that
car's position and velocity and fades the voice; stops it when no local racer is flagged.

## 0x00151B70 CTrackAudio::Func_151B70

FUNCTION: 0x00151b70 (MATCH m3s 8 -> 0: the stop tail as in 0x151D30. History: h12a 8 unchanged: AssignRef on m_860, a member helper, a held local 8, slot references 26; w21b: twin 0x151990 (MATCH) ends in ReleaseVoice(At<CSfxVoice *>(0x868)) with a counted flaggedCount and a racer pointer in EDI, so it does not show the game's `mov eax,[esi+0x860]; test; je; mov edi,eax` copy; the only 3 diff rows are that load/test/copy, unchanged; racer IV base now = game via `const CVec3f &p = racer->m_pos` (sv60_02, 23 -> 14); pos.z/active store order fixed by `active = 0` before `pos.z = p.z` (esc140, 14 -> 8); left: the stop tail tests the voice in EAX then copies to EDI (ours loads EDI directly); tried: ReleaseVoice, chained m_840 store, store inside the argument, CVec3f copy of the position, double-read tail, z-pointer pos, info local; esc140 (all 8 with active first, or 10 with an extra test): by-value Stop helper under `if (v)`, ref helper with the copy inside its null test, a derived-struct member Stop, a pointer/reference to the slot, an inline getter for the voice, early returns, `if (!active && m_860)` before ReleaseVoice (10); esc274: the `m_860 = 0` store moved inside the null test (the game's je skips it; score unchanged), tried ReleaseVoice, block-scoped/condition-declared v, CVoice* test then CSfxVoice* read, slot reference (all 8); esc370 (all 8): a CVoice ** slot local in the loop for both call arguments, an int-typed voice test, early returns with a second copy local, a `CVoice **slot` tail (test and store through it, or test only), v assigned in the loop's test, `v = 0` at the top; a `CSfxVoice *&slot` declared before the loop for everything: 44 rows; xmmclobber: no callee clobber difference; esc569: permuter 600 s mix 532 variants (8); the matched look-alike 0x151990 (ReleaseVoice tail) loads EDI directly, the game loop here holds &m_860 in EDI (`lea edi,[esi+0x860]`) for the two calls, 0x151990's loop has its racer pointer in EDI instead; esc664: 24 more tail forms tried on the twin 0x151D30 (see its note), all identical code; f37a: a loop guard does not make the copy either: `for (v = slot; v; v = slot)` and a guarded do-while fold to the same code (8), `while (slot) { v = slot; .. }` 30, `while (!active && slot)` 20, `while ((v = slot) != 0)` 33; best score 8)
Like Func_151D30 for the second loop voice (+0x860): starts it for the first local racer whose
car state asks for it (or while an ambient flag is set), moves and fades it, and stops it when no
racer wants it (this=ESI).

m3s: read again through a reference, the voice gets a register of its own (game: mov edi,eax)

## 0x00151D30 CTrackAudio::Func_151D30

FUNCTION: 0x00151d30 (MATCH m3s 8 -> 0: the stop tail tests the slot and reads it again through a reference local (twin 0x151B70). History: i1a: 27 in the whole-program link (0x151B70: 39) because g_audio3EC410 / g_audio3EC40C are exported
there and so re-read late; both are only loaded in the image, never address-taken: config/data_noescape.csv. h15a 8 unchanged, 14 more forms of the tail here and in 0x151B70, 8-10; structure, convention (this=ESI, aligned frame), calls and the loop-carried state in EBX/[esp+0xC] match; differences: the induction pointer is racer+0x44 (ours) vs racer+0x48 (game), so every racer offset is +/-4, and the game schedules the g_audio3EC410 load/push and the velocity stores interleaved; tried: int active, per-component pos, nested stop test, info pointer first, z-first pos, byte-offset racer pointer, volume local; suspect: the game's racer view reads one more field near +0x48 (or pos.z as base), and the stop tail's `mov edi,eax` copy = an inline helper taking the voice by value; esc140: `const CVec3f &p = racer->m_pos` as in 0x151B70 gives 26 -> 20 (active first is neutral with it); esc297 20 -> 8: `active = 0` before `pos.y = p.y` (or first) puts the game's xor ebx/test dl before the y/z stores; left: the stop tail's `mov edi,eax` copy, as in 0x151B70 (cond-assign `(voice = slot) != 0` and `!= 0` forms: 8); esc664: the tail shape `mov eax,[m]; test; je; mov edi,eax` exists at exactly two sites in all decompiled game functions (here and 0x151B70; build/agent_esc664/testcopy.py), so it is not a helper's signature (0x151990's tail, the same ReleaseVoice code, loads EDI directly in the game too); 24 tail forms all give identical code (8): 4-byte aggregate copy / memcpy of the slot (esc660), int or CVoice* test then cast, a second aggregate copy, phi forms (`active ? 0 : slot`, `v = 0; if (!active) v = slot;`, if/else, bool stop, goto, early returns); a `CVoice **slot` variable declared at the top and assigned in the loop (uninitialised at the tail) becomes a real register variable and breaks the loop (115-149); best score 8)
Keeps the loop voice (+0x878) of the first local racer whose car state asks for it: starts it, moves
it with the car and fades it, and stops it when no racer wants it (this=ESI).

m3s: read again through a reference, the voice gets a register of its own (game: mov edi,eax)
