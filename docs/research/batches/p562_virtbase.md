p562_virtbase report (2026-10-13)

TABLE (va | size | status | attempts | note)
0x136F80 | 544 | MATCH (harness), final differs (convention now ECX; rest is CgsIDFromString inlining/regalloc, other cause) | 1 | CVehicleSound::Init (slot 0), was CVehicleAudio::InitCommon; body now uses `self = (CVehicleAudio *)this`
0x1372F0 | 368 | MATCH (harness), final differs (other cause) | 1 | CVehicleSound::Update(int racer) (slot 1), was CVehicleAudio::UpdateCommon
0x148EE0 | 512 | MATCH (harness), final differs (jump-table/case layout, +0xA in a ja; not convention) | 1 | CVehicleSoundSet::Play (slot 0), was ::Load
0x27670  |  80 | MATCH (harness), final masked-equal (was differs) | 1 | CModeSlots::V01 (slot 1), was ResetSlotsAndFlag; callers 0x24770 0x26CC0 masked-equal; 0x25FD0 final still differs (other cause)
0x7B730, 0xAFBE0, 0xBF5F0, 0x6C8B0, 0x7B4D0, 0x2A5D0, 0xCCF00, 0xE4840 and the rest of the 72 detect_c1 list | - | not attempted (not the rule) | 0 | callers are flow/state methods of OTHER classes calling a screen object's member (0xAFBE0, 0x7B730: callers in 0x3AC1CC/0x3AC104 vtables; 0xBF5F0 called by its own class's slot 0), or free functions (0x6C8B0, 0x7B4D0, 0x2A5D0), or this=ECX plus EDX (0xCCF00, 0xE4840). No same-slot-in-several-derived-classes pattern. Others in the list were already identical/masked-equal.

TU COUNTS (harness, before -> after, none dropped)
audio\vehicleaudio.cpp 15/25 -> 15/25; vehicleaudioai.cpp 6/9 -> 6/9; vehicleaudiomgr.cpp 2/3 -> 2/3 (needed stand-ins, see below);
audio_014 28/53 -> 28/53; audio_022 0/2 -> 0/2; C_vt_003AD188 42/50 -> 42/50; ai\C_vt_003B1204 7/13 -> 7/13; gameobj 44/53 -> 44/53;
vehiclemodel 21/34 -> 21/34; audioengine 56/80 -> 56/80 (cached);
gamemodes_007 64/76; _009 11/12; _011 6/8; _013 61/75; _014 1/1 (all unchanged);
every other modes007.h includer re-run (C_vt_003AC148 2/3, C_vt_003ABE6C 2/3, C_vt_003B122C 13/21, C_vt_003AC6E8 34/58, render_006 3/11, score* 49/73 etc., crashprops 13/21, C_vt_003B1108 16/31, playercarrumble 24/58, surfaces 15/36, vehicle_005 9/13, trafficmodels 31/66): unchanged.
Whole tree (build/progress.json merged) 2596 / 4245, cmp.py vs build/esc56_before.json: LOST 0, GAINED 0.

FINAL LINK (build/finallink_p562, finaldiff): identical / masked-equal / differs / not emitted = 466 / 1049 / 2638 / 93
(esc56 last: 471 / 1053 / 2629 / 93). The tree has other agents' concurrent edits since that run, so the drop is not attributable to
this batch; the specific functions: 0x27670 differs -> masked-equal; 0x136F80/0x1372F0/0x148EE0 now take this=ECX in the link (finaldiff
--show), their remaining diffs are other causes. Not investigated further.

FILES CHANGED
include/audio/vehicleaudiomgr.h   (SHARED: merge item) CVehicleSound: Init/Update now non-pure virtual (own slot 0/1); CVehicleSoundSet: Play non-pure (own slot 0), Load removed -> inline forwarder; CVehicleAudio/CVehicleAudioAI InitCommon/UpdateCommon -> inline forwarders to CVehicleSound::Init/Update
include/gamemodes/modes007.h      (SHARED: merge item) CModeSlots: ResetSlotsAndFlag -> virtual bool V01() + inline forwarder
src/audio/vehicleaudio.cpp        bodies of 0x136F80 / 0x1372F0 rewritten as CVehicleSound::Init / Update with `self` cast
src/audio/audio_014.cpp           0x148EE0 renamed CVehicleSoundSet::Play
src/gamemodes/gamemodes_007.cpp   0x27670 renamed CModeSlots::V01
harness/audio/vehicleaudio.drv.cpp        removed pins on UpdateCommon/InitCommon
harness/audio/vehicleaudioai.drv.cpp      stand-ins renamed to CVehicleSound::Init/Update, pins removed
harness/audio/vehicleaudiomgr.drv.cpp     added stand-ins CVehicleSound::Init/Update, CVehicleSoundSet::Play (its vtables of the base are emitted there; LNK1120 otherwise)
harness/audio/audio_014.standins.cpp      removed pin on CVehicleSoundSet::Load
harness/gamemodes/gamemodes_007.drv.cpp   removed pin on ResetSlotsAndFlag
(scratch: build/agent_p562/, build/agent_p562_cands.tsv, build/finallink_p562; build/agent_p562_conv.py is an unused script)

NEW RULE NOTE
A base-class own override can take over a slot whose signature the derived classes already declare (here CVehicleSound::Update(int) for a
CRacer* argument and CVehicleSoundSet::Play for Load): rename the function to the slot, `self = (Derived *)this` in the body, keep the old name as an inline forwarder.
Drivers that construct the manager objects need stand-in definitions for the newly non-pure base slots (vehicleaudiomgr.drv.cpp).
Single-caller helpers called from another class's state methods are not this rule.

SPLIT CORRECTIONS: none.
SYMBOLS ROWS: none (names already in the csv; addresses unchanged).
CTXPACK NOTES: pack not used (task file only). detect_c1.py needs the finallink dir as argv[1] (it crashed without one).
