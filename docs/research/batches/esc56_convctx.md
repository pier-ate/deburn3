esc56_convctx report (2026-10-13)

SUMMARY
esc55's cause c1 (a shared helper's `this` register changes in the final link) is solved, and it was a SOURCE
error, not a link artefact. Each such "non-virtual helper" with this=ECX is the common base class's own override of
a virtual slot. Every concrete class overrides the slot again and calls the base one qualified. The base is never
instantiated, so its vtable is discarded and the helper's address appears nowhere in the XBE, but the function is
still virtual, and R1 keeps the declared thiscall. Our source declared these functions as plain members, so LTCG
gave them a custom convention (EAX, or the stack under R11). The harnesses hid this with member-pointer pins,
which fake "address-taken", but the final link has no pins.
I applied the rule to 7 functions in 4 class families. All 7 are now masked-equal in the final link, along with
their direct callers, and 2 of the c2 cases (EBX params re-homed: 0x1CDB70 and 0x1CE1B0) are fixed with them.
No harness MATCH was lost by these changes.

RULE (lab research/esc56_convctx/lab1_virtbase.cpp; harness.py --dump, variants -DVIRT x {none, -DOBJS, -DPNEW})
- A plain member of the intermediate base, called by 5 overrides of slots 0/51 in 3 classes, gets this=EAX in all
  three variants: overrides only /include'd (the final-link shape), global objects (vtables visible to LTCG), and
  placement new.
- Declared as the intermediate base's own V51 (virtual; derived overrides call CMid::V51() qualified), it gets
  this=ECX in all three variants. CDerB::V00 then reuses ECX after the call (`mov [ecx+0x44],0; call; mov
  [ecx+0x3c],0`), which is exactly the original 0x2B5C0.
=> Whether LTCG sees the vtables or objects is irrelevant. That is why esc55's vtable keeper did nothing. What
   matters is whether the function is virtual.
Recognising one: the address is in no dword of the image; the original convention reads only ECX (plus stack
arguments); and every direct caller is a vtable slot at the SAME index in several vtables. A pure-forwarder
override (`jmp helper`: 0x2A050, 0x18C3C0) is typical. Scripts: build/agent_esc56/detect_c1.py <finallink dir>
(72 candidates; most are single-caller and already identical/masked-equal) and build/agent_esc56/whereref.py
<va>... (where each caller is stored).

HARNESS-BUILDING GUIDELINE
- Don't pin a helper to force ECX if it fits the rule: declare it virtual in the base. The pin is a harness-only
  fake, and the final link (and the real program) has no pin.
- Keep the old name as an inline forwarder so callers don't change: `void ResetState() { CModeCOnline::V00(); }`.
  View classes with no shared base in our headers get a small view base holding only the virtual declarations, and
  the forwarder casts: `((CModelBase *)this)->CModelBase::Slot2()`. A qualified call is direct, and the base gets
  no constructor, so it emits no vtable.
- A driver that instantiates a derived class needs stand-in definitions of the base's new virtuals (otherwise
  LNK2001): moderules.standins.h now defines them under NEED_MODEC || NEED_MODE98.
- A pin on the converted stand-in may still be needed for OTHER functions. Removing the Pause/Resume stand-in pins
  from soundcore.standins.h cost C_vt_003AD188's 0x13F2C0 and 0x141010 (register allocation). Restoring the pins,
  now on CAudioMgrBase::Pause/Resume, which is harmless because they are virtual anyway, restored both MATCHes.
- Choosing the slot: use the index shared by the callers. If two indices qualify, prefer the one without a
  pure-forwarder override, because the forwarder would not exist if the slot were simply inherited
  (0x29B40 -> slot 0, not 51).

TABLE (va | size | status | attempts | note)
0x29B40  | 176 | MATCH (harness), final masked-equal (was differs) | 1 | CModeCOnline::V00 (ResetState); 6 callers masked-equal now
0x29BF0  | 288 | MATCH (harness), final still differs              | 1 | CModeCOnline::OnQuit; now ECX like the game; left: callee 0x1B4260 takes this=EBX in the game, ECX in ours (another cause); its 4 callers 0x28250 0x287A0 0x28E30 0x2BC40 are masked-equal now
0x276C0  |  64 | MATCH, final masked-equal (was differs)           | 1 | CModeSlots::V09 (ResetSlots); callers 0x248F0 0x271F0 masked-equal
0x27700  | 224 | MATCH, final still differs                        | 1 | CModeSlots::V02; ECX now; left: callee 0x17BB0's convention (stack in ours, AL/EDI/EDX in the game), co-callers 0x25050/0x26050/0x26D30 are harness NONMATCHING (c3)
0x18DD20 | 214 | MATCH, final masked-equal (was differs)           | 1 | CModelBase::Slot2 (new include/vehicle/modelbase.h); callers 0x170990 0x18C3C0 0x18C6C0 masked-equal
0x1CA680 | 137 | MATCH, final masked-equal (was differs)           | 1 | CAudioMgrBase::Pause (soundmgr.h view base); caller 0x1356E0 masked-equal
0x1CA710 | 112 | MATCH, final masked-equal (was differs)           | 1 | CAudioMgrBase::Resume; caller 0x135710 masked-equal
0x1CDB70 |  80 | MATCH, final masked-equal (was differs)           | 0 | c2: followed from 0x1CA710 as esc55 predicted
0x1CE1B0 |  64 | MATCH, final masked-equal (was differs)           | 0 | c2: same
0x1CE100, 0x1CA220 | - | MATCH, final still differs              | 0 | c2 under 0x1CA620 (this on the stack): not this rule
0x136F80, 0x1372F0 | 544, 368 | not attempted                    | 0 | same rule: CVehicleSound::Init/Update (slots 0/1 of the abstract base; callers 0x135F40/0x1357E0, 0x136120/0x135900); needs the bodies rewritten from this-> to a cast self, and the pure virtuals in vehicleaudiomgr.h defined
0x148EE0 | 512 | not attempted                                     | 0 | same rule: CVehicleSoundSet::Load (callers 0x149510 at 0x3AD148, 0x149FE0 at 0x3AD190)

PROGRESS (harness), per function (build/agent_esc56/cmp.py build/esc56_before.json build/esc56_after.json)
before: 2596 MATCH / 4245 attempted (build/esc56_before.json, .txt)
after:  2555 MATCH / 4189 attempted (build/esc56_after.json, build/agent_esc56/prog_after.txt)
MATCH lost: 41, none caused by this task:
- 35 in frontend\loadscreen.cpp: "C1020 unexpected #endif" at loadscreen.cpp(1830) during the after run, an
  in-progress edit by another agent (file mtime 02:16; I did not edit it). Rebuilt alone afterwards: 35/44 matched,
  the same as before.
- 6 in frontend\widgets\C_vt_003AB5D0.cpp (0xD3F30 0xD42E0 0xD43D0 0xD44D0 0xD45E0 0xD5DA0): C2084 DrawFeFlagBox
  already has a body. src/frontend/render/render_001.cpp (changed 01:59, after the baseline, by another agent)
  now defines DrawFeFlagBox, and the AB5D0 driver #includes render_001.cpp while keeping its own stand-in at
  line 81. Merge item for that agent.
MATCH gained: none. The moved functions kept their MATCHes; the gains are in the final link.
TUs rebuilt by my changes with unchanged counts: gamemodes_007 64/76, 009 11/12, 011 6/8, 013 61/75, 014 1/1,
gameobj 44/53, vehiclemodel 21/34, C_vt_003B1204 7/13, ai_014 8/20, vehicle_001 8/19, C_vt_003AD188 42/50,
audioengine and every other soundmgr.h/modes007.h user (the full incremental run lost nothing else).

FINAL LINK (finallink + finaldiff): identical / masked-equal / differs / not emitted
before esc55b (last report):               465 / 1026 / 2665 / 90
esc56a (gamemodes ResetState/OnQuit only): 468 / 1043 / 2644 / 91
after  esc56b (all fixes):                 471 / 1053 / 2629 / 93   (traps 306)
harness MATCH x link: esc55b 460 / 924 / 1167 / 41 -> esc56b 460 / 955 / 1096 / 40 (differs 289,088 B -> 277,184 B)
Group B (esc55 classify.py, context-complete MATCH-but-differs): 212 -> 198 (B1, every neighbour MATCH: 65 -> 49).
These numbers include other agents' src changes made in the meantime (for example the not-decompiled row grew),
but the 25 functions listed above in the table and their callers changed state because of this task
(checked per function in finaldiff.json: esc55b, esc56a, esc56b).

NEW RULES
- docs/research/final-link.md, new section "esc56 conventions from the whole program: dead base-class
  virtuals" (rule, lab, recognition, table, source form, harness consequences, open cases).
- docs/RULES.md: one (esc56) line after the esc55 line.

SPLIT CORRECTIONS: none.

MERGE ITEMS
- config/symbols.csv names to update (I did not edit symbols.csv: these are renames of existing rows, not new rows):
  0x00029B40 CModeCOnline::V00 (ResetState), 0x00029BF0 CModeCOnline::OnQuit, 0x000276C0 CModeSlots::V09
  (ResetSlots), 0x00027700 CModeSlots::V02, 0x0018DD20 CModelBase::Slot2, 0x001CA680 CAudioMgrBase::Pause,
  0x001CA710 CAudioMgrBase::Resume; convention column: thiscall (virtual).
- Promote build/agent_esc56/detect_c1.py and whereref.py to tools/ (final-link.md cites them). They are untracked
  under build/ today.
- The frontend agent (p559): harness/frontend/widgets/C_vt_003AB5D0.drv.cpp line 81 duplicates DrawFeFlagBox, now
  defined in src/frontend/render/render_001.cpp, which that driver #includes.
- Batch work: apply the rule to CVehicleSound::Init/Update (0x136F80/0x1372F0) and CVehicleSoundSet::Load 0x148EE0,
  then rerun detect_c1.py for multi-caller candidates whose final state is "differs".
- The p558 pairs: not examined. They are caller-side shape and allocation problems (see that report), not this
  rule.

PROPOSED symbols.csv ROWS: none (no new addresses).

FILES CHANGED
- include/gamemodes/gamemode.h (CModeCOnline: virtual V00/OnQuit + inline forwarders ResetState/Func_29BF0)
- include/gamemodes/modes007.h (CModeSlots: virtual V09/V02 + inline forwarders ResetSlots/Func_27700)
- include/vehicle/modelbase.h (NEW: CModelBase view base, virtual Slot0-2)
- include/ai/aidriver.h (#include vehicle/modelbase.h; Func_18DD20 inline forwarder)
- include/audio/soundmgr.h (NEW view class CAudioMgrBase; PauseVoices/ResumeVoices inline forwarders)
- src/gamemodes/gamemodes_013.cpp (0x29B40, 0x29BF0 definitions renamed)
- src/gamemodes/gamemodes_007.cpp (0x276C0, 0x27700 definitions renamed; 0x27700 annotation symbol updated)
- src/vehicle/vehiclemodel.cpp (0x18DD20 definition -> CModelBase::Slot2)
- src/cg1/audio/audioengine.cpp (0x1CA680/0x1CA710 -> CAudioMgrBase::Pause/Resume, body via `m = (CSoundMgr *)this`)
- harness/gamemodes/gamemodes_009.drv.cpp, gamemodes_011.drv.cpp (stand-ins renamed)
- harness/gamemodes/gamemodes_013.drv.cpp (pins g_pResetState/g_pFunc29BF0 removed)
- harness/gamemodes/gamemodes_007.drv.cpp (pins of Func_27700/ResetSlots removed)
- harness/gamemodes/moderules.standins.h (stand-ins renamed, moved under NEED_MODEC || NEED_MODE98)
- harness/ai/C_vt_003B1204.drv.cpp (stand-in -> CModelBase::Slot2)
- harness/vehicle/vehiclemodel.drv.cpp (pin removed)
- harness/audio/soundcore.standins.h (stand-ins -> CAudioMgrBase::Pause/Resume, pins kept on the new names)
- harness/cg1/audio/audioengine.drv.cpp (pins removed)
- harness/game/gameobj.standins.cpp (stand-in -> CAudioMgrBase::Pause, pin removed)
- research/esc56_convctx/lab1_virtbase.cpp (NEW lab)
- docs/research/final-link.md (section esc56), docs/RULES.md (one line)
- scratch: build/agent_esc56/* (detect_c1.py, whereref.py, cmp.py, c1_candidates.tsv, split_b.json, logs,
  prog_mid*.json), build/finallink_esc56a, build/finallink_esc56b, build/esc56_before.*, build/esc56_after.json
