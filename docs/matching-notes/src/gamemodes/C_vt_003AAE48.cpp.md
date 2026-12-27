# Matching notes: src/gamemodes/C_vt_003AAE48.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

## 0x00023BB0 HEADER_INLINE

---- gamemodes_002.cpp before the merge (tools/filemerge.py) ----

## 0x00023C20 CB3GameMode::DrainBoost

---- gamemodes_003.cpp before the merge (tools/filemerge.py) ----
Index of the first part of the given type, or -1.

## 0x00023DE0 UpdateCarParts

m3s: 42 -> 4 found, not used (below 0 only the note): in phase 1, equal-arm ternaries on both words of the PlayEffect call,
`l ? car->m_racer->progress.snapA : car->m_racer->progress.snapA` (the same for snapB), together with the detach written as
phase 2 has it, `if (state == PART_ATTACHED || state == PART_LOOSE) state = PART_DETACHED;` (each alone 59-68). Left then:
the racer in EAX and snapB in ECX (game ECX, EDX). 137 forms; arms on the racer, the effects, the car, the part, the guard or
the control test, nested arms, locals in either order all stay at 4.
h13c: 42 holds (11 forms: effect call per arm 160, part state through a reference / switch / inline).
m5s (21 forms, 42 holds): equal arms on snapA 41, on snapB 47, on both 59 (fewer register rows, but the state's address is formed
before its load, 3 instructions short); on the racer, the car or the damage pointer 42-47.
FUNCTION: 0x00023de0 (MATCH m5b 42 -> 0: PlayEffect takes one CgsID, and phase 1's detach is one `||` test. History: h10c: 42 after 15 forms of the effect call and the detach as inlines with locals; h5h: 42 holds after ~175 forms and every FlashPart / PlayEffect parameter order; the scratch
registers run one step off from 0x23F8B to 0x240B8. Older: phase-1 detach block: game loads the state through ECX=[car+0xCC4] then `lea ecx` and stores via [ecx], ours stores [eax+ebp+0x4B2] (1 byte shorter), plus eax/ecx/edx naming at the PlayEffect set-up and the IsStructuralPart table; tried: hoisted type/count locals, state read forms, char&/char* state locals, damage local before/after the effects, do-while phase 2; esc154: a forceinline `DetachIfOn(char *p)` / `(char &s)` helper for the phase-1 store 68 (the game's phase 2 is the lea-first form, phase 1 loads [ecx+ebp+0x4B2] before its lea); the PlayEffect set-up and the d load are an EAX/ECX rename (game racer=ECX, d=ECX; ours EAX); hk3_35: pointer-walk outer loop over g_playerSlots (ps++) 44 = same, CCarEntity** walk 52, `char *p = &CarDamage(car)->...` re-evaluated after PlayEffect 68, `CRacer *racer` local 44 = same, `char *p` ptr-read form 68; the UpdateCarParts-only driver (build/agent_hk3_35/drv_upd.cpp) shows no diff rows for 0x23de0 (rows print for DetachNextPart only), so the remaining diff is unseen; suspect: the PlayEffect stand-in (this=EBX via asm xor esi/edi, the notes' "NOT yet reproduced") sets the post-call register homes (racer ECX vs EAX), and the phase-1 store form; best score 44; esc239: the decompdecomp rewrite below (index loops, re-read state tests) scores 42)
h18c (42 holds): the car at each place of FlashPart's and PlayEffect's parameter lists, header, stand-ins and all
callers changed together (20 builds): 42; the two words as one 64-bit id: 55; racer / words / damage / state in array
elements (34 forms): 42 at best.
f9a (42 holds): every row left is an EAX/ECX/EDX name from phase 1's PlayEffect set-up to the first load of
phase 2 (game racer=ECX, snapB=EDX, snapA=EAX, then damage=ECX / state=AL; ours EAX/ECX/EDX, EAX / CL); phase 2,
with the same calls, agrees. xmmclobber.py --gp: no callee pair differs. Tried in phase 1: snapA/snapB int locals
in either order 42 (same code), a `char s` local for the first state test 42 (same code), the detach as one
`||` test, a `char &` or a switch 68-72.

## 0x000241A0 RefillBoost

---- gamemodes_004.cpp before the merge (tools/filemerge.py) ----
FUNCTION: 0x000241a0
Racer in EDX; the slot-3 call is a tail jump.

## 0x000241D0 CB3GameMode::GetQueryValue

---- gamemodes_005.cpp before the merge (tools/filemerge.py) ----
Game-mode rule objects inside g_game whose races don't count towards the goals.

## 0x000242E0 CB3GameMode::RecordGoals

FUNCTION: 0x000242e0
(f8b: 25 -> MATCH with the function pinned in the driver, no source change; see the note under this one.
History: esc599: racer read through `CRacer *const *pr = &racer`, `CRacer *&`, `CRacer *const &` (to make it a non-enregistered param whose loads CSE late): all 25; permuter 600 s 25; push ebp/load of racer at entry instead of just before first use - lazy save; tried: early-return mode checks, forceinline helper for the racer block, progress pointer local, racer early returns, virtual caller using racer after the call; suspect: shrink-wrapping of a stack param's EBP home, see rules esc23 Lazy saves; best score 25; f7b: all 25: racer tests in a nested if, the mode test / the goal loop / the message stores as `static __forceinline` helpers, `if (set) {..}`, `CRacer *const racer`, a `shown` copy for the message, a second call site in the driver; our code is the game's except that `push ebp; mov ebp,[racer]` sits at entry, not in the block after the mode tests)
f8b lab (build/agent_f8b/gm, 11 builds): the entry `push ebp; mov ebp,[racer]` stays when any one part is
removed (the `!set` return, Slot44, Record, three of the mode tests, one racer test, the loop, the flag local).
Without the two message stores racer becomes an ESI register parameter (ret 4): unpinned, racer is a
register-candidate parameter that LTCG leaves on the stack, and such a parameter is loaded into its register in
the entry block. With the convention fixed (PIN_METHOD in harness/gamemodes/gamemodes_005.drv.cpp) the load and
the EBP save sink to the block that dominates racer's uses, as in the game. The game's 0x242E0 is in no vtable
and both callers (the slot-23 overrides 0x278B0 / 0x29DF0; the base slot holds NopArg 0x249B0) push both
arguments. Why the game keeps the convention fixed is open, so the whole-program link may still differ
(follow-up in docs/research/batches/f8b.md).

Link-only (g17; the form of g9's LinkOnly_MusicStreamUpdate / g11's LinkOnly_FxMemberPins): this function is NOT
in the image; nothing references it and /OPT:REF drops it. RecordGoals 0x242E0 keeps its DECLARED convention
in the game (this=ECX, event and racer pushed, ret 8) and, with it, the `push ebp; mov ebp,[racer]` sunk to the
block that uses racer. No image function explains that: both callers (0x278B0, 0x29DF0) are direct calls that
push both arguments, 0x242E0 is in no vtable and a raw dword scan of the image finds no pointer to it (g4), and
f8b's 11 builds show that an unpinned RecordGoals loads racer in the entry block whatever the body looks like,
while a function whose address is taken (R1) gets the game's code with no source change. So the original
took its address somewhere the linker removed (a virtual slot of a class that is never constructed is the
likely form). Whole-program link only: the harness driver pins it with PIN_METHOD.
