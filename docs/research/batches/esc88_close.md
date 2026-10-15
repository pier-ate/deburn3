esc88_close report (Opus escalation, near-miss round)

Before counts (build/progress.json / progress.py): screens_019 14/19, flow_019 3/9, C_vt_003AB5A0 4/9,
C_vt_003ABF04 14/21, widgets_002 10/20, moviegains 1/3, C_vt_003AB580 0/3, C_vt_003AC0A4 (variants only),
widgets_006 (variants only).
After counts (progress.py --force per TU): screens_019 15/19 (+1), flow_019 4/9 (+1), C_vt_003AB5A0 4/9,
C_vt_003ABF04 14/21, widgets_002 10/20, moviegains 1/3, C_vt_003AB580 0/3. No MATCH lost (the transient loss of
0x801D0 in screens_019 was fixed before keeping the change).

Item 1: Release 0xD5AD0 stand-ins.
Original call sites that read ECX (the widget) after `call 0xD5AD0` before writing it (build/agent_esc88_close/ecxuse.py):
0x7FA94 (0x7F9D0 screens_019), 0xA7A2E..0xA86AF (online_004: its stand-in already has the shift+divide form),
0xA90BA (0xA8F80, already MATCH), 0xB439A/0xB4410 (0xB4350, esc84), 0xCCEBE (0xCCC90 C_vt_003AB5A0 `mov ebx,ecx`).
Every other direct caller reloads ECX, so the other ~15 stand-ins are left as they are (they only matter where
a caller keeps a value in EAX/EDX across the call).

va | size | status | attempts | note
0x7F9D0 | 0x248 | MATCH (score 13 -> 0) | 2 | screens_019 Release stand-in -> `sink <<= this` (keeps ECX for the game's `push ecx`) + `sink = a / b` (the real loop clobbers EAX/EDX; without it 0x801D0 kept `kind` in EDX instead of ESI and was lost)
0x6DAC0 | - | MATCH (address map -> 0) | 3 | per-player stores through a TU-private SLobbyRaceBlock view over g_fe_463B0C (count +0, ids +0x64 = 0x463B70, raceArgs +0xA4 = 0x463BB0): one object, so the loop bound reloads 0x463B0C; harness storage laid out at the game's offsets (.hpair$a..$f; arrays are 8-aligned, so a 4-byte pad goes first)
0xCCC90 | 0x265 | NONMATCHING (62 regalloc, unchanged) | 1 | AB5A0 stand-in changed to the same leaf+divide form (more faithful, count unchanged 4/9, kept); remaining diff is EBX/EDI for the zero register and XMM order, not the call
0x8AB50 | 0x113 | NONMATCHING (8 regalloc, unchanged) | 1 | game uses EDX after Release where ours uses ECX; leaf form in ABF04 changed nothing; reverted
0x70ED0 | 0x112 | NONMATCHING (2 moved) | 0 | not a Release cause: `push 0x550cb0` for 0xD4700 comes after `mov edx,3` in the game
0x714A0 | 0x14F | NONMATCHING (7 rows, unchanged) | 4 | Release is a VIRTUAL call here (`mov eax,[0x550CB0]`), so the stand-in body is irrelevant (tried leaf: same); mask re-read in the body / hi-load after m_active: 22-25 rows; reverted
0xCD560 | 0x80 | NONMATCHING (7 rows, unchanged) | 1 | FreeInline(mem, layer) instead of Free: identical diff (game hoists only layer*16, adds +4 in the loop); reverted
0xEEFD0 | 0x82 | not-attempted | 0 | same cause as 0xCD560
0xD4080 | 0xF8 | NONMATCHING (diff read) | 0 | XMM regalloc only; the note already lists 10+ tried forms
0xB2350 | 0x9F | NONMATCHING (diff read) | 0 | game: `push edi; mov ecx,K; xor al,al; push 2` (first arg pushed after ECX/AL set-up); every matched SetPromptTexts caller pushes the id first (0x94860, 0x75DB0, 0x87C30): the 2 is probably computed late (an inlined wrapper parameter?); FeSetPrompt inline was tried before
0xE2780 | 0x5F | NONMATCHING (14 rows, unchanged) | 1 | 6 variants (veh-first, ternary, explicit inline, if/else, id local): 14 or 30; m_index load stays hoisted above the flag test
0x739F0 | 0xF0 | NONMATCHING (unchanged) | 1 | the game does `cmp mine,other` BEFORE the Kind 0x12 store (push esi/pop esi wrapped round that store), then v in ECX; v computed before the store (ternary, chain, default, bool flags): 16-17 rows vs baseline; reverted
0xB6BB0 | 0x124 | NONMATCHING (unchanged) | 3 | cause is the callee 0xB6D00 convention (game first=AL this=ECX; ours this=EAX first=CL). Tried: parameter order (count, points, first) in header+src: identical; body first-use variants on 0xB6D00 (counter pointer, no self, col first): 26-34 rows; removed the driver's two spurious direct AddTallyRow calls (the game has only the two in 0xB6BB0): no change, kept
0x991F0, 0xAB850, 0xBC3E0, 0xF9240, 0xF9320, 0xA4BC0, 0xC8BF0, 0x7C060, 0xED960 | - | not-attempted | 0 | budget; esc84's one-line causes stand

Totals: 2 MATCH (0x7F9D0, 0x6DAC0) / 12 attempted / 19 assigned (+ the stand-in sweep).

New rules (docs/RULES.md esc88 line, docs/research/ltcg-matching.md "esc88_close"):
1. A leaf stand-in reproduces the real callee's whole register footprint: Release 0xD5AD0 keeps ECX and clobbers
   EAX/EDX -> `sink <<= (int)this; sink2 = sink3 / sink4;`. Shift alone matched 0x7F9D0 but lost 0x801D0.
2. Loop bound reloaded after per-element stores = the stores go through a pointer derived from the bound's own
   global (one object). A TU-private view macro over the first global plus contiguous harness storage reproduces it
   (0x6DAC0). Arrays in grouped data sections (.x$a/.x$b) are 8-aligned: pad so an int lands at 4 mod 8.
3. Before editing a stand-in for "ECX kept" reasons, scan the original call sites for an ECX read after the call
   (build/agent_esc88_close/ecxuse.py); virtual calls through the vtable are unaffected.

Merge items:
1. (frontend online headers: onlinefe.h, screens_C_vt_003ABF34.h, screens_C_vt_003ABE74.h, toursetup.h owners)
   0x463B0C..0x463BCF is one object (count, 8 CgsID pairs at +0x64, 8 race args at +0xA4); flow_019.cpp now has a
   TU-private SLobbyRaceBlock view `#define g_lobbyRace (*(SLobbyRaceBlock *)&g_fe_463B0C)`. A shared aggregate
   should replace g_fe_463B0C, g_fe_463B70/74, g_lobbyServiceId (0x463B70) and g_tourRaceArgs; note that
   STourSetup::cls[45] (0x463B2C..0x463BE0) overlaps the same range, so the online and tour layouts are a union.
2. (harness/frontend/screens/screen_standins.h owner) SS_D5AD0's Release (`g_ssClob(); m_active=false;`) calls out;
   the real one is a leaf (keeps ECX, clobbers EAX/EDX). No current NONMATCHING caller in its includers (ABED4,
   headdu, moviegains, screens_016) reads ECX after the call, so it was left; switch it to the esc88 form if a
   caller needs it.
3. The other per-driver Release stand-ins (C_vt_003AC200, flow_003, ABECC, ABF94.widgets, eatos (already shift),
   ABE24, ABE4C, ABF04, ABF44, AC0E8 (already shift), screens_014, screens_017, AB4A0, AB5A8) were left: none of
   their NONMATCHING callers reuses ECX after the call (scan above).

Split corrections: none. symbols.csv rows: none (no new addresses).

Files changed:
harness/frontend/screens/screens_019.drv.cpp
src/frontend/screens/screens_019.cpp (0x7F9D0 annotation)
src/frontend/flow/flow_019.cpp
harness/frontend/flow/flow_019.drv.cpp
harness/frontend/widgets/C_vt_003AB5A0.drv.cpp
harness/frontend/widgets/widgets_002.drv.cpp
docs/RULES.md
docs/research/ltcg-matching.md
(edited and reverted to identical text: include/frontend/C_vt_003AB488.h, src/frontend/widgets/widgets_002.cpp,
src/frontend/widgets/C_vt_003AB580.cpp, harness/frontend/screens/moviegains.drv.cpp,
harness/frontend/screens/C_vt_003ABF04.drv.cpp)
Scratch: build/agent_esc88_close/ (callers.py, ecxuse.py, variant files).
