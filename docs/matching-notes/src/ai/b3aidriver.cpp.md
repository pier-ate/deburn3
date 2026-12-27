# Matching notes: src/ai/b3aidriver.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

CB3AIDriver: steering and target speed of a computer driver (0x1718A0-0x173790; B3AIDriver.cpp on the PS2).
Part of aiplanner.cpp until q22x (row 471 of config/xcu/row_functions.csv).

`#define OWN_g_pickupState`
(b6x) config/inobject_keep.txt

The CVec4 copy lives in a forceinline helper that calls nothing: written in Update's own body it makes Update a
16-class caller, which re-homes TargetSpeedA/B's EBX `this` (two levels down, through UpdateTargetSpeed) on the stack
in the harness (esc43 rule 2 / esc44). The game realigns Update and keeps them in EBX.

Members of the racer that read m_car themselves: each expansion loads the car again, as the game does (m65x).

## 0x00171E30 CB3AIDriver::CalculateSteerAngle

FUNCTION: 0x00171e30 ?CalculateSteerAngle@CB3AIDriver@@QAEXXZ
MATCH m65x (60 -> 0 after ~3,000 forms by twelve batches), plain C++. What it took:
1. The slide test asks the racer (IsCarFlag1550, IsInDrift) and reads d->m_racer->m_car in place, without a car local. VC loads the car again per
   helper and per block; ECX still holds it, so the loads are deleted, but only AFTER register choice: the racer has more uses than the car
   (EAX / ECX as in the game) and IsInDrift's own load takes one step of the scratch ring (every EAX / ECX / EDX behind it).
2. Body and else arm then load the car afresh by themselves (0x171E99, 0x172276): no volatile, no pin.
3. h is set in BOTH arms of the switch: its store stands behind the join (`je 0x171EE0` skips only the addps).
4. The helpers' spelling decides the operand order of the two sums at the end by the number of symbols in front: 14 of 60 spellings give 0.
From before, still needed: the gain and rate globals are read at every use, the four gain arms multiply one factor per statement from
their own `sp` (one long product is reassociated, equal arms are merged) and each stores its own m_9c0 (h1a, h7a, esc454).

esc454: not const: the game reads them from .data at every use (q34x: statics of this function).

`switch (d->m_1f8) {`
`dec eax; je`: a switch, not `!= 1` (h6a)

The signs as +-1.0 by bit masking through one shared slot (ai/aibehaviour's form, esc345/esc454).

The speed is re-read through d->m_racer in every arm (the game loads it per arm). Every arm stores its own
result: VC merges the four stores only after counting the uses, which gives racer EDI and car EBX (h7a).

One statement per factor keeps the game's multiply order (one long product is reassociated: h1a).

`float delta = d->m_9c0 - d->m_9cc;`
m_9cc re-read at each use, as in the game (h1a)

## 0x00172870 CB3AIDriver::GenerateProfile

FUNCTION: 0x00172870 ?GenerateProfile@CB3AIDriver@@QAEXXZ
(esc247: matched once the driver escapes &g_session; unescaped, LTCG hoisted the g_session load above the
m_9f4/m_a12 stores.)
Builds the driver's speed profile: the 8 x entry-count tables at +0x7C0 / +0x8C0 (index j * 8 + i) and
the handicap values at +0x9E0..+0x9F8 (this=EAX). Free-for-all uses fixed values, a car with a
record blends its two weight tables over the road entries, otherwise the road speed is scaled by the
top / minimum speed.

## 0x00172FA0 CB3AIDriver::CalcSpeedMatchSpeed

FUNCTION: 0x00172fa0 ?CalcSpeedMatchSpeed@CB3AIDriver@@QAEMM@Z (f2b MATCH: numLaps read as `me->m_1394` (the game's [ebx+0x1394]) AND the target's LapDistance through a `d->m_target` re-read instead of `t`: with one use fewer the target web (EBP, shared with the zero) ranks below me (EBX) again; `me->m_1394` alone: 25. Before: 1 (w16a 15 -> 1:the me/mp home swap was a use-count difference, tools/regwebs.py: the game's &me->progress web (EDI) must outrank me (EBX), so the two progress fields +0x5F0 (racer +0x16C0) and numLaps (racer +0x1394) are read through mp; left: `mov eax,[ebx+0x1394]` in the game vs `[edi+0x2c4]` here; with m_1394 through me (16c0 through mp) mp is right but me and the zero/target register swap EBX/EBP: 25; both through me: 15; mixed 16c0 reads are two loads: 55/65; re-reads of d->m_racer are CSE'd and move nothing). esc259: 199 -> 15 with ddc's body (0.01f literal, ClampF(..) * speedB, CSpeedMatchSteer::Diff for the dead add eax,0x119c, CSpeedMatchProg::BoostedFor, combined && tests, goto tail); left only me EBX vs &me->progress EDI swapped (tried: mp via Progress(), mp after flag, mp first, mp from d->m_racer, limit local, split declarations: all 15); earlier: all ops/branches match (284 vs 284 insns, only the dead fabs, constants and register homes differ); the game keeps a zero constant in XMM5 (xorps at entry) and EBP (live into mode 4 until the target is loaded there), me=EBX, &me.progress=EDI, target=EBP, ours uses EBX for zero, EDI for me and a register for &target.progress, loads 0.0/0.01 etc. from memory; the game also has a dead `add eax,0x119c` before the Abs; the m_a30 = ahead && gap>10 tail is sete/xor in ours vs the game's shared al=1 / xor eax,eax with the hoisted EAX=1; tried: cached racer locals vs reloads, progress pointer local, dead Abs, real LapFraction body in the harness; permuter candidate)
The speed the driver aims for while matching another car's pace (this=ESI, road speed on the stack, ret 4):
the target car's speed adjusted by their gap, the lap distances and the tuned thresholds. Sets the boost
request (m_a17), the "ahead" memory (m_a30) and the remembered target (m_a1c). Modes 1/2/3 simply follow the
target's speed or the road speed, mode 4 is the full catch-up logic, mode 5 clamps to +-1 of the own speed.

w16a: +0x16C0 is read through the progress pointer (mp +0x5F0): that gives mp more uses than me,
so mp takes EDI and me EBX as in the game (through `me` they come out swapped). numLaps is read
through me (racer +0x1394) as the game does; me then keeps EBX over the target (EBP) only while
the target's LapDistance below re-reads d->m_target instead of using `t` (f2b).

## 0x001734C0 CB3AIDriver::CalcCatchupSpeed

FUNCTION: 0x001734c0 (MATCH h2a 24 -> 0: one `return speed` for both arms with speed raised between the boost's load and its two steps (5), the boost read through o->m_car instead of the `car` local (permuter, 0). Before: h1a 76 -> 24: a `chase` flag set in the switch arms and one `return speed` after it puts the shared exit where the game has it (goto forms and early returns all 76); left: the racer / car spill slots swapped and so the ECX/EDI/EBX reload order, and `speed + 45` computed between the load and the mulss of the boost; no effect: speed += 45 first, boost in steps, declaration orders, no owner local; f12a 139 -> 76: (1) `frac = 0.0f` in the else arm of the lap test instead of an initialiser (the initialiser took XMM0 before the compare: -1.0 is XMM0 and lapStart XMM1 now, 122); (2) the tail tests `AIOwner(m_racer)`, the member read again, not the `racer` local: the re-read is kept as the game's top-of-function racer spill + `mov edi,[slot]; mov eax,[edi+0x2440]` in the tail instead of being merged with the case's car (76); the rank loop is a TU-local forceinline HumanJustAhead (same code as the goto form). Left: racer/car slots swapped (game car 0xc, racer 0x10; declaring car first changes nothing), block layout (the game puts the shared `return speed` after the rank loop and case 1 is `jne ret; jmp found`, ours puts it after case 1 with `je found`), and the tail's speed+45 scheduled before the boost. Tried: `if (Human..) break; return speed;` 76 (same code), a `bool chase` set per case with one `if (!chase) return speed;` 77 (sete/test). Older: branch structure, ops and callee set-up match; the game keeps -1.0 in XMM0 / lapStart in XMM1 (no movaps copy), the count in ESI and the racer in EDI spilled to [esp+0x10] with a sub esp,8 frame, and re-reads racer+0x2440 in the tail (reloading racer and car from slots); ours has the count in EDI, racer in ESI, a push ecx frame and CSEs the second car load; tried: lapStart/numLaps locals, LapDistance()-ls form, nested ifs; permuter candidate; esc541 148 -> 139: a per-case `car` local (sub esp,8 frame, the boost reads the case's car), `(mode != 8) ? table : 2` (table load first) and the boost product as a named local (`x*k + k` was folded to `(x+1)*k`); left: ours hoists the two case loads of o->m_car above the switch and CSEs the tail's AIOwner(racer)->m_car with car (the game reloads both; a second view type for the case loads changed nothing), and duplicates case 1's return)
Rubber-band speed for the AI: speed + 45 when a human player is within a few places ahead (the
slack depends on the game mode; m_9dc gets the boost scale then), otherwise the speed unchanged.
A driver past its lap-fraction trigger (m_9e8) resets its catch-up latch (m_a04/m_a31) instead.

`bool chase = false;`
one flag set in the arms, one exit: the game's shared `return speed` after the rank loop (h1a)

one return for both arms, speed raised between the boost's load and its two steps (h2a: 24 -> 5)

`float boost = *(float *)((char *)o->m_car + 0x155C);`
through the owner, not `car` (spill slots: 5 -> 0)
