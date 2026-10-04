esc12: why harness matches are lost in the whole-program link (research)
=========================================================================
Full write-up: docs/research/ltcgfull-gap.md. Scratch: build/agent_esc12/ (lost.py, analyze.py, classify.py,
namemis.py, rows.json, classes.json, namemis.json, exp/ = data-escape experiments).
No src/ function bodies were edited, and git was not run.

HEADLINE
  ltcgfull 773 -> 1234 of 2240 annotated functions. Harness matches kept: 769 -> 1219 of 1707 (45% -> 71%;
  ltcggap against progress_full.log: 1234 of 1692, 73%).
  Steps: unresolved-address wildcard and own-TU symbol choice, 1018; /EXPORT of vtable slots, 1198;
  /EXPORT of other address-taken functions, 1234.
  One function lost by the export: 0x2A050 V51 (explained below, a real problem the export exposed).

FUNCTION TABLE (sampled and diffed; research, nothing re-decompiled)
va | size | status | attempts | note
0x0001A830 | - | MATCH after tooling fix | - | CRaceTask::Stop: 8 unresolved globals all at 0x10000000 -> mapping check failed (tooling)
0x00168A40 | - | MATCH after export | - | OnMessage@C_vt_003A9C3C: no vtable in link -> custom conv (arg in ECX); /EXPORT fixes
0x00019FB0 | - | NONMATCHING (ltcgfull) | - | IsNearZero(float) inlined away; lookup picked render/skids IsNearZero(CVec4&)
0x000877D0 | - | NONMATCHING (ltcgfull) | - | screens_026 ScreenSetMask: callers 0x87600/0x87790 absent; RefreshButtons' callee 0xD4700 absent (R7b align pad)
0x00087AD0 | - | NONMATCHING (ltcgfull) | - | screens_026: callees 0x87900/0xE54F0 absent -> standard calls; this in ESI not EBX
0x00018170 | - | NONMATCHING (ltcgfull) | - | CInput::Update: callee 0x19A10's convention (EDX+stack) not reproduced
0x00029B40 | - | NONMATCHING (ltcgfull) | - | CModeCOnline::ResetState: original this=ECX, ours EAX; all callers in src (category 5)
0x00027D50 | - | MATCH with typed+escaping globals | - | gamemodes_009 V01: data-escape experiment (d)
0x000218A0 | - | NONMATCHING (ltcgfull) | - | CInput::InitDevices calls CPadDevice::Reset = CXInputPad::Init 0x1B5000 (name mismatch, c)
0x00135710 | - | NONMATCHING (ltcgfull) | - | CSoundMgr::Slot1: tail-jumps ResumeVoices 0x1CA710, whose convention is ECX in the original and EDI in ours

CAUSE DISTRIBUTION of the 488 harness matches still lost (build/agent_esc12/classes.json)
   15  symbol: not emitted (14) / ambiguous (1)
  316  (a) a game callee is not in src -> standard call instead of its custom convention
   34  (c) a callee is in src under a different mangled name (47 callees)
   78  (a) direct callers are not in src
   21  (a) transitive: the callee is in src but has absent callers
   19  (b) context complete, but a caller or callee in src differs (stand-in/real mismatch)
    4  (d) context complete and matching -> undefined data globals (0x27D50 proven by experiment)
    1  instructions equal, mapping only (0x1B3190)
  Before the fixes: 239 more were the tooling bug, 180 vtable-slot functions and 36 callbacks with no address taken.
  (e) inlining budget: not seen in any sample.
  15 functions match in ltcgfull but not in their harness, i.e. the harness context is wrong (9 in cg1/online/C_vt_003AC6F8).

TOOLING FIXES (tools/ltcgfull.py, tools/harness.py)
  - harness.compare(..., unresolved=(lo,hi)): new-side addresses in the PE header page are wildcards in the 1:1
    mapping check. Default off, harness unchanged (worldtime harness re-run: 10 MATCH, as before).
  - ltcgfull: pick the candidate symbol from the TU's own object when a name has several (map Lib:Object column).
  - ltcgfull: second link /EXPORTs the decompiled address-taken functions (vtable_slots.csv; aligned dwords in
    non-code sections; imm32 of push/mov in code). C names are exported undecorated. Flag: --no-export.
  - ltcgfull: --reuse, --relink; build/ltcgfull/link.log keeps the unresolved-symbol list.
  - build/ltcgfull.log regenerated (full run, 70 s).

NEW RULES (docs/research/ltcg-matching.md "Whole-program link (ltcgfull) versus harness", one line in RULES.md)
  R-ltcgfull-1: an /EXPORTed function keeps the standard convention like an address-taken one (vtable, callback);
               without its vtable or table in the link, LTCG gives an uncalled function a register convention.
               Evidence: 0x168A40 and 180 vtable slots.
  R-ltcgfull-2: whether a global's address escapes changes store scheduling and aliasing. An undefined external
               behaves as non-escaping, and /alternatename storage doesn't help. Evidence: 0x27D50 matches only
               with typed definitions plus address-taking.
  R-ltcgfull-3: one function, one name. A call under another class view or signature stays unresolved in the
               whole-program link, and harness stand-ins hide it. dupsyms.py can't see it.

SPLIT CORRECTIONS
  none.

MERGE ITEMS for header owners (definition first, then the name the callers use; full list in docs/research/ltcgfull-gap.md)
  0x1B5000/0x1B50C0/0x1B5120 CXInputPad::Init/SetLargeMotor/SetSmallMotor vs CPadDevice::Reset/... (game/input.h vs cg1/xinputpad.h)
  0x135350 CSoundMgr::ApplyOptions(const CGameOptions*) vs ApplyOptions(const SGameOptions*)
  0x156F20 DrawMeshNormals __cdecl vs __stdcall
  0x1AD4A0 WorldSectionAt returns int vs char
  0x120470 CVehicle vs CPlayerCar::SetVelocityRatios; 0x1575F0 CIdList vs CTrackList::Find; 0x19B440 CMeshBatch vs
  CWorldObject::Relocate; 0x1A06F0 CTrafficCar vs CTrafficRoute::Unlink; 0x1A3970/0x1A3A80 CTrafficWorld vs
  CTrafficNet::ReleaseCar/FreeRoute; 0x1C67D0 CSpriteView vs CHudView::Render; 0x1CCDD0 CVoice vs CSound3D::IsPlaying;
  0x1CE1F0 CAudioStreamPool vs CSoundPlayer/CSoundStreams::StopAll; 0x2D510 CSeries vs CSeriesNextView::Slot5
  31 more (names differ completely): build/agent_esc12/namemis.json
  Duplicate definitions hidden by /FORCE:MULTIPLE: IsNearZero (worldtime vs render/skids), CSoundMgr::StopAll
  (C_vt_003AD174 vs audio_002), CRaceProgress::LapProgress (score vs hud_004).

STRATEGY
  1. Decompile callees bottom-up, with callers alongside. Hot absent neighbours: 0xCCC90 (27 lost functions),
     0xCBE40 SetPromptTexts (25), 0x63670 CFrontEnd::Reset (18), 0xD4700 (18), 0x2B690 (14), 0x27DE0/0x284E0 (12),
     0x1C1B20 (11), 0x1AE340 (11).
  2. Header merge pass for the 47 name mismatches (cheap, and every one is a real final-link bug).
  3. Data pass: define the 809 unresolved C++ globals with their real types in their owner TUs, and take the
     addresses the game takes.
  4. Re-check the 15 harness-only nonmatches and the 19 category-5 functions: their stand-ins are wrong.

PROPOSED symbols.csv ROWS
  none (no new addresses identified).

PROGRESS.md: not updated (coordinator). ltcgfull now reports 1234/2240.
