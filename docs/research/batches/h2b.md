# h2b: physics/corona (continuation of h1b)

Result: src/physics/corona.cpp 28/54 -> 28/54, 0 lost, 8 functions improved. Two more functions (0x1839E0, 0x183BD0) are
a MATCH in a scratch build with merge item M1, which needs files this batch does not own. Final check: progress.py --force
--no-map physics/corona.cpp, then tuscore.py --cmp: 0 gained, 0 lost, nothing worse.

va       | size  | status (old -> new)            | attempts | note
0x1839E0 | -     | NONMATCHING 111 -> 6           | ~12 | MATCH in scratch with M1 (left: `push 1` at the Func_150480 call)
0x183BD0 | -     | NONMATCHING 12 (unchanged)     | 1   | MATCH in scratch with M1
0x17F360 | -     | NONMATCHING 163 -> 75          | ~85 | left: z's mulss operands crossed, loop-head pad behind it
0x183EF0 | -     | NONMATCHING 99 -> 64           | ~12 | rule A; left: vel1/d slots, carB m_vec reload
0x1868A0 | -     | NONMATCHING 170 -> 143         | ~18 | behaviour fix (below); left: car in EDX (game EDI), slots
0x180EE0 | -     | NONMATCHING 77 -> 62           | 31  | rule E; left: r->block loaded before the matrix copy
0x184590 | -     | NONMATCHING 148 -> 134         | ~14 | rule A; left: d in vel2's slot, our jolt tails merge
0x185360 | -     | NONMATCHING 483 -> 469         | 1   | rule A only (shared helper)
0x17E8A0 | -     | NONMATCHING 91 -> 85           | 26  | store order in FxAllocList; left: 255.0 loaded before the def store
0x181780 | -     | NONMATCHING 54 (unchanged)     | 21  | bit in BL / points spilled not reproduced (54-103)
0x182920 | -     | NONMATCHING 22 (unchanged)     | ~8  | see its annotation
0x183140 | -     | NONMATCHING 6 (unchanged)      | ~8  | see its annotation
0x187E40 | -     | not attempted (160)            | 0   | source, diff and earlier notes read only
0x184BE0, 0x1834E0, 0x181A80, 0x186030 | - | not attempted (210, 130, 301, 286) | 0 | budget spent on the above
Sizes (bytes, from build/ctxpack_h1b.md): 0x1839E0 0x1C2, 0x17F360 0x30C, 0x183EF0 0x699, 0x1868A0 0x308, 0x180EE0 0x24E,
0x184590 0x533, 0x17E8A0 0x557, 0x181780 0x172, 0x182920 0x389, 0x183140 0x395, 0x187E40 0x799; the others were not looked up.
Attempt counts marked ~ are from memory of the session. (What was tried for each function is in its annotation.)

## Behaviour bug fixed
0x1868A0: the draft added `vertical` (v, 1, v) to the car position, laying the scrape points 1 unit too high. The game writes
y = 0 at +0xF9. Read from the disassembly, not checked in the running game.

## Rules
A. CInput::JoltLarge expanded inline: `CInput *in` must be a PARAMETER of the forceinline helper (not a local = &g_game.input)
   and in->largeAmount[player] is indexed at every use (no level pointer): gives `lea ecx,[eax*4+level]` after the comiss.
   Evidence: 0x183EF0 99 -> 64, 0x184590 148 -> 134, 0x185360 483 -> 469; 0x11FC60 (playercarrumble) already MATCHes this way.
B. A push or register-argument load an instruction or two earlier/later than ours at a call = the callee's declared PARAMETER
   ORDER. Evidence: FxTrailSparks(fx, car) 50 -> 44 in 0x1839E0; HitSound(fx, type); Func_150480(flag, pos, t) makes 0x1839E0
   and 0x183BD0 match in scratch. esc292/f4c/f6a had called the 0x183BD0 rows a scheduling tie.
C. The walk pointer's base in a loop follows how the fields are referenced. 0x1839E0: s->type at every use instead of a local
   moved it to field 0 (76 -> 50). 0x17F360: a by-value setter storing x, y, z put it on v.z, as the game; z, x, y order put it
   on v.y (118). Seen in these two functions only.
D. One `for (int n = count; n; n--)` per list, each with its own variable, instead of `if (n) do {} while (--n)` with a shared n.
   0x1839E0 103 -> 76. Not general: in 0x180EE0 the same change made it worse (77 -> 93), in 0x181780 54 -> 59.
E. Inputs of an inlined transform in their own blocks fix the vector slots (esc667's scope rule): 0x180EE0 77 -> 70 -> 62.
   No effect in 0x181780 (54).

## Merge items
M1. CTrackAudio::Func_150480(const CVec4 *pos, float t, bool flag) -> (bool flag, const CVec4 *pos, float t). All of these together:
    include/audio/trackaudio.h:110; src/audio/audio_015.cpp:298 (definition, `useVolumeA` first), :794 and :816 (calls);
    harness/audio/audio_015.drv.cpp:91; src/physics/corona.cpp:2869 (`false, pos, t`) and :3786 (`true, pos, car->m_194`);
    harness/physics/corona.p407.cpp:39 (definition). Scratch evidence: corona 30/54 (build/agent_h2b/ov.py e1.py), run before the
    0x17F360 / 0x17E8A0 / 0x180EE0 edits; audio_015 43/48 before and after, 0x14E960 and 0x150480 stay MATCH (ova.py --swap).
M2. include/physics/corona.h: delete the three superseded declarations (lines 94, 182, 266; no definition or caller left in
    src/harness/include). They are kept because a shared header may only gain declarations here.
M3. Lead for src/vehicle/playercarrumble.cpp 0x117870: five more JoltLarge expansions, try rule A. Not tested.

## Checks not run
ltcgfull, the MVP link and the PC port build. 0x186E70 changed from a member (SFxBurstReq::Burst) to a __stdcall free function
(still a harness MATCH), nothing under port/, config/ or tools/ names the old symbol (grep).
The seven other src TUs that include physics/corona.h compile with it (plain CL, no /GL); their harnesses were not rebuilt.

## Other
Split corrections: none. New symbols.csv rows: none (the names of 0x186E70, 0x186BB0 and the 0x183B5E callee's signatures changed).
Files changed: src/physics/corona.cpp, include/physics/corona.h, harness/physics/corona.drv.cpp. Scratch: build/agent_h2b/.
