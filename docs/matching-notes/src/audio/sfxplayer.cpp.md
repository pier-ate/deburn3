# Matching notes: src/audio/sfxplayer.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0013FE10 CSfxPlayer::Init

FUNCTION: 0x0013fe10 (MATCH m34x 37 -> 0, plain C++: the gains as real members, no pointer array; the four addresses that get a register
(+0x58 +0x5C +0x20 +0x24) are the ones set first, the voice fields are cleared after the gains. Older notes: k1a 39 unchanged, 136 whole-function forms (a gain struct with inlined setters, arrays): 259+; i3a 72 -> 39: the real registry and a native g_valueDB in the harness (72 -> 66), then ~2,300
generated forms: the position gain stored last, the crash bonus gain with the other array elements (66 -> 39); every gain as a
plain named pointer or through an inlined setter 111-260. h15a 84 -> 72 (~4200 climbed forms: which stores go through the array element and their order).
Lead: twelve plain named pointers and no array give the game's homes (popup / shunt / slam / position in ECX / ESI / EDI / EBP,
the other eight spilled to [esp]..[esp+0x1c]) but 83-142: the stores then schedule late as in the game, the pushes do not. h8a unchanged: 25 forms without the pointer array (reference setters, plain fields) 312-379;
h2h 261 -> 84 (about 1000 generated forms, build/agent_h2h/ini.py, ini2.py, ini3.py): the eight
message gains' addresses live in a stack array (the game's 0x20 frame, [esp]..[esp+0x1c]), each filled in the same statement as the store
through it, `*(vol[i] = p) = v`; CONV_EXPOSE keeps the array in memory (without it VC promotes it to registers, 346-378). The other
four addresses are named pointers. Left: the game stores +0x20, +0x44, +0x58, +0x5C, +0x24 last, between the pushes of the first
RegisterFloat call; in that source order the element pointer moves from EDX to ECX here (118-145), so they are written earlier.
Tried before: volatile array 148, plain array / named pointers 261, loop fill 377)
Sets the message cue gains and registers them in the value database (Sound/HUD.cfg).

## 0x001407B0 CSfxPlayer::PlayAward

(mvploop61: a trap hit at every award cue; MVP-tested.) Harness-visible since esc59: it used to cost Play
0x141010 and StartTakeLoop 0x13F2C0 their match only because the driver's aligned caller held a CVec4 (EBX
taken from 0x1C9E50 below Play, esc57); the game's caller 0x54700 realigns to 8, now CONV_ALIGN_NEED.
FUNCTION: 0x001407b0
The single PlayTakedownHit call is shared through a `hit:` label: d < 5 && d > level jumps to it
with d, every other path sets d = level first (the game's `jg 97c; 97a: mov eax,edi`).
The award/cue sound for a result kind (and, for kind 4, the takedown level from the award id).
Kinds 9, 14 and 10-12 play one cue; kind 4 plays the takedown sting; then the award id picks the
bonus cue chain (CASH/DING pairs by medal, speed-up, count cues). `this` in EAX, ret 0xC.

## 0x001419F0 PlayMenuLoop

---- audio_005.cpp before the merge (tools/filemerge.py) ----
FUNCTION: 0x001419f0
The CgsID is declared before the CSoundParams, so its two stores come before the parameter-block defaults.

---- audio_006.cpp before the merge (tools/filemerge.py) ----

## 0x00141B00 CSfxPlayer::StartSpeakerTest

---- audio_007.cpp before the merge (tools/filemerge.py) ----

## 0x00141F90 CSfxPlayer::Func_141F90

---- audio_008.cpp before the merge (tools/filemerge.py) ----
FUNCTION: 0x00141f90

## 0x00142020 CSfxVoiceOwner::PlayStart

---- audio_009.cpp before the merge (tools/filemerge.py) ----
FUNCTION: 0x00142020
Starts the sound at a random offset into its first 80000 samples.

`params.m_volume = 0.25f;`
esc62: the game reads 0.25 (0x3B1730); 0.5f matched the masking harness

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
==== end of data ====

---- audio_011.cpp before the merge (tools/filemerge.py) ----

## 0x001423C0 CSfxPlayer::Func_1423C0

---- audio_012.cpp before the merge (tools/filemerge.py) ----
FUNCTION: 0x001423c0
