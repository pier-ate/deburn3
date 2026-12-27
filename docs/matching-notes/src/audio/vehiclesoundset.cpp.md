# Matching notes: src/audio/vehiclesoundset.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AD148. Part of trafficaudio.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`c->m_0c = g_k3A2808;`
500.0f; n11x: every reader in the game uses the named constant (AIAddSweptBox 0x16D420 needs it in the full link)

## 0x00148C10 CWaveBank::Init

Play reads the offroad tuning CWaveBank::Init registers (g_slotStepBlend 0x3EC31C, g_slotStepPeriodMin/Max
0x3EC320/0x3EC324). esc644: these were alias names g_vehSnd*, which ltcgfull defined as separate objects.

## 0x00149270 VehicleSlotEngineStep

FUNCTION: 0x00149270
esc122: `wob = sinCur` first in the else arm (R8b) and the gain product in its own local (`gw`) gave the
game's XMM numbers. The wheel type is read as an unsigned short :8 bitfield (xor/mov cl/and 0xff load,
params=EBX direct, counter EBP).

## 0x00149510 CVehicleSoundBank::Play

FUNCTION: 0x00149510
f37a 2 -> MATCH: the tuning tail is the curve's inlined defaults (SoundCurveSetDefaults, the store set of
CAmbientSlot::Reset 0x146DD0: both read 0.153 from 0x3B185C, its only two users) followed by three overrides
written through the owner (`r->curve.m_18 = 0.9f`). The helper's stores go through its pointer parameter, the
overrides through `r`, so VC keeps the dead 0.153 / 0.6 / 0.35 stores; m_04 = 1.0 sits before the 150 / 0.153
stores in the helper, which is what puts 1.0 in XMM1 at the block top. Overrides through the same named
pointer as the helper call: 30 (the first stores die).
History (superseded work-around forms, kept for the record): f2a 2 -> 2 (docs/research/batches/f2a.md): the residue is ONE register
choice: the game's 1.0 (fa0) lives in XMM1, ours in XMM0; every load then sits at the earliest row where its
register is free (1.0 at the block top, 0.9 after the 0.35 store, 0.1 after the fa0 store), stores keep source
order. Ours gives 1.0 XMM1 only when it overlaps another live value: fa0 after `fb8 = 0.0f` (zero live) loads
1.0 at the top as the game but stores it late (16); `*one = 1.0f` through a pointer set before the select 10.
No effect (2): one Tun struct pointer for the whole group / part of it (15 forms), SetEnv(0.9f, 0.0f, 0.1f)
forceinline or inline helpers with the constants as parameters in 4 orders, a defaults helper + overrides 29,
`float sel` before fa0 and fa8 after, a dead plain fa0 store at 5 positions (2; 144 before the select),
fa0 x ints at every position of the tail (70 builds, none below 2). esc622 14 -> 2: fc0/fc4 through an `int *ic` slot keeps the int stores
before fb4; left: the game hoists 1.0 (fa0) into XMM1 at the fa8 merge and loads 0.1 late, ours hoists 0.1;
no effect at 2: fb4..fbc / fbc / fa0 slots, fa0 placed before/inside/after the t[] group (3-17), fbc before
fb4 (16), a 300 s permuter run. esc659 (17 forms, none below 2; the store order always follows the source,
only which constant takes XMM1 at the top of the block differs): fa0 after f9c 17 / after fa8 8, a `float one`
local set before fa8 2, fa0 through its own pointer or `t[-5]` 2, fa0 after the `ic` declaration 2, the second
group through `t` 25 (dead stores go) or the first group plain and the second through `t` 2, one = 1.0 in both
arms of an if/else with the 500/50 select 2, `one = g ? 1.0f : 1.0f` 2, initialised then re-set in the if 5,
the fa8/fa0 stores inside both arms 129, a second (dead) `fa0 = 1.0f` after f9c 144 / after fa8 2 / through
`t[-5]` 12, all stores plain with the dead fa0 43. History: only the tuning tail is scheduled differently: the game preloads 1.0 (fa0) into XMM1 after the fa8 select and loads 0.1 late, ours preloads 0.1 (fbc) and loads 1.0 late (fb4 store before the fc0/fc4 int stores); stores and calls match; tried: cached stream pointer/count locals, pointer-walk streams/entries, helper and pointer-form tuning stores (a plain second store pair gets dead-store-eliminated, so the first group goes through a float *); esc411: `unsigned char n` count locals (170 -> 157), r->streams[i] indexed instead of a walked Stream **sp (the compiler's own induction pointer gets EBP and `this` goes back to ESI with the game's spill: 157 -> 22), entries[i * 16 + 0xD] instead of an `off += 16` counter (its IV is initialised in the loop preheader as in the game: 22 -> 14); fa0 moved after fc0/fc4 in source = same 14 (scheduler); best score 14)
Loads the set, then takes what each entry needs: kind 0 a stream slot (its channels muted), kind 2 the
shared voice; sets the engine-sound tuning defaults. Plays through the slot's Release.

## 0x00149730 CVehicleSoundBank::Set

FUNCTION: 0x00149730
(h4h 36 -> MATCH: PlaceEmitter 0x159060 is a member of the balance (14 -> 0: the game sets ESI before `mov edi,esi`), EngineListenerResponse with src first, Set's parameters as (src, float, float, float), `rise = speed; rise *= 10.0;`
(keeps the fstp behind the steer store), steer read last. Earlier: esc531 out[i] at each use instead of a row local, esc211 voiceB
at +0x98 and the real Update3D / EvaluateCurves bodies.)
Per-frame engine sound of the wave-dictionary bank (the player's own car): the slot version
(0x14A0D0) plus the front-end rev display (the car's revs follow a randomised ramp) and the
listener Doppler response, driving each curve group by its kind (0 emitter, 1 DSP filter, 2 3D voice).
src = the engine audio source (the racer); `layer` scales the emitters.

`float fall = (float)(speed * 1.5384615384615383 + 0.10000000149011612);`
game doubles 0x3FF89D89D89D89D8 (~20/13, one ulp low) and (double)0.1f (esc308)

## 0x00149B30 CVehicleSoundBank::Stop

m8s (23 forms, 6 holds): walked stream / filter pointers in a guarded do-while (0x122830's fix) 58-161, with a border behind them 27, border alone 12.
m11s (14 builds, 6 holds): element references, dead first values, an own counter 6; a walked stream pointer 117; equal arms on the addresses 141-148.
m17s (13 forms, 6 holds): byte offsets written out, element pointers, dead addresses 6; a named offset or renamed index 130-142.
m21s (8 forms, 6 holds): StartChannel as a read-only stand-in, streams / filter as typed records 6; an int counter 9; the channel in a local 160.
FUNCTION: 0x00149b30 (MATCH, t4x 6 -> 0, plain C++: the DSP through a reference inside the loop. Older: i3a 49 -> 6: the counter is passed by
value to StartChannel's ignored third parameter (i1a / i2a: the same 6 with the parameter on FindBankSound or StartVoice). About 5,600 other
forms by i2a: 6 or worse. h15a 49 unchanged:22 forms with an exposed counter 151-175. h12a 52 -> 49: the entries are read through the set at each use and the volatile counter is gone. Left:
the game keeps a counter of the filter entries on the stack (`mov [slot],0`, `inc [slot]` at 0x149C47) that nothing reads; h8a: with `r->set->entries[i]` written at each use every row but the counter's agrees; the
game's counter (`mov [slot],0`, `inc [slot]`, never read) is deleted by VC when it is a plain int (49, ~35 forms: returned,
by reference, pinned, tested) and costs a register when volatile (59), so nothing was landed;h2h: 52 holds over 38 forms (build/agent_h2h/st.py); h1h (no gain, 5 forms): the stream counter exposed with CONV_EXPOSE gives the game's plain `inc [mem]` but moves the zero register to EBX (166-172); esc214 161 -> 60 once FindSound 0x1C9E50 got its EBX id back (UpdateVoice/0x146530/0x146FA0 fixes), -> 54 with m_looped assigned before m_priority; left: the streams/filters walker spill slots swapped ([esp+0x10]/[esp+0x14]; case order 0,1,2 no change; plain or CONV_STACK counter 110), the entry pointer and the counter (below); frame size, switch, calls and spills match; the game has a dead per-entry counter kept in memory with a plain `inc dword [mem]` (no volatile) and computes the entry pointer once (lea eax,[edx+edi]); ours needs volatile for the counter (load/inc/store) and folds the entry address; tried: plain int counter (deleted), volatile counter, entry pointer local; esc340: counter at frame +8 just below params (+0xC); an inline helper taking the counter by reference (deleted, 104), the counter and params in one local struct (175); score 52)
Starts every entry of the set: kind 0 plays its sound on the entry's stream channel, kind 1 sets the
DSP filter of the entry's player, kind 2 plays the (fallback) sound on the shared voice.

`CEngineDsp &dsp = g_engineDsp;`
t4x: through a reference the filter pointer needs one step more in the loop pass and is set up behind the stream pointer

## 0x00149DB0 EngineListenerResponse

m5s (9 forms, 6 holds): the velocity stored y before z 12, with a BLOCK_BORDER before / after the copies or before `d` 20-81.
m11s (12 builds, 6 holds): the x, y, z order with dead first values, volatile reads, a pointer or equal arms: all 12.
m17s (11 forms, 6 holds): the x, y, z order with references, source pointers, scopes or a dead store: all 12.
FUNCTION: 0x00149db0 (MATCH m34x 6 -> 0, plain C++: x, y, z in all three copies; the cause was NormaliseFast 0xFF030, a COMDAT inline
in the game (src/net/normalisefast.cpp), whose call then counts as a change of ECX. Older notes: i3a unchanged, 88 forms: copy order, element copies, by-value / by-reference helpers; f37a: with vel x,y,z the residue (12) is two `movss xmm0,[esp+0x10]` one row early (ours reloads the temp's x after ONE of the two remaining dword loads, the game after both): a store-to-reload latency fill of the esc579 skip class, in the pos and dir copies only; no change (12): block-scoped CVec3f temps, one `CVec3f t3` reassigned, d declared first, listenerVel declared first; `listenerVel.w = 0.0f` 57. f2a 6 -> 6: not re-attacked (f1a's 39 forms + the 108-build order grid stand; the kept `x, z, y` order of the vel copy is a scheduling work-around, the game's stores are x, y, z); f1a 6 -> 6 (docs/research/batches/f1a.md): with vel x,y,z every copy form gives the same code (12): memcpy, declare-then-assign, scoped temps, by-value/by-reference helpers, getters, a ctor from CVec3f or from three floats, Set3(x,y,z), int-typed temp, d declared first, src pos / listenerPos read into locals; the schedule of the pos/dir copies follows the whole block down to the NormaliseFast call (probes: a call right after the vel copy, no vel copy, swapped subtract each re-order the pos copy), object order and function position do not; pointer locals 35-113, d computed earlier 53-62. w8a 6 -> 6: joint search of the component orders of all three vectors (vel xzy/xyz/yxz x dir 6 x pos 6 = 108 builds): only vel xzy / yxz with dir and pos x,y,z reach 6, vel x,y,z is 12 with every dir/pos order; w7b 12 -> 6:the listenerVel components copied x, z, y (a permuter swap_adjacent hit, confirmed by hand: the pos/dir copies then load all three dwords first as in the game); left: the game's vel y/z dword temps are stored y then z ([esp+0x14] then [esp+0x18]), ours z then y; tried w7b: all 6 orders of each of vel/dir/pos (vel xzy/yxz 6, yzx 9, the rest 15-36), direct member reads (174), all temps first (48), AssignRef on pos/dir x/y/z (12), `*pitchOut = *gainOut = 1.0f` (neutral), 420 s permuter (6). esc159 best score 12 (49 -> 12): `CVec4 rel = m_vel * m_speed;` as its own statement, then the subtract, and the `speed` local read after rel.Length() (the game loads m_speed twice); left: 2 moved `movss xmm0,[esp+0x10]` in the listener pos/dir CVec3f copies (game loads all three dwords first); tried: ClampedDotR arg swap (60), speed local before rel (49), no speed local (60/25), speed after the sub (32); esc168: a by-value `SetVec3(CVec4 &, CVec3f)` forceinline helper 12, one CVec3f temp reassigned per vector 12, `const CVec3f *` then copy 49)
Doppler/distance response of a vehicle sound slot (see trafficaudio.h). The listener control at the
manager's first listener slot gives the listener's position (+0x30), velocity (+0x3C) and facing
(+0x54); the pitch side uses |relative velocity| x cos(angle), the gain side the slot's curve at +0x9C.
