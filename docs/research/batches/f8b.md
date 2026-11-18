# f8b: SetGains COMDAT lead (0x159240) and the stack-parameter load lab (0x11A810, 0x242E0)

2026-11-19. 1 MATCH (0x242E0, harness driver pin), 1 better (0x159240 20 -> 8), 0 lost. Tree 3487 -> 3488
(per-TU progress.py runs only; full progress.py and ltcgfull not run).

## Functions

va | size | before -> after | status | attempts | note
---|---|---|---|---|---
0x159240 | 227 | 20 -> 8 | NONMATCHING | 44 builds | f7a's lead applied (SetGains `extern inline`, base as a local); last 3 rows open
0x242E0 | 185 | 25 -> 0 | MATCH | 13 builds | `PIN_METHOD(CB3GameMode, RecordGoals, ..)` in the driver; no source change
0x11A810 | 158 | 18 -> 18 | NONMATCHING | 50 builds (toy) | insensitive to every source / type / pin / alignment form tried
0x152B50 | - | 0 -> 0 | MATCH (kept) | - | SetGains itself, now `extern inline __declspec(noinline)`

## Changes that add or remove helper calls / change linkage (for the full-link check)

- `CDspFilter::SetGains` 0x152B50 (src/audio/audio_019.cpp) is now `extern inline __declspec(noinline)` (a COMDAT,
  the esc514 form). No call added or removed: its callers are 0x159240 (src/camera/camera_008.cpp) and the
  audio_019 driver. In ltcgfull check that 0x152B50 is still emitted and MATCH and that 0x159240 keeps
  player=EAX / settings=ECX.
- 0x242E0's MATCH comes from a harness pin only. In ltcgfull nothing pins RecordGoals, so expect it to stay as it
  was there (see follow-ups).
- No other change adds or removes a call.

## Part 1: 0x159240 UpdateEngineDsp

Applied as f7a described; both pieces are needed (f7a: 35 / 37 alone).

1. src/audio/audio_019.cpp: `extern inline __declspec(noinline) void CDspFilter::SetGains(float a, float b)`.
   audio_019's driver already calls SetGains (`f->SetGains(gainA * 0.5f, p->gainB)`), so the COMDAT survives there
   and no driver change was needed.
2. src/camera/camera_008.cpp: the base as a typed local,
   `CEngineDsp *dsp = (CEngineDsp *)((char *)&g_engineDsp + player * sizeof(SDspFilterSlot)); SDspFilterSlot *s = &dsp->m_filters[0];`
   m_driveFixed stored through `dsp->m_filters[0]`, everything else through `s` (same 8 as f7a's `char *base` +
   `*(int *)(base + 0xFC)` form, without the raw offset).

Measured with tuscore --cmp against the baselines in build/agent_f8b/: camera_008 0x159240 20 -> 8, 0 lost;
audio_019 6/7, 0 changed (0x152B50 stays 0, 0x152CC0 stays 63); audio_014 40/53, 0 changed (its 0x149730 uses a
stand-in for UpdateEngineDsp in harness/audio/audio_014.bankset.cpp, so it cannot move). Other files that mention
SetGains or include audio_019.cpp: harness/camera/camera_008.dsp.cpp (includes the real audio_019.cpp; rebuilt with
camera_008). src/render/water.cpp only includes dspfilter.h and does not call it.

The last difference (3 rows): game `imul eax,eax,0x74 .. lea ebx,[eax+0x411c20]` after the m_gainA load; ours
`imul; add eax,g` at the top and `mov ebx,eax` where the game has the lea. Lab build/agent_f8b/c8
(`sh build/agent_f8b/c8/run.sh "<B values>"`), 25 more forms:

- 8, identical code: `unsigned` / `int` offset local, `player *= 0x74`, a two-step `char *p = (char *)&g; p += ..`,
  a reference base, `int + pointer` operand order, `&((char *)&g)[..]`, unsigned arithmetic cast back, the gains
  read into locals before or after the base, the base assigned inside the SetGains call expression, a
  `__forceinline` member taking the base as `this`, one computing the base from `this`, an `inline` one.
- 6 (not kept: 3 operand rows instead of 1 extra + 1 different, and unreadable): no named base at all, both
  addresses written out from an offset local: VC keeps `off` in EBX (`mov ebx,eax`) and folds g into every
  displacement (`[ebx+g+0xb8]`, `[ebx+g+0xfc]`).
- 24-40: s from `&g_engineDsp.m_filters[player]` with any second path for the one store (direct member, an
  `int *drive` local, a base derived from s).

So with a named base the sum is always finished in the parameter's register and then copied; without one VC never
leaves `off + g` as a common subexpression. The game's `lea` needs the sum's result to be the callee-saved web
itself, and no source form gave that.

## Part 2: lab on stack-parameter loads

Labs: build/agent_f8b/toy (acq.cpp, acq2.cpp, acq3.cpp: AcquireTuning 0x11A810 alone with its two callee
stand-ins, `// TARGET 0x0011a810`, scored against the game directly; `sh build/agent_f8b/toy/run.sh <file> "<K ..>"
["/D.."]`) and build/agent_f8b/gm (a copy of gamemodes_005 + its driver with the body in body.inc, knob V).
Scanner: build/agent_f8b/paramload.py (game functions that load one stack parameter into a register more than
once; `--late`: once, after the first conditional jump): 240 / 509 rows, 174 / 428 of them MATCH, so our compiler
produces late and repeated parameter loads all the time. The question is only when.

### Finding (rule candidate)

**A stack parameter is loaded in the entry block when LTCG chose the function's convention itself and merely left
that parameter on the stack; it is loaded where it is used (with its callee-saved save, by the esc158 dominator
rule) when the function's convention is fixed.**

Evidence, 0x242E0 RecordGoals (thiscall, event and racer on the stack, two direct callers, in no vtable):

- unpinned (the tree before f8b): `push ebp; mov ebp,[racer]` first thing at entry while ESI/EBX/EDI are saved
  lazily: 25. Removing any single part of the body keeps the entry load (10 deletion builds). Removing the two
  message stores turns racer into an ESI *register* parameter (ret 4): so in the unpinned build LTCG is choosing
  the convention, racer is a register candidate (EBP) that it could not pass in a register, and the callee
  re-homes it at entry (the `push ebx; mov ebx,[esp+8]` shape of esc57 / esc375).
- with `PIN_METHOD(CB3GameMode, RecordGoals, PFN)` in the driver (address taken, convention fixed) and the same
  source: `push ebp; mov ebp,[esp+0x14]` in the block after the mode tests: MATCH.
- a second driver call site without the pin: unchanged (25).

Diagnostic: an entry-block `push REG; mov REG,[esp+N]` for a parameter whose first use is deep in the function,
where the game loads it at the first use, in a function whose game convention is all-stack although nothing
visible forces that -> pin the function in the driver (PIN_METHOD / PIN_FUNC). It is a harness-context fix: it
does not say why the game's convention is fixed, and it does not carry into ltcgfull by itself.

### What it does not explain: 0x11A810

AcquireTuning is already pinned, and the pinned toy still loads car once at entry into EBX. The game gives EBX to
the id's low word in the loop (ours: EDI) and loads car twice, EDI in the compare block and EBX in the new-slot
arm (EBX is RegisterTuning's argument register). 50 toy builds, all 18 with the same rows unless noted:

- parameter type: non-POD handle class with constructors, one-member union, one-element array struct, 32-bit
  bit-field struct, bank + car as one 8-byte struct by value (scalarised; it keeps ret 8 without a pin), the same
  with a copy constructor, as a union with __int64, as `void *p[2]`, read through `const SArgs *pa = &a`, a
  12-byte struct (21), `__int64` halves (41), `CVehicle *const &` (28), variadic (28);
- memory forms: `CVehicle **pcar = &car` (folded, 18), `(&bank + 1)` view (18), `volatile` parameter or pointer
  (18 with other rows: one load per use, no reuse in the found arm; not the game), CONV_EXPOSE (36: car in EAX
  from entry), CONV_STACK / CONV_STACK_ASM (18);
- helpers: new-slot arm, found arm and id test as `__forceinline` and as `inline` helpers, `continue` form, the
  whole body as a `__forceinline` member of the bank with car by value and by reference, a `__stdcall` member
  pinned through a member pointer;
- linkage: dllexport instead of the pin (18), noinline without a pin (register parameter, 23);
- use counts (not behaviour-preserving, mechanism only): car removed from the found arm, from CopyTuning, from
  both: still one EBX web loaded at entry, so it is not w16a's use count;
- alignment (the game's caller 0x11A8F0 is `and esp,-16` and pads for this call): provider driver + NEED callee
  (41, `push ecx` pad), NEED callee alone (18), a dead double in the body with / without a provider (26 / 18).

Observations kept for whoever continues: (a) the game's 0x11A810 has both parameters on the stack with one direct
caller and no address reference anywhere in the image (build/agent_f8b/findref.py), like 0x242E0: two functions
whose fixed convention has no visible cause; (b) a memory-homed parameter whose register is borrowed by a
block-local value is reloaded after it in MATCHed code (0xC2ED0: `mov ebp,[esp+0x18]` twice inside the loop,
CONV_STACK_THIS; 0x1E1A0: event reloaded into ESI after the member loop), so the game's two loads look like car
owning no register across the loop while the id word and `&bank[i]` take EBX / EDI first.

## Merge items

1. docs/RULES.md, one line: "(f8b) A stack parameter loaded at entry (`push REG; mov REG,[esp+N]` first thing)
   where the game loads it at its first use, in a function whose game convention is all-stack: LTCG chose our
   convention and left a register candidate on the stack. Fix the convention (PIN_METHOD / PIN_FUNC in the
   driver): 0x242E0 25 -> MATCH. Without the two late stores the same parameter became an ESI register parameter.
   Not the cause when the function is already pinned (0x11A810). SetGains 0x152B50 as an `extern inline` COMDAT +
   the base as a local: 0x159240 20 -> 8 (f7a's rule candidate 2 confirmed)."
2. docs/research/ltcg-matching.md: a short "f8b: where a stack parameter is loaded" section from "Finding" and
   "What it does not explain" above (then tools/docsplit.py).
3. PROGRESS.md: f8b row (1 MATCH, 0 lost, 3487 -> 3488).
4. No header change, no symbols.csv row.

## Files changed

- src/audio/audio_019.cpp: SetGains `extern inline __declspec(noinline)` + comment.
- src/camera/camera_008.cpp: UpdateEngineDsp body (base local) + note.
- harness/gamemodes/gamemodes_005.drv.cpp: PIN_METHOD for RecordGoals + comment.
- src/gamemodes/gamemodes_005.cpp: 0x242E0 FUNCTION line no longer NONMATCHING, notes.
- src/vehicle/playercarrumble.cpp: 0x11A810 note only (TU re-scored: 38/56, 0 changed).

Not changed: harness/audio/audio_019.drv.cpp, harness/camera/*, harness/vehicle/*.

## Follow-ups

- ltcgfull for 0x242E0: find what fixes RecordGoals' convention in the game. Its callers are the slot-23 overrides
  0x278B0 (CModeSlotsBase::V23) and 0x29DF0 (CModeCOnline::Func_29DF0, in vtables 0x3A92DC, 0x3A9584, 0x3A98FC,
  0x3A9EFC); the base slot holds NopArg 0x249B0, so RecordGoals is not that slot's dead base virtual. Run
  `python tools/dllcmp.py 0x242E0 RecordGoals <ltcgfull dir> --game` after the next full link; if racer is still
  loaded at entry there, try RecordGoals as a virtual of its own in include/gamemodes/gamemode.h (esc56 / esc680
  form) and re-score gamemodes_005 / _007 / _013.
- The same pin test on other rows: functions whose game convention is all-stack and whose first rows in our build
  are an entry `push REG; mov REG,[esp+N]` that the game has later. `tools/callsiteaudit.py --pushlate-any` plus
  build/agent_f8b/paramload.py --late (game side) give candidates.
- 0x11A810: open. Untested: the real RegisterTuning 0x132D10 / CopyTuning 0x134710 bodies in the toy (the
  stand-ins fix the argument registers but not the callees' own register use), and the caller's side (0x11A8F0
  stores `[esi+0x13f4]` between the two pushes).
- 0x159240: what makes the base sum's result the callee-saved web (a `lea` into EBX) instead of the parameter's.
- Scratch: build/agent_f8b/ (c8, toy, gm labs, paramload.py, findref.py, baselines *.json). The harness build
  directories of the labs were removed. Safe to delete after integration.
