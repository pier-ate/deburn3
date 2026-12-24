k2v (Opus): world, traffic, game modes, app, assets, profile
2 new MATCH in src/ (0x19FFA0, 0x134D0), both also 0 in the link; 2 more score 0 in scratch builds and in the link
(0x13D10 shared header, 0x117520 another owner's file). Nothing lost in my TUs. No behaviour difference found.

va | insns | status | builds | note
0x134D0 | 331 | MATCH (56 -> 0) | ~60 | rule 3; link 0. Over the 40-build limit (it was falling)
0x19FFA0 | 258 | MATCH (3 -> 0) | 22 | rule 1; link 0
0x13D10 | 75 | NONMATCHING in src/, 76 -> 0 in scratch | 17 | merge item 1; link 0
0x117520 | 113 | NONMATCHING in src/, 17 -> 0 in scratch | 18 | merge item 2; link 0 (vehicle/, not my file)
0x1792F0 | 304 | NONMATCHING in src/, 9 -> 2 in scratch | 29 | lead 1 (ai/, not my file)
0x1C8F70 | 119 | NONMATCHING 8 | 30 | the planes are RwCamera frustum planes; left: the third plane's [out+0x38] store, 2 instructions early
0x166C90 | 56 | NONMATCHING 10 | 53 | over the limit. d->m_18C4 without FlowCopy gives the game's argument load, then ctx/rows swap EDI/ESI; with a `rows` local 5 rows are left
0x167150 | 65 | NONMATCHING 27 | 27 | scratch registers one step off from the index/keys load
0x1EFE0 | 361 | NONMATCHING 10 | 11 | five-row loops 719-1143, other CopyName forms 10 / 769
0x1B58E0 | 162 | NONMATCHING 47 | 60 | over the limit. The game holds the accumulator's high half in EDX and reloads m_pending
0x156AB0 | 163 | NONMATCHING 45 | 12 |
0x1A7910 | - | NONMATCHING 43 | 19 | left: `mulss k,[g_frameTime]` in the 2250 arm and one load position
0x126520 | 483 | NONMATCHING 54 | 19 | slots only: Vec4 Length's temporary shares `hinge`'s slot in the game
0x107950 | 369 | NONMATCHING 65 | 12 | ours keeps 0 in EAX at the loop head
0x1A20F0 | 465 | NONMATCHING 49 | 16 | m_69 stored before the pointer read: 10 rows without slots, but 110
0x1A4710 | - | NONMATCHING 5 | 19 | the two LOD products: ten helper forms give the same code; the scale in a local 41, both loaded first 156-164
0x1ADD60 | 361 | NONMATCHING 110 | 13 | shared i / j / material: same code; index read after the early return 126, `!= 0` flag 165 (40 rows without slots), int material 242
0x125E20 | 358 | NONMATCHING 141 | 13 | slip pair as struct or vector 152-198, rows in one struct 192
0x122500 | 94 | NONMATCHING 11 | 14 | the +0x1352 / +0x1164 stores; chained, helper and loop forms 15-41
0x1C340 | 485 | NONMATCHING 189 | 15 | `level = 0` after the id test puts `xor ebp,ebp` where the game has it, but 226 (`any` then leaves its slot); counters after both memsets 213
Read only, no build: 0x1A3470 52, 0x1AE340 89, 0x1F450 51, 0x23DE0 42, 0x19D400 26, 0x25CC0 18, 0x2C640 4, 0x122830 12,
0x19B890 15, 0x19F560 320, 0x1A3AE0 44, 0x1A6A30 6. Not attempted: 0x1AB820 211, 0x1A2B20 27.

RULES
1. A square the game does in place (`movaps x1,x0; mulss x0,x0`) where ours multiplies by a copy (`mulss x0,x1`): read the
   value back through CVec4's by-value accessors on both sides: `tv.z = t; tv.y = tv.GetZ() * tv.GetZ();
   tv.x = tv.GetY() * tv.GetZ();`. 0x19FFA0 3 -> 0, 0x117520 17 -> 0, 0x1792F0 9 -> 2. For 0x117520 every square needed it:
   x and y alone 9, with w too 0. Candidates: build/agent_k2v/sq.py -> sq.txt. Only `sq 1/0` rows are this rule; the
   `0/0` rows are other copies.
2. Quaternion to matrix: name the nine products one per line (xx xy xz yy yz zz wx wy wz), each from GetX()..GetW(), then
   write the rows in order. 0x13D10 76 -> 0.
3. Several loops that fill one array: one index declared before the first loop and counted on through all of them
   (`arrows[n].Set(..); n++;`), not walked pointers and not a new index starting at 8. 0x134D0 56 -> 0 (new index: 8).

MERGE ITEMS
1. include/core/matrix.h, CQuat::ToMatrix (about lines 501-523). 0x13D10 76 -> 0, harness and link. New body:
        CVec4 s = *this * SQRT2;
        float xx = s.GetX() * s.GetX();
        float xy = s.GetX() * s.GetY();
        float xz = s.GetX() * s.GetZ();
        float yy = s.GetY() * s.GetY();
        float yz = s.GetY() * s.GetZ();
        float zz = s.GetZ() * s.GetZ();
        float wx = s.GetW() * s.GetX();
        float wy = s.GetW() * s.GetY();
        float wz = s.GetW() * s.GetZ();
        CMatrix m;
        m.row[0].x = 1.0f - yy - zz;
        m.row[0].y = wz + xy;
        m.row[0].z = xz - wy;
        m.row[1].x = xy - wz;
        m.row[1].y = 1.0f - xx - zz;
        m.row[1].z = wx + yz;
        m.row[2].x = wy + xz;
        m.row[2].y = yz - wx;
        m.row[2].z = 1.0f - xx - yy;
        return m;
   Harness: all 18 TUs that call ToMatrix() built with it; no function in any of them changes except 0x13D10.
   Link: @@LINK@@
2. src/vehicle/playercarrumble.cpp, UnpackQuat 0x117520 (17 -> 0, harness and link):
     `float ww = w; ww *= ww;` -> `float ww = q.GetW() * q.GetW();`
     `1.0f - q.x * q.x - q.y * q.y - ww` -> `1.0f - q.GetX() * q.GetX() - q.GetY() * q.GetY() - ww`

LEADS
1. src/ai/ai_016.cpp AISplineEval 0x1792F0, 9 -> 2: `CVec4 tv; tv.z = ClampF(s->m_racer->m_t, 0.0f, 1.0f);
   tv.y = tv.GetZ() * tv.GetZ(); tv.x = tv.GetY() * tv.GetZ(); float t = tv.z, t2 = tv.y, t3 = tv.x;`. Left: the cube, where the
   game copies t2 and multiplies by t. 14 more forms of the cube: 2 at best. Not applied, not linked.
2. alignrun2.py: 0x126520 and 0x125E20 have dword runs on an 8-byte boundary in ours but not in the game (0x126520: 4 dwords,
   35 rows; 0x125E20: 2 dwords, 4 rows).

LINK
relink k2v_a (snapshot ltcgfull_i10 + trafficmodels, boottask, scratch playercarrumble): gained 0x134D0, 0x117520, 0x19FFA0.
It prints 0x62B00 as lost; that is the known two-symbol artefact (by decorated name it scores 0).
fullscore on i10: only 0x1AE340 is better in the link (89 / 87); 0x19F560 (320 / 417) and 0x1A20F0 (49 / 179) are worse.

CHECKS
progress --force and tuscore --cmp on both changed TUs: 58/66 and 20/20, 2 gained, 0 lost. gate k2v: 0 errors, 0 warnings.
branchmap --slack 0 on 18 of the 20 functions above (not 0x117520, 0x1792F0): no rows. switchcheck, argroles, constset --signpairs: nothing for
the functions they were run on. No harness file includes the two changed sources. storec was not run.

CHANGED: src/world/trafficmodels.cpp, src/app/boottask.cpp. No header, harness, config or symbols change; no splits; no new symbols.
Scratch: build/agent_k2v/, build/relink/k2v_a, k2v_h, k2v_i.
