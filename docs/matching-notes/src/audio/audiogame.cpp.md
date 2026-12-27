# Matching notes: src/audio/audiogame.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

audio/audiogame. Part of sfxplayer.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

(q18x) The length of the take loop's fade is a plain variable, so the point where it starts is worked out at start-up.

(q18x) [track * 15 + group] for the twelve tracks. The last two tracks' rows, from 0x004198B8, take a volume from a variable: they are filled at
start-up (0x2BC0F0; zeros in the image but for the first level).

(p9x) The file's initialised globals 0x3EC22C-0x3EC26C in the game's order: the compiler lays them out as defined.
The in-game sound banks, one per kind of event (0x003EC230-0x003EC23C).

`float g_duckedGroupVolumeA = 0.4f;`
0x003EC244 (q18x: read only by g_streamGroupDefs' start-up function; the names are guesses)

## 0x0013E980 CAudioGame::Init

esc551: CMusicPlayer::SetMode as 0x13EA20 expands it: the `old == mode` test re-reads m_mode
(`cmp [esi+0x5f8], edx`). Every other game copy compares the loaded `old` (0x14A2E `cmp eax, ecx`,
0x67905 `cmp eax, edi`, ...), so the shared header keeps `old == mode`.

## 0x0013EA20 CAudioGame::Func_13EA20

FUNCTION: 0x0013ea20
esc551 MATCH (102 -> 0): SetMode through the TU-local MusicSetModeReread (compare re-reads m_mode, fade
chosen before `old` is read), the real CgsIDToString in the harness (buf=EDI keeps `name` in EDI),
dir[0x34]/path[0x40] (game slots +0x14/+0x48), `f10 | f0c` for the game's load order.
(Older: esc549 210 -> 102: m_music.SetMode(5) (the header inline; the game works
through esi = &m_music) instead of a hand expansion, the 1/255 product named (in one expression VC folded
(1/255)*scale with the just-stored 0.0), strcpy(dir, "tracks\\") (two dword copies, no zero fill), buffer
sizes from the game's slots (name 0x10 at +0x14, dir 0x30 at +0x24, path 0x44: frame 0x88; dir 0x34/path 0x30
was worse), the stage-11 timer zeroed as a float; left: SetMode's `old == mode` test, which the game makes
as `cmp [esi+0x5f8], edx` with 5 in EDX (a re-read of m_mode, shared header include/audio/musicplayer.h,
not changed), and the path buffer's slot +4. Older note: structure, stage order, jump table, calls and ret 4 match; differs: frame 0x84 vs the game 0x88 (the game keeps dir[8] "tracks\\" as two dword copies and a different string-buffer layout), the game hoists edi=11 for `m_04 = 11` and the state-9/10 stores, and ours reloads m_3d28/run slightly differently; tried: 2 shapes of the m_3d28/m_3d2c tests)
The staged audio prepare step (this on the stack, ret 4; called by CB3World::Prepare): switches the music
player to mode 5, then runs the load stages 1..11 in turn (a state machine in m_04), returning true when
the last stage is done and false whenever a stage is still busy or failed.

`if (g_raceState.f10 | g_raceState.f0c) {`
esc551: operand order = the game's load order (f0c into EAX)

esc549: the 1/255 product named (in one expression VC folds (1/255)*scale with the just-stored 0.0)

`MusicSetModeReread(&m_music, 5);`
esc551: the header body with the re-read compare

`char dir[0x34];`
esc549: sizes from the game's slots (name +0x14, dir +0x24, frame 0x88)

`strcpy(dir, "tracks\\");`
esc549: two dword copies, no zero fill (game 0x13ECBA)

`*(float *)&m_3d30 = 0.0f;`
esc549: a float store (xorps; movss) like the timer's other writes

## 0x0013EF40 CVehicleAudioMgr::Func_13EF40

FUNCTION: 0x0013ef40 (j1a 21 -> MATCH: `any` declared at the top, before inSession, tested as `== 1`, and CONV_EXPOSE_BYTE; any two of the
three alone give 3-92. Older notes: i3a unchanged, 625 generated forms; h9a: no one-step edit helps; h2h (177 generated forms, build/agent_h2h/ef.py): `int any` 19 but with one instruction too
many (movzx + or), so not kept; every other form >= 21; h1h 43 -> 21: the car flag is bit 0x200 of the unsigned short +0x1160 (playercar.h), not bit 2 of
the byte at +0x1161: as a byte mask VC hoists the 2 into BL, as 0x200 it narrows late to `test byte,2` and -5000 is hoisted into EBX.
`MATCH_VOLATILE bool inSession` puts it at [esp+0x13] (18, not kept while the rest differs). Left: `any` in AL (the game ORs into the EBX
zero register). Tried h1h on 18: any stored in the else arm, bool types, read before players, exposed (18), at the top 53, before the
fade 50, inside the block 39-49, do-while 43. w50g 181 -> 43 (150 insns game, 152 ours), no volatile: the game's diff/ad round trips (`mov [esp+0x10],eax; mov eax,[esp+0x10]`, `cmp [esp+0x14],0x12c`) are core/maths.h AbsInt (the inline-asm cdq/xor/sub helper, args and result in stack slots: 181 -> 163); inSession and reverb.lRoom are address-exposed with the repo's dead-asm macro: CONV_EXPOSE(reverb.lRoom) 163 -> 100 (lRoom lives only in [esp+0x18], no EBP copy, push ebp gone), CONV_EXPOSE(inSession) 100 -> 43 (frame 0x3c, the byte in memory; CONV_EXPOSE_BYTE alone leaves it in BL and the frame 4 short; both together = same 43). Left: the game's byte is at [esp+0x13] (top byte of its dword slot; ours [esp+0x10], 3 rows: declaring inSession first 50, char type same); `any` lives in EBX (the zero register itself: `or bl,[eax]`, `cmp ecx,ebx`) where ours makes `xor al,al`; in the reverb loop the game hoists -5000 into EBX and tests the flag with the immediate 2, ours hoists 2 into BL and stores -5000 as an immediate. Older: w26a read only (181):the game's diff/ad (`mov [esp+0x10],eax; mov eax,[esp+0x10]`, `cmp [esp+0x14],0x12c`), the in-session byte and lRoom behave as address-taken locals (store, reload), which only MATCH_VOLATILE reproduces; esc567 189 -> 181: the update stand-in file no longer escapes &g_audio4A1EF0 (tools/escprune.py); structure,calls and constants match in order; differs: the game keeps the in-session flag in a stack byte and zero in EBX/EBP-free registers (ours EBP holds lRoom, +push ebp), runs a dead `or bl,[racer+0x123A]` loop over the session players that we cannot reproduce, and spills the reverb easing (diff/abs/step) through the lRoom stack slot with the 300 step as a compare/branch (ours setle/and); tried: one natural shape only (batch budget; the permuter can take it); esc554 223 -> 147: the dead loop is the first `any |= m_11ee` scan of UpdateStreamGroupMask, kept only when its result feeds an if/else whose arms are identical (tail-merged after DCE; a plain dead loop is deleted), `any` declared just before `if (players > 0)` (merges the loop guard into it; at the top 164, in the block 152), gain as `vol * scale` with the 1/255 product named (esc534), the +-300 step as if/else, without volatile ~208 (MATCH_VOLATILE on inSession/diff/ad gave 147 but was taken out: volatile only as the documented only-matching form); left: the any/zero register (game ORs into the EBX zero register), the -1000 init in EBP, frame 0x3c vs 0x38)

f42g (43 holds): the ptrescape row on AudioSetI3DL2Listener 0x20A200 is a false lead (native XDK code: the
game's compiler saw no body, the keeping stand-in is right). For the `or bl,[eax]` loop: `any` at the top
before / after inSession 57 / 68, bool at the top 88, declared at the top and zeroed late 43 (same code), in
the `players > 0` block (unsigned char / char / bool / count re-read) 49, do-while 53, `any = any || ..` 70,
count re-read in guard and loop 50; `unsigned any` 36 with the wrong shape (movzx + or edx,esi), not kept.
The zero register stays live into the `players <= 0` arm (`mov [edi+0x3B00],bl`).
Per-frame update of the game audio (this=EAX; 0x40E120): sfx cues, the stream-group mask, the sfx volume
fade-in, racer sounds, the track audio and, with players in a network session, the reverb room level.

w50g: the game keeps inSession and reverb.lRoom in stack slots (EBP free); they are address-exposed with
the dead-asm CONV_EXPOSE (no volatile), and diff/ad go through AbsInt's stack slots.
j1a: `any` lives from the top (it is the zero register EBX itself: `or bl,[eax]` at 0x13F0A0) and is compared
with 1; inSession is only read as a byte, which packs it at [esp+0x13].

`int room = g_reverbRoom;`
j1a: read once; the whole-program link re-read the global at each use (24)

## 0x0013F3F0 CAudioGame::UpdateTakeLoop

FUNCTION: 0x0013f3f0
(esc245, ddc's form: the duck curve starts at 0 and the clamp tests nest, then LerpF(1, 0.08, smooth).)
Per frame while the take-loop timer (+0x3D30, seconds left) runs: sets the take loop's volume from a
smoothstep of the timer, ducks the global volume (g_audio3EBFD0) with a second smoothstep, counts the
timer down and stops the handle once it is spent (this=EDI).

## 0x0013F840 SelectStreamGroupLevels

FUNCTION: 0x0013f840
f12c 111 -> MATCH: (1) the outputs and the player slots are INDEXED by g (`set->m_out[g]`, `slots[g]`), only
the level table is a walked pointer: with three walked pointers VC folds src into out (`sub ebp,edx`), with
the compiler's own strength-reduced out/slot pointers src stays a separate (spilled) pointer as in the game;
(2) the scanned definition through an int index `e`, not an entry pointer (lea/shl + [ecx+abs]); alone this
moved `set` to EDX and cost the caller 0x13F610 (esc394), with (1) the convention stays EAX; (3) the picked
definition is copied as one 8-byte SStreamGroupOut in each arm of `if (found)` (`mov ecx,[eax*4+defs]` /
`mov eax,[eax*4+defs+4]`): a `sel` index or ternary scored 13, field stores 60.
History (esc394 124 -> 111): the pick index chosen by an if/else into an int, the pointer walks advanced in the for header in the game's order src, g, out, slot. NOT KEPT then:the scanned entry as a byte offset `(tracks[k]*15+g)*12` read [off+abs] per field (the game's lea/shl ecx,2; [ecx+0x4191b8]) took this to 90 but moved `set` from EAX to EDX and lost the caller 0x13F610's MATCH (mov edx,ebx before the call); left: ours folds src into out + (src0 - out0) (`sub ebp,edx`, both strides 8) where the game keeps src in [esp+0x14], the entry pointer, AL/DL swap; an indexed pick read gave 106. Older note: the game indexes g_streamGroupDefs[tracks[k]*15+g] per access (shl-by-2 index in ECX, no entry pointer) and keeps n in memory with best/worst/found, a countdown 15 beside g, src pointer spilled; ours takes an entry pointer, swaps AL/DL in the mask loop and uses a sub-based pointer walk; tried: pointer walks, indexed, do-while, countdown beside g, n/best/worst/found declared together, decl order of bit/n)
For each of the 15 stream groups picks, among the active tracks of the set, the one whose
definition is exclusive and has the highest volume (else the quietest non-exclusive one), copies
its level/volume to the set's output and re-arms the sound player's group slot.
