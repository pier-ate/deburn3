m6c (Opus escalation, wave i): HUD, prompts, panels, 2D library, menu screens, net: leads to finish. STATUS: done

3 new harness MATCH (0x4E450 35, 0x1C2790 19, 0x1C8F70 8), all three also match in the whole-program relink; 0 harness losses.
No other score changed (no plain C++ form with a lower score was found). "Builds" = distinct hand-chosen builds, from
build/agent_m6c/counts_<va>.txt.

va | size | status | attempts | note
0x0004E450 | HudDrawPopupBar | MATCH (35 -> 0) | 45 | block border by an assembler label, two volatile reads (font, size.x), both 0.5f from g_k3B1684
0x001C2790 | CFeSpriteDef::SetupTextBox | MATCH (19 -> 0) | 11 | rule 41 through one struct pointer with invSize written first; plain C++
0x001C8F70 | CLightRig::GetShaderLighting | MATCH (8 -> 0) | 19 | third light written out, a block border after its first store and one behind the light; no volatile
0x000FAE00 | DrawFePanelEx | NONMATCHING 54 | 60 (limit) | 22 again (equal arms); left the pair at 0xFB30C (game pos.x + size.x, ours reversed) in every form
0x00058F80 | Func_58F80 | NONMATCHING 255 | 12 | buf in a register with volatile spill, r / idx exposed or not (rule 60): 368-465
0x00015F10 | CB3Game::LoadStep | NONMATCHING 34 | 52 | borders, empty loops, dead ifs, switches all 34; needs a join where EBX is unknown on one edge
0x001C8510 | Set2DScissor | NONMATCHING 71 | 47 | 46 at 98/98 instructions and the right frame, with volatile fields: not kept; recipe in the FUNCTION note
0x0005CA10 | DrawGradientQuads | NONMATCHING 73 | 12 | axis scaling and dot product forms 73-259
0x00080BD0 | CExtrasCredits::Show | NONMATCHING 16 | 24 | 6 again with volatile stores (`shl ecx,4` one row late); label 17-37
0x001C1060 | FeWrapLine | NONMATCHING 15 | 12 | 13 with volatile `next`; label 22
0x0004E960 | LayoutSlantedText | NONMATCHING 8 | 26 | m4v's block changes 8-532; label in 14 places 8-128
0x001C1CB0 | FeTextRectsA | NONMATCHING 8 | 14 | twin of 0x4E960; label in 14 places 8-79
0x00103150 | CPoseMatrix::Pack | NONMATCHING 2 | 10 | last component packed with the tag store per arm 12-28
0x00056DB0 | CB3HUDScore::Prepare | NONMATCHING 3 | 50 | `pool ? zero : 0` gives a fresh xor (5) but in EAX with the pool in AX
0x00082010 | Func_82010 | NONMATCHING 8 | 7 | label / row order 29-52
0x00102610 | SendPlayerList | NONMATCHING 6 | 4 | label 6, 132
0x00054D90 | StrikePipDrawFar | NONMATCHING 8 | 6 | label 8-26
0x00056300 | StrikeIconSpinIn | NONMATCHING 6 | 6 | label 6-37
0x000FBF50 | CNetSession::ResetMessages | not-attempted (15) | 0 | diff read only: m3c, m2c and k4s tried the forms that fit
0x0015F5E0 | C_vt_003A9AB8::V02 | not-attempted (22) | 0 | diff read only: left are sete al/cl with the push order, operand order of 0.2 * [ebx+0x10]
0x000828F0 | Func_828F0 | not-attempted (2) | 0 | note read only: the first title in EAX, ours EDX
0x0004FCA0 | HudDrawBoostIcon | not-attempted (7) | 0 | note read only: EDI / ESI, ECX / EDX
0x0005C380 | StrikeSpriteDraw | not-attempted (122) | 0 | not reached
0x0005B670 | PromptDrawB | not-attempted (281) | 0 | not reached
0x00055150 | StrikePipDrawNear | not-attempted (67) | 0 | not reached
0x001C6850 | CFeTexDict::Alloc | (coordinator, m4v) | 0 | left alone

Not done from the task: rule 60 was tested on 0x58F80 only, not on every function here with a CONV_EXPOSE.

NEW MATCHING RULES
1. Block border without code: `__asm { name: }`, an assembler label with no instruction. The compiler keeps the border: a
   call's `add esp` is emitted in front of it, and nothing is scheduled across it. Evidence: 0x4E450 (27 without it;
   30 C++ forms leave a compare or change the registers), 0x1C8F70 (either border alone 6-8, both 0). 80 micro forms:
   build/agent_m6c/micro.py. Limits: the name is used once per function; not in a helper that is inlined twice; never a
   goto target (switches optimisation off, score about 2,000); it does not make the compiler forget a constant in a
   register (0x15F10). A label beside FP stack-slot copies often makes things worse (0x4E960, 0x82010).
   When a store stands too early or late against its neighbours, try the border between two stores AND behind the group:
   one border alone can show no change (0x1C8F70: after the first store alone 8, behind the light alone 6, both 0).
2. Rule 41 extended: when a run of fields is written through one struct pointer, include the first field of the run
   (0x1C2790: invSize through the same pointer, 19 -> 0).
3. "addresses map inconsistently" at score 2: the same constant read once through a named const object and once as a
   literal. Use the object everywhere (0x4E450, g_k3B1684).

UNUSUAL FORMS NOW IN src/
- include/core/conv.h: new macro BLOCK_BORDER(name), guarded `_M_IX86 && _MSC_VER < 1400`, empty otherwise (added
  declaration only). Used at 0x4E450 (1) and 0x1C8F70 (2).
- 0x4E450: two MATCH_VOLATILE reads, commented there.

BEHAVIOUR: branchmap --slack 0, constset, argroles and switchcheck on the three functions: no rows. fieldcheck.py skips
MATCH functions (0 checked), so it says nothing here. No behaviour difference found.

CHECKS
- progress --force --no-map on the 11 changed TUs, all of frontend/online and frontend/widgets, radialblur and vehicle_012
  (the users of render2d_005.cpp in harness/): whole tree 4042 / 4254 afterwards; that count includes other agents' edits
  in the shared tree. Not re-run: the other TUs that include conv.h (only an unused macro was added there).
- tuscore --cmp on the 11 TUs: 0 lost; gains are the three above plus the coordinator's 0x1C6850.
- annbind: no rows. gate m6c: 0 errors, 0 warnings.
- Relink build/relink/m6c_a (one of two; the 3 TUs with a MATCH) against build/ltcgfull_i15: 4031 -> 4033. Gained 0x4E450,
  0x1C2790, 0x1C8F70. Lost 0x458C0 (CVec4::operator/=, "not emitted"). The same row is "not emitted" in the relinks m3p_a,
  m3s, m4v_a and m4x_a. The i15 map does not list a CVec4 operator/= either, although its json says MATCH: probably the
  annotation's name changed after the snapshot. Cause not proven; no null relink was run.

SPLIT CORRECTIONS: none.
MERGE ITEMS: none needed. Rules 1-3 for docs/RULES.md and ltcg-matching.md.
SYMBOLS: none.
LEADS: scheduling-only rows elsewhere (a store or `add esp` a few rows early) are worth two or three builds with BLOCK_BORDER.

FILES: include/core/conv.h, src/hud/C_vt_003AB32C.cpp, src/cg1/render2d/render2d_005.cpp, src/cg1/movie/movie_005.cpp;
notes only: src/cg1/render2d/render2d_006.cpp, src/frontend/screens/screens_021.cpp, src/game/game_010.cpp,
src/game/gameobj.cpp, src/hud/hud_013.cpp, src/hud/strikeout.cpp, src/net/C_vt_003AC6E8.cpp, src/net/net_004_panelex.cpp.
harness/ untouched. Scratch: build/agent_m6c/.
