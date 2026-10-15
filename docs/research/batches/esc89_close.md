esc89_close report (Opus, near-miss round, scores 13-23)

va | size | status | attempts | note
0x1787D0 | 86 | MATCH (17 -> 0) | 2 | cause: the game's zero register (xor edx,edx; cmp ecx,edx; mov [eax+0x212],dl) = four guard clauses each with its own `= false; return;` (>= 4 zero stores counted before tail merging, esc50), last test written positively so the true store falls through.
0x174BE0 | 267 | MATCH (13 -> 0) | 3 | cause: in the second inlined DistanceAtNode, lo and the result are ONE variable (`db = lo-or-0; if (i < n) db = db + (d[i] - db) * t;`): the game computes into a fresh XMM and copies back with movaps; lo + db with an else arm gave lo in XMM1 and an extra jmp; `db = lo; if (..) db = lo + ..` fixed the layout only.
0x174A90 | 82 | NONMATCHING (17 -> 7 regalloc rows) | 6 | jns/movaps/jmp layout now matches via forceinline RoadNodeEnd (early `return 0.0f`); left: XMM numbering (game fb/zero XMM2, fa XMM1). Tried: helper for fb too, `fa -= fb; return fa`, arms swapped, helper returning a def=fb argument.
0x10E610 | 123 | NONMATCHING (16 -> 12) | 3 | target written through a raw `int *` at +0x1000 aliases the flag byte (esc87 rule), so the flag load comes after the three stores as in the game; left: ours `or byte ptr [eax+0x1015],0x18`, the game loads BL, loads the time, ors, stores. Raw flag RMW: no change.
0x12E450 | 127 | NONMATCHING (unchanged) | 6 | e8/1a8 load order: term order inside the sums is canonicalised (identical code both ways); `return !(..)`, a*(1-t)+b*t helper, named g_k3A55F8 for the 0.75 (the game's 0.75 is at 0x3A55F8, outside the literal pool), lo/hi locals, a final `<= .. return true`: no change or worse. Reverted, annotated.
0x12C530 | 192 | NONMATCHING (unchanged) | 2 | both defaults first (both hoisted), inverted if (source order kept). The game's 0.25 else block sits after the first if-body's `ret 4`. Reverted, annotated.
0x1554A0 | 238 | NONMATCHING (unchanged) | 3 | sprintf pieces as forceinline-helper arguments: (dir,lang,bank,ext) moves all loads above the stores and tail-merges; (bank,ext) gives the unchanged diff; (language,bank,ext) tail-merges. Reverted, annotated.
0x104840 | 80 | NONMATCHING (unchanged) | 0 (analysis) | same as 0x106150: `lea esi` scheduled above the flag-byte store; candidate for the esc87 aliasing rule (flag store through a real member vs raw) next round.
0x1049A0 | 236 | NONMATCHING (unchanged) | 0 (analysis) | hypothesis, untested: the game keeps EAX out of the index temps after `mov al,1` as if the virtual returned bool (`return true;` pulls 1 into EAX, ltcg-matching.md l.468). Needs include/vehicle/vehiclesim.h's declaration and harness/vehicle/playercarrumble.standins.cpp (other agent's TU) changed together, so not tried.
0x12E3A0 | 168 | NONMATCHING (unchanged) | 0 (analysis) | dummy ECX on the Func_1293D0 call: esc86's rule (R9 for __fastcall dummy-ECX: declare __stdcall + CONV_STACK, LTCG keeps the 2nd param in EDX, 0x3D9E0) is the likely fix for 0x1293D0's declaration (include/physics/partfx.h + its src definition); also ours takes `this` on the stack (ret 4) where convprobe says EBX/ESI caller-pop.
0x14E960 | 272 | NONMATCHING (unchanged) | 0 (analysis) | only the callees' conventions (0x14E510 pos=EAX, 0x14E780 flag=CL type=EDX) differ; both callees are NONMATCHING in the same TU with the wrong convention; fix them first.
0x135350 | 322 | NONMATCHING (unchanged) | 0 (analysis) | esc85 open store-order pattern (volume stores sunk below levelA in the game).
0x147700 | 244 | NONMATCHING (unchanged) | 0 (analysis) | esc85 open pattern (m_voice load hoisted above stores in ours).
0x115FC0 | 180 | NONMATCHING (unchanged) | 0 (analysis) | the game re-reads the type byte (`cmp byte ptr [esi],7`) after the inlined IsCar chain; ours reuses AL. Not tried.
0x175930 | 196 | NONMATCHING (unchanged) | 0 (analysis) | GPR/XMM regalloc only; permuter candidate.
0x169D70, 0x129640, 0x1280C0 | - | NONMATCHING (unchanged) | 0 (diff read) | regalloc / scheduling only.
0x175860, 0x129040, 0x18C510, 0x14E960, 0x18C820, 0x1481A0, 0x106370, 0x114D10, 0x151B70 | - | not-attempted | 0 | budget (0x114D10's tryfn hit another agent's transient _variant file).
esc85 extras 0x1705F0, 0x16FCD0, 0x1718A0, 0x148C10 | - | not-attempted | 0 | budget.

Counts: 2 matched of 26 assigned (7 attempted with source changes, 9 more analysed).

TU counts before -> after (progress.py --force on every TU I edited):
ai/ai_016 45/82 -> 47/82
physics/physics_002 17/58 -> 17/58 (annotation only; harness drv edit reverted, git diff empty)
audio/audio_020 36/45 -> 36/45 (annotation only)
vehicle/crashprops 13/21 -> 13/21 (0x10E610 improved)
Untouched: ai_003, ai_014, audio_014, audio_015, soundmgr, surfaces, vehicle_001, vehicle_006, vehiclemodel.

New rules (docs/RULES.md esc89 line; docs/research/ltcg-matching.md "esc89_close"):
1. Interpolated value computed in a fresh XMM then movaps'd back into the default's register = one variable (`x = x + (d - x) * t`), 0x174BE0.
2. xor-zero register used by a cmp and a byte store = guard clauses with separate `= false; return;` stores (esc50 count before tail merging), 0x1787D0.
3. `jns; movaps; jmp` around a guarded table read = forceinline helper with early `return 0.0f`, 0x174A90.
4. esc87 aliasing rule also delays a flag-byte load below field stores (stores through raw `int *`), 0x10E610.

Merge items for header owners:
- include/physics/partfx.h: Func_1293D0 is declared `__fastcall (int unused, int part, ...)`; try esc86's __stdcall + CONV_STACK form so callers stop loading ECX (0x12E3A0).
- include/vehicle/vehiclesim.h: test `bool CVehicle::Func_1049A0(void *)` returning true (with harness/vehicle/playercarrumble.standins.cpp and vehicle_001.drv.cpp PFN_1049A0) for 0x1049A0.

Split corrections: none. symbols.csv rows: none new.

Files changed:
src/ai/ai_016.cpp
src/vehicle/crashprops.cpp
src/physics/physics_002.cpp
src/audio/audio_020.cpp
docs/RULES.md
docs/research/ltcg-matching.md
