h8p: menu drawing, world, core, game modes (Opus)

Matched 3, improved 6, of 41 assigned (16 had variants built, 18 were only read, 7 not reached). "generated" = variants built from a source template in scratch copies
(build/agent_h8p/hc.py), never the permuter. Every changed TU: progress.py --force --no-map, then tuscore --cmp against
the scores saved before the first edit: 0 lost, no DRIFT.

va | size (insns) | status (old -> new) | attempts | note
0xF9410 | -   | MATCH (117 -> 0)          | 267  | DrawFeIconSprite (render_007): rotation helper returning CMatrix2D by value; palette helper widens the index to int before the flush test
0x2AF10 | -   | MATCH (90 -> 0)           | ~200 | SyncSnapshotToSession (gamemodes_013): CONV_EXPOSE(changed) dropped, `changed = true` first in each arm, local count read first
0x1CBC0 | 215 | MATCH (283 -> 0)          | ~1300| IsCarEarned (profile_001): see rule 1
0xF5D50 | 499 | NONMATCHING (375 -> 130)  | ~190 | DrawGlobeBackdrop (fe3d): AssignRef in the vertex helper. One cause left: the game pops Rotation's slot (add esp,4) before the first TransformPoint, ours at the end of the quad, so every [esp+n] of the first quarter is 4 off
0x134D0 | 331 | NONMATCHING (242 -> 153)  | ~700 | CBootTask::Render (boottask): left: splat slots and XMM homes
0xF59B0 | 176 | NONMATCHING (234 -> 134)  | ~130 | DrawGlobeQuads (fe3d): the first strip still hoists the quad address
0xF8B90 | 308 | NONMATCHING (389 -> 296)  | ~1540| DrawTextSpriteCb (render_005): shadow offsets built in place; left: frame 0x114 vs 0x134
0x19D400 | -  | NONMATCHING (168 -> 134)  | ~1000| SampleLight (worldstream): BlendCorner helper over references; left: b / c slots crossed
0x25CC0 | -   | NONMATCHING (31 -> 18)    | ~450 | gamemodes_007: Max called directly instead of GmMax

Tried, source unchanged (score of the best form that was not applied in brackets):
0xF6B40 | - | 149 [130] | ~400 | BuildFeTextRects: `scale.x *= tail->invWidth`, pos assigned after its declaration and stepped in place, no CONV_EXPOSE(pos), kern through g_font->Find(' '). Not applied: 15 harness files mention render_004.cpp and the widget harnesses were not rebuilt. Form in build/agent_h8p/f6c.best. Similar matched function: BoostGlowLayout 0x4B280
0x1C340 | 485 | 301 [274] | 516 | not applied: gets no closer to the game's frame; note added
0x1A20F0 | 465 | 148 [142] | ~120 | not applied: the store order moves away from the game's in the racer-view arms
0xF9850 | - | 40 | 781 | no form better
0x156AB0 | - | 61 | 1348 | no form better
0x1F450 | 162 | 51 | 227 | no form better; the game treats case 3's loop differently from case 2's although their code is equal
0x19DDF0 | - | 25 [29] | ~80 | rewritten forms are worse
Looked at (listing against ours) but no variant built: 0x18B250, 0x1A3AE0, 0x1A3470, 0x189D50, 0x19B1E0, 0x24400,
0x23DE0, 0x22F60, 0x2A180, 0x2A720, 0x17C170, 0x17CBB0, 0xF29B0, 0xF9CE0, 0x6BC40, 0x13D10, 0x11900, 0x12AC0.
Not reached: 0xF7C20, 0xF7710, 0xF86A0, 0x18A170, 0x19B890, 0x1A1E0, 0x6B920.
Annotations: updated for the nine changed functions and 0x1C340. The other tried functions (0xF6B40, 0x1A20F0, 0xF9850,
0x156AB0, 0x1F450, 0x19DDF0) have no note in the source yet; the lines above are the record.

NEW RULES (evidence)
1. Function returning a bool from a switch (0x1CBC0, 283 -> 0). When the game holds the result in AL from before the
   switch, and the other values sit in ECX and later registers, every case sets one `earned` variable and breaks to one
   return. `return cond` per case gives setcc and swaps AL / ECX. Three details, each needed for the MATCH:
   - `int arg = cond ? f() : table[i]; return arg;` gives `mov eax,[..]; mov ecx,eax`; two returns, or `?:` straight in
     the return, load ECX directly (27 vs 2).
   - an exit from a loop whose flag is already false: `break` unrolls the loop (84), `earned = false; break;` jumps to
     the wrong exit (2), `goto done` is the game's (0).
   - with loops in a `bool all` helper the result needs an extra register (74-87); open-coded loops do not.
2. Vertex stores: when the game keeps each vertex's stores together and ours groups them by value and hoists the array
   address, store the colour (and x, y) through AssignRef (include/core/assign.h) and read the global pointer once into a
   local in the helper: 0xF5D50 375 -> 158 in one step, 0xF59B0 234 -> 134.
3. CONV_EXPOSE / CONV_STACK pins can be wrong: 0x2AF10 (a local bool), 0xF59B0 (`where`) are closer without them.
4. Call Max / Min directly, not through a forceinline wrapper (0x25CC0 31 -> 18; same as h4b).
5. A palette index widened to an int local before the flush test gives the game's late movsx (0xF9410).
6. Two nested loops over one array where the game steps an outer slot by two elements: `cursor = pair; pair += 2;`
   (0x134D0).

BEHAVIOUR: no difference from the game found in our code (fieldcheck / constset were not run over the large functions
that were only read or not reached). In the game itself, IsCarEarned's kinds 0xC and 0xD succeed only
through their counters (>= 20, >= 10): when every flag is set the result is still false (0x1CDC1, 0x1CDF1). Kept, and
commented in the source. The kind 6 sum in 0x1CBC0 read two globals in the other order (datacheck.py); fixed.

FORMS NOT USED: 0x25CC0 scores 14 with a ModeScores() helper, but that form emits `shr / test 1` where the game does not.

MERGE ITEMS: none (no include/ change). symbols.csv rows: none. New XDK functions: none. Split corrections: none.

HARNESSES THAT LINK A CHANGED FILE, rebuilt and compared: render_022, C_vt_003AB4E0, playercarrumble: unchanged. Their
"before" scores came from the last builds on disk, which may already have contained the render_007 change.

CHANGED FILES
src/frontend/render/render_007.cpp
src/frontend/render/render_005.cpp
src/frontend/render/fe3d.cpp
src/gamemodes/gamemodes_013.cpp
src/gamemodes/gamemodes_007.cpp
src/app/boottask.cpp
src/profile/profile_001.cpp
src/world/worldstream.cpp
