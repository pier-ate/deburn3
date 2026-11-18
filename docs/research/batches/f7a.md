# f7a: seven small near misses (scores 8-20)

2026-11-19. 0 MATCH, 0 lost, no score changed in the tree. One real lead (0x159240, 20 -> 8 in scratch) that needs
a file outside this batch's TUs. No change adds or removes a call to a helper; the only source edits are FUNCTION
notes (comments).

## Functions

va | size | before -> after | status | attempts | note
---|---|---|---|---|---
0x159240 | 227 | 20 -> 20 (8 in scratch) | NONMATCHING | 24 builds | LEAD: SetGains as a COMDAT + the base as a local; needs src/audio/audio_019.cpp (merge item 1)
0x15BD10 | 479 | 8 -> 8 | NONMATCHING | 2 builds | two shared slots in the game's frame; one SetM helper for both assignments: identical code
0x450E0 | 553 | 17 -> 17 | NONMATCHING | 9 variants | x is held in XMM2 across the y computation (a two-use value); no form gives it
0x198E60 | 293 | 14 -> 14 | NONMATCHING | 11 variants | +0x500-first forms give the game's head but change the Credit argument set-up
0x189C40 | 271 | 13 -> 13 | NONMATCHING | 13 variants | game: `mulss xmm0(w),[sc.x]` before the x store; ours loads sc.x after it
0x169D70 | 261 | 10 -> 10 | NONMATCHING | 5 variants | scratch-register tie (car pointer EAX vs ECX), identical code in every form
0x156D50 | 460 | 8 -> 8 | NONMATCHING | 0 (read) | esc664's 48 forms cover it (row-3 load order L0 L3 S0); nothing new to try

## What was found

### 0x159240 UpdateEngineDsp (camera_008): 20 -> 8 in scratch

Lab: build/agent_f7a/c8 (`sh build/agent_f7a/c8/run.sh "/DSWAP=0 /DBODY=1 /DEXTINL=1" --show`).

Two pieces; each alone is worse than the tree (37 and 35), together 8 with `conv SAME`:

1. `CDspFilter::SetGains` 0x152B50 as `extern inline __declspec(noinline)` (a COMDAT, callers treat it as
   clobber-all: esc514 / RULES f1d). With the exact clobber set our LTCG keeps `settings` in EDX across the SetGains
   call, so it arrives in EDX; the game brings it in ECX and copies it to EDI at entry. A fake `xor edx,edx` in
   SetGains gives the same code as the COMDAT form, so the cause is "EDX does not survive SetGains for the caller".
   The game's SetGains body never writes EDX (checked: 26 instructions), so a COMDAT is the natural reading.
2. The base as a local:
   `char *base = (char *)&g_engineDsp + player * sizeof(SDspFilterSlot); SDspFilterSlot *s = (SDspFilterSlot *)(base + 0xB8);`
   then SetGains, m_mix, m_mixFixed, SetParam and Commit through `s` and `*(int *)(base + 0xFC)` for m_driveFixed.
   This gives the game's `[ebx+0xfc]` / `[esi+0x38]` / `[esi+0x48]` operands, player=EAX and settings=ECX with
   either declaration order (no header change), and the game's loop (`add edi,0x20`, id in EBX).

Left at 8 (3 rows): the game forms the base with `lea ebx,[eax+0x411c20]` after the m_gainA load; ours does
`add eax,g` at the top and `mov ebx,eax` (the sum stays on the parameter's web). Same 8 for: a `CEngineDsp *` base,
typed pointer arithmetic on `(SDspFilterSlot *)&g_engineDsp`, an int offset local, an `(int)` cast, m_gainA / m_gainB
read into locals first, no `s` local before SetGains. Forms that fold the address back into the displacements: an
inline `Dsp(player)` accessor (24-35), an `extern CEngineDsp *const` defined in the driver (35: VC folds a const
pointer across objects), `s = &g_engineDsp.m_filters[player]` plus a separate base for the one store (24).

Not landed because piece 1 is in src/audio/audio_019.cpp (outside this batch), and audio_019's own harness never
calls SetGains: with `extern inline` the linker drops it there (the target 0x152B50 disappears from the DLL), so its
driver needs a call or an escape for it. Other audio_019 scores were unchanged in a scratch build
(0x1526A0, 0x152800, 0x152B00, 0x152BE0, 0x152720 = 0; 0x152CC0 = 63).

### 0x15BD10 Setup (players)

The game's frame shares two slots, not one: ToMatrix + CamLookAt results (0xC0) and TransformPoint's result with
the vector temporary of the inlined Length (0x70). Retarget 0x15BEF0 (MATCH, same TU) shares its ToMatrix temporary
(read through EAX) with the two block-scoped products (read from the slot). So in our builds a statement temporary
shares with a LATER scoped object and never with another statement temporary; the game's CamLookAt result is read
through EAX and still shares. One forceinline `SetM(CMatrix &d, const CMatrix &s)` used for both assignments (the
"same inline expanded twice" idea): 8, identical code. A by-value CMatrix parameter does not compile (C2719).

### 0x450E0 AddPoint (sparks)

The game loads x right after src.x's int store, keeps it in XMM2 and stores it after p.y, with `now` in XMM1 and
XMM0 for the short values: x behaves like a two-use value (RULES f4). Tried: stores in y,x,z (27) and y,z,x (28)
order, x/y/z locals stored y,x,z (27), `y += K` local (27), `now` read after the y store (19), `src.x + 0.0f` and
`* 1.0f` for a foldable second use (17, folded early).

### 0x198E60 (score)

Game order: load +0xC, load +0x68, store +0x500, load +0x80, inc, test, store +0x68, store +0x4D4. Forms with the
+0x500 store first reproduce the head except the +0x68/+0x80 load order, but then the Credit argument set-up
changes (`movzx` instead of `xor ecx,ecx; mov cl`, another push order) and the session load order after it: 51-78.
AssignRef on either store: 17 / 78 / 61. Levels before the +0x4D4 store: 14, identical.

### 0x189C40 BlendEnvSun (environment)

The game multiplies w in place by sc.x from memory before the x store and stores z before y. In every form ours
stores x first, then loads sc.x and multiplies it by the kept w. Checked that it is not an aliasing effect of the
SinCosVec2 return slot (the game loads sc.z between the x and z stores). 13 forms: 13-19.

### 0x169D70 (ai_003), 0x156D50 (assets_004)

0x169D70: five more forms of the two speed expressions, identical code (10). 0x156D50: read only; esc664 already
covers the row-order space.

## Merge items

1. src/audio/audio_019.cpp + harness/audio/audio_019.drv.cpp + src/camera/camera_008.cpp (one change, three files):
   SetGains 0x152B50 `extern inline __declspec(noinline)`, a call or escape for it in audio_019's driver so the
   COMDAT survives there, and UpdateEngineDsp's body in the base-local form (text in the FUNCTION note of
   src/camera/camera_008.cpp). Expected 0x159240 20 -> 8; check 0x152B50 stays MATCH and re-score audio_014
   (0x149730 calls UpdateEngineDsp; its convention becomes the game's player=EAX / settings=ECX, which should help
   its "UpdateEngineDsp args ECX before EAX" rows). Adds no helper call.
2. RULES candidate (one line, after item 1 lands): "a parameter the game copies from ECX to a callee-saved register
   while ours keeps it in EDX across the first call = that callee is a COMDAT in the game (`extern inline`): 0x159240
   35/37 -> 8 with SetGains 0x152B50".

## Files changed

Comments only (FUNCTION notes), scores verified unchanged with tools/tuscore.py --cmp (0 changed / 0 lost per TU):
- src/camera/players.cpp
- src/camera/camera_008.cpp
- src/render/sparks.cpp
- src/score/score.cpp
- src/world/environment.cpp
- src/ai/ai_003.cpp

src/assets/assets_004.cpp: untouched.

## Follow-ups

- 0x159240's last 3 rows: what makes VC form `g + player*0x74` with a `lea` into a new register (the sum as its own
  web, computed inside the SetGains statement) while the address still is not folded into the displacements.
- Scratch kept: build/agent_f7a/c8 (the 0x159240 lab), build/agent_f7a/v (variant specs). Safe to delete after
  merge item 1.
