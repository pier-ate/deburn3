# Matching notes: src/audio/audio_020.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float krStreamBlockTime;`
0x5A8A08 (audio_r411.cpp): milliseconds of a block of 2048 samples; 0x153580 reads it there (q28x)

## 0x00152F30 CMusicPlayerImpl::Func_152F30

FUNCTION: 0x00152f30
h4h 25 -> MATCH: the dead g_numLocalRacers load is `if (a && b) X; else X;` with X = the Allocate statement (h2l rule 1), and
the song is computed in Play's argument list. The scratch-register rotation of the whole function started at that load.
Per-frame step of the EATrax stream (m_streamState: 0/5 allocate a stream, 1 start playing the
song, 2 apply the volumes and resume, 3 wait for the song to end and pick the next one).

## 0x001530D0 CMusicPlayerImpl::Func_1530D0

FUNCTION: 0x001530d0 ?Func_1530D0@CMusicPlayerImpl@@QAEXXZ
(formerly not matching:  switch, states and conventions match; the game loads all three song strings (esi, edi, edx) before storing them into g_eaTraxDisplay and loads the flags byte and the constant 1 (ECX) before the `m_54c == 3` branch with both arms storing ECX; ours interleaves load/store with ESI only and uses EDX/imm for 1; tried: store order, string locals, float local, const one, common m_54c store; esc159: string locals in the game's artist(+0x14)/album(+0x18)/title order 50 (the loads are sunk to the stores again), `int one` shared by both arms 68; best score 49)
Advances the stream state machine (m_54c: 1 waiting for the stream to play, 2 show the song
text, 4 waiting for the song to run its time, 3/5 reset).

## 0x00153230 CMusicPlayer::Func_153230

FUNCTION: 0x00153230
esc37: the game's not/movzx/shr/and is the compiler's form of an if/else storing 0 or 2 (the hand-written
`(~bits >> 4) & 2` takes AL temps and pushes this to ECX); the stream sub-object is one pointer local (lea esi).

## 0x00153660 CMusicPlayer::NextSong

`if ((g_raceState.f10 | g_raceState.f0c) == 0)`
esc199: game loads 0x73A194 first

## 0x00153A40 CMusicPlayer::IsReady

`if ((g_raceState.f10 | g_raceState.f0c) == 0)`
esc62: operand order = the game's load order (0x73A190 first)

## 0x00153F80 CMusicPlayer::Func_153F80

`*(MATCH_VOLATILE bool *)&g_musicFlag_40FBAE = false;`
MATCH_VOLATILE: only form found (plain store loses MATCH 0x153F80)

## 0x00154460 CMusicPlayerImpl::Func_154460

(b4x) Plain floats behind g_sfxScaleDefaults (0x154703 / 0x1549E5 read them; as array elements their loads move: 0 -> 6).

## 0x001544C0 CMusicPlayerImpl::Func_1544C0

FUNCTION: 0x001544c0 ?Func_1544C0@CMusicPlayerImpl@@QAEXXZ
(dds1: matches with the volume scale read as extern const g_k3EC95C, as ddc does; history: was NONMATCHING only B28: the game loads m_5e0 into ECX between the movss and the mulss of the volume, ours after the mulss (the same in 0x154800); esc125 fixed: `flags618 & 0x80` byte test gives jns, PickTrackBank declared (path, b, a) gives the game's set-up order, the volume scale is g_sfxScaleDefaults[9] (0x3EC95C), not [0]; tried esc125: vol local, vol *= k, k *= vol, stream pointer local, SetVolume helper, unescaping g_sfxScaleDefaults - all 6; best score 6)
Mode 1/2 (menu music from the stream pool) step of CMusicPlayer::Update: modes 0-2 reset the stream,
3/4 pick the bank of the current track and start a song of it, then m_5f4 steps the resume request.

## 0x00154800 CMusicPlayerImpl::Func_154800

FUNCTION: 0x00154800 ?Func_154800@CMusicPlayerImpl@@QAEXXZ
esc585 18 -> 7 -> 2 -> MATCH: Func_155590 declared (path, b, a) by esc561 (the game builds path's push in EDX,
skipping the EAX/ECX register args); then the m_state tests of cases 5 and 8 each through their own `stream` local
(permuter --gen own found case 5's: LoadBank's path lea and the m_format chain followed; case 8's by hand). Not
these: case 8 as one `||` test / constant first / an int local (7), a switch (15), a stream local around the whole of
case 5 incl. LoadBank (26). History (esc292: CAudioStreamPool::Allocate stand-in given the game's leaf body (was an opaque g_mpFp call): still 18; esc259 41 -> 18: ddc's body (m_state re-read in both tests, pick folded into the 0x600 store, case 8 as if/else-if) and the volume scale read as the scalar g_k3EC960 (g_sfxScaleDefaults[10]: 24); left: scratch registers EAX/ECX/EDX in four blocks; earlier: structure, jump table, conventions and calls match, ~40 lines differ only in scratch-register choice: the game builds the path lea in EDX/EAX and chains m_streamObj2 loads through one register (mov eax,[ebx+5E0]; mov eax,[eax+24]) where ours alternates ECX/EAX/EDX; tried: unsigned CountKind1 compare, range/pick locals for the random pick, LoadBank/Play stand-in conventions, pick+608 operand order, no state local, volume operand order; suspect: temp numbering from callee stand-ins vs real cg1 bodies; best score 41)
Mode 4 (race soundtrack from the DJ banks) step of CMusicPlayer::Update: m_state 0/0xB stop and reset,
4 allocate a stream and pick the bank, 5 load it and pick the start song, 6 play it, 7 start the
cue and wait for the stream, 8 hand over once the stream runs; any other state is left alone.

The two states of the first player's flow (g_playerFlows[0].m_current, 0x004CFB24; f42k: was a
separate g_musicFlowTarget pointer) during which the race soundtrack stays quiet, stopped like a
replay (ids 0x9CC11F7F:BA38E82B and 0x878337FF:BA38E7C8).
l1a: the ternary decides nothing (equal arms, `s` is that same pointer and not null here) and leaves no instruction; it only turns
the compiler's EAX / ECX / EDX rotation, which gives the test the game's registers (28 -> 0).

## 0x00154A70 CMusicPlayerImpl::Func_154A70

FUNCTION: 0x00154a70 ?Func_154A70@CMusicPlayerImpl@@QAEXXZ (MATCH l1a 28 -> 0, see CurrentFlowStateId. Before: h9a: no one-step edit helps; f42g 74 -> 28: the HUD loop is a plain `for (i < g_numLocalRacers)` with `shutdown = all` after it, no `shutdown = true; if (n > 0) {..}` guard around it (all starts true, so an empty loop gives the same value): the count now takes ECX and the byte pointer EAX as the game. Left (8 regalloc rows + the 1-byte shift): g_musicFlowTarget in EAX where the game has ECX (id low half EAX, high half ECX). No change for that (28): the target read as g_game + 0x28984, an id local declared at the top or in the block, a pointer local declared at the top, signed __int64 compares, the `!=` form, nested ifs, `quiet = t && ..`, a ternary; 34: stopped declared before all; 38: lo / hi from `id` and `id >> 32`; 71: lo / hi locals read through an unsigned pointer; 22 but the wrong shape (the high half compared from memory, never in a register): the halves compared through `const unsigned *w`, not kept. The IsLoading 0x1CED70 stand-in is now the game's leaf body (rocallee READONLY-WRITES): neutral. Before, esc495 192 -> 74:the quiet test is a flag (`quiet = false; if (t && IsQuiet(t)) quiet = true; if (!quiet) {..} else {stopped}`: both id tests now `je` forward to the stopped block placed after the shutdown block, 103), `stopped == true` (cmp al,1), a stream local in case 5 + unsigned CountKind1 (the game's mov edi / mov eax,edi), byte `& 0x80` tests for js/jns (the shutdown one `& (signed char)0x80`, else 0x80 is CSE'd into EBX with the `|= 0x80`), the pick added in the 0x600 store (lea), Func_1554A0 declared (path, b, a) for the game's EDX-before-ECX set-up (0x1554A0 stays MATCH); left: g_musicFlowTarget and the HUD-loop count take EAX where the game has ECX (12 regalloc rows; the 1-byte shorter `mov eax,[abs]` shifts every later jump by one: the 46 operand rows); tried for that: member IsQuiet (this=ECX), a 64-bit id local, a pointer + count-down loop, `__asm mov ecx,this` instead of CONV_STACK_THIS (all no change); esc484 205 -> 192: case 7 calls HandleActive() like cases 1/0xC (the game's three calls of 0x154350 are all here, 0x154DF9/0x154F73/0x154FE1; the draft had it expanded); esc424 212 -> 205: the flow-target id is one 64-bit compare (the game loads both halves before the first cmp), m_useStream arms in the game's order (0x564 arm first). Left: the game places the flow-target "stopped" block AFTER the shutdown block, right before the switch (both id tests `je` forward to it), ours keeps it first; tried: negated condition with the shutdown block in the if (same code), goto to a label after the shutdown block (same), IsQuietFlowTarget helper (kept, same); `(signed char)m_flags618 >= 0` gives jl where the game has js, `!(m_flags618 & 0x80)` CSEs 0x80 into EBX (worse); the 0x154350 conv DIFF line pairs our CSoundHandle::IsActive with the game's HandleActive wrapper)
f42j (28 holds, the same 13 rows in all 8): the flow-target test is insensitive to its source form: the whole
test in one helper, the id by value into a helper, a `const unsigned __int64 &` / pointer to the id, a 64-bit
switch, g_musicFlowTarget re-read in place, a two-dword id struct with operator==. The target pointer takes EAX
whatever the form (game ECX, id low half EAX); the cause is outside the test (0x4CFB24 is g_playerFlows[0] + 4).
f42k: the target IS g_playerFlows[0].m_current (one name per address; g_musicFlowTarget is gone from src and
harness): 28, the same code, also through a `CStateMachine *flow` local or re-read at each use.
Mode 5 (race music from the EATrax banks: the in-race soundtrack) step of CMusicPlayer::Update, this on the
stack. More than one local racer, a replay or a track-flagged event stops the player; with every local racer's
HUD hidden the stream is torn down (state 9). Otherwise m_5f4 steps: 0 wait for the stream, 1 resume it, 2/0xB
count down to the next song change, 3/4 pick the bank, 5 load it and pick a song, 6 play, 7 hand over to the
volume/mix and start, 8 wait for the stream to stop, 9 re-arm, 0xC wait for the cue handle.
(h4h, 28 holds after 538 generated forms: the hold-the-stream block repeated per arm or as a helper, the quiet-state
test as five kinds of helper or split by id, the entry test split, m_current with and without a local.)

`m_streamObj2->m_volume = MP_RAW(float, 0x620) * g_musicCueVolumeSurround;`
0x3EC960 (b6x: was g_sfxScaleDefaults[10], behind the table's end)

## 0x001554A0 CMusicPlayerImpl::Func_1554A0

FUNCTION: 0x001554a0
(esc129: declared (b, path, a), not (a, path, b): the declaration order gave a=EDX/b=EAX, the game has
a=EAX/b=EDX.)
Picks the bank of the next track: one time in 16 each of the "djwww" and "djgen" banks, one in 16
the 0x1551E0 path, otherwise the current track's bank.

## 0x00155630 CMusicPlayerImpl::PickTrackBank

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CMusicPreset g_musicPreset = { 0, 44, { 0 }, g_musicEntries, 0, 1 };`
0x003EC870 (q31x: from core/gamedata.cpp)

`const char *g_soundRadioCfg = "../export/ValueDB/Sound/Radio.cfg";`
0x003EC8C8 (q27x: nothing reads these two)

`const char *g_bankLanguage[12] = { "E_", "E_", "J_", "G_", "F_", "S_", "I_", "E_", "E_", "E_", "E_", "E_" };`
0x003EC8F8 (b6x: 12 pointers up to 0x3EC928)

`const char *g_musicRadioCfg = "../export/ValueDB/Sound/Radio.cfg";`
0x003EC964 (q27x: nothing reads these three)

`int g_audio3EC970 = -1;`
0x003EC970 (q34x: from audio_r393.cpp, its only reader; the address stands behind this file's values)
