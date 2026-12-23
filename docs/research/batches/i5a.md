i5a (Opus escalation): AI, audio, scoring, source work
======================================================
STATUS: complete (whole-program relink result at the end)

3 functions improved, no new MATCH, 0 lost. Sum of the three: 967 -> 213.

va | insns | status | attempts | note
0x13DE10 | 449 | NONMATCHING 545 -> 76 | ~450 | UpdateLayerGroup; rules 1-4; every register is now the game's
0x177B90 | 420 | NONMATCHING 268 -> 37 | ~2,200 | CalculateEdgePosition; rules 5-7; two spots left, both unmoved by ~60 forms each
0x175B10 | 405 | NONMATCHING 154 -> 100 | ~1,300 | UpdateTarget; rule 7
0x169540 | 406 | NONMATCHING 424, unchanged | 421 | whole function rewritten with SetState / EndTask / SteerOut / WaitOrEnd helpers: 595 at best. Open point as
         before: the post-switch block sits behind case 2's StartPass call in the game
0x195DD0 | 440 | NONMATCHING 489, unchanged | 235 | one box helper per car 365 (slots masked) against 326; plain forms 317 (only stack-slot ties move). Read
         from the game: centre, the traffic centre and d share the slots [esp+0x18/0x1c], so each car's box has its own scope
0x176AF0 | 467 | NONMATCHING 97, unchanged | 250 | 60 orders of the step-result block, all 113 or worse
0x176290 | 440 | NONMATCHING 322, not tried again | 0 | i4a's 1,515 forms already cover the arms and the hop loops
0x16D420 | 960 | not attempted

SWEEPS (none of these gave a MATCH)
- Parameter order (i4v's porder), 39 functions: no gain. Large functions were cut by the 100 s limit.
- Struct / vector copies (copysweep), 39 functions: no gain.
- callsweep (new, build/agent_i5a/callsweep.py: every value-returning call, and every assignment, through a temporary or a setter),
  33 functions: one gain, 0x177B90 268 -> 219. It was not used as found; it pointed at rule 5.
- Random climber, 150 s each, on 0x169D70 0x1959A0 0x178630 0x175190 0x152400 0x1CC910 0x16A3E0 0x1CC130 0x1987A0 0x136610: no gain.
  0x154A70: its own measure fell 135 -> 68.75, but its build does not reproduce tuscore's 28, so nothing was taken from it.
- Not looked at beyond these sweeps: 0x16C4B0 0x149B30 0x13FE10 0x178630 0x16A3E0 0x16FCD0 0x175190 0x1CC910 0x1CC130 0x154A70 0x16EC70
  0x146530 0x171E30. 0x192EA0's harness difference (42 against 30 in the link) was not found.

RULES
1. Two-return inlined helper: `float v = Helper(..); vol = v;` (own local, then the variable) gives the game's `movaps xmm5,xmm0` after the
   inlined body and its XMM homes. `vol = Helper(..)` writes the returns into vol directly (0x13DE10: 294 -> 184, both helpers -> 141).
2. A stand-in with an opaque call for a leaf that touches no XMM register hides that the callers keep floats across it: look for
   constants loaded BEFORE the call in the game and after it in ours. The real CVoice::IsPlaying body: 353 -> 294.
3. A generator step (`a = (a << 16) + ((a >> 16) + b); b += a;`) written as an inlined helper on a struct pointer stops the later read of
   `layers->m_randA` from being forwarded, which gives the containing pointer its register (331 -> 281).
4. Table walk: the displacement base of the walked pointer follows the pointer variable. `p` itself stepped by the record size puts it at the
   first field used; a config pointer with `p = cfg->member` in the body put it at the middle one (184 -> 146).
5. Two full copies of a function's tail in the game, one per arm of an if: an inlined helper called once in each arm. Statements after the if,
   or written out in both arms, are merged (32 tail forms of i4a, 268 at best). 0x177B90: 268 -> 161. The helper takes the table and two
   indices; it reads p[from] again at the end instead of keeping a `base` copy.
6. Walk loops over (segment, node): the node is an unsigned short assigned directly in each arm. A `next` temporary is wrong in either type:
   as a dword it loses the `mov ax,[m]; movzx esi,ax` at the join (97), as an unsigned short it makes VC strength-reduce the loop (376).
   Neither half of the change helps alone (node 395, no temporary 378, both 56), so single-change sweeps miss it.
   A segment pointer written `&g_roadSegs[id]` at every use instead of through a local: 54 -> 37.
7. The game loads the planner's +0x1D4 / +0x1D8 again where VC would keep the value. As in the matched twin 0x1778C0, only a MATCH_VOLATILE
   read reproduces it: 0x177B90 142 -> 97, 0x175B10's link-1 walk (alone 159, the full row path in the clear walk alone 202, both 100).

UNSAFE OR DEBATABLE FORMS (please review)
- MATCH_VOLATILE reads: one in 0x177B90, two in 0x175B10 (WalkToDriverAgain). No change of behaviour.
- WalkToDriverAgain repeats WalkToDriver's loop with volatile reads. A shared loop helper keeps 100 only when it serves the second walk alone.
  With WalkToDriver for both links and the other changes kept it is 202, so to drop the volatile walk revert the clear walk too (154).
- No dead temporaries and no uninitialised reads added.

BEHAVIOUR BUGS: none found. switchcheck printed no rows for the two TUs, constset, argroles and storec --sites none for the three functions.

MERGE ITEMS
- harness/audio/soundcore.standins.h has an opt-in SOUNDCORE_REAL_ISPLAYING (real CVoice::IsPlaying body). The default is unchanged, so
  harness/score/score.sfx.cpp and the other users are not affected. Used by vehicleaudio.drv.cpp and audio_015.drv.cpp.
- No shared header under include/ was changed. No symbols.csv rows.

CHECKS
- audio/vehicleaudio: 23/25, 0x13DE10 better, 0 lost. audio/audio_015: 45/48, no change. ai/ai_016: 74/83, two better, 0 lost.
- annbind: no rows for the two source files.

FILES CHANGED
src/ai/ai_016.cpp
src/audio/vehicleaudio.cpp
harness/audio/soundcore.standins.h
harness/audio/vehicleaudio.drv.cpp
harness/audio/audio_015.drv.cpp

WHOLE-PROGRAM RELINK
build/relink/i5a, on build/ltcgfull_i3, ai_016 and vehicleaudio replaced: 0 gained.
Scores in the link, before -> after: 0x177B90 377 -> 37, 0x175B10 154 -> 100, 0x13DE10 510 -> 78.
The scorer prints 3838 -> 3836, "lost" 0x3D690 and 0x103F50. Neither file is mine, and both are the known artefacts of this snapshot
(functions renamed since; another report of this wave, i5x's null relink, shows the same two). I did not run a null relink myself; a second
relink with ai_016 alone (build/relink/i5a_ai) lists the same two.

NOT RE-RUN: the other drivers that include soundcore.standins.h. Their text after the preprocessor is unchanged (the new body is behind an
#ifdef only the two drivers above define), but no build of them was made to confirm it.
