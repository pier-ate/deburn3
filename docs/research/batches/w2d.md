# Batch w2d: audio/audio_015, traffic/C_vt_003B1188, vehicle/C_vt_003B1108, w1b leads (wave w2)

Result: 0 new harness MATCH, 2 near-miss improvements (0x14B3D0 13 -> 2, 0x122830 45 -> 39), no MATCH lost
(whole-tree count 3445 before and after; audio_015, C_vt_003B1188 and physics_002 re-run with progress.py).
Every function in these TUs carries 7-170 earlier attempts; the cheap levers were already spent, so most of the time
went into negative results recorded below.

## Functions

| va | size | before -> after | status | note |
|---|---|---|---|---|
| 0x14B3D0 CAudioGame1150::Init | 547 | 13 -> 2 | NONMATCHING | `0x514/0x518` as the 8-byte `char` loop (own `xor eax,eax` + two dword stores) 13 -> 6; permuter 6 -> 4 (0x544 store after 0x554); 0x530/0x538 stores swapped in the source 4 -> 2; left: the game's 53c/544 constants come from xmm2 (15.0 hoisted at entry), ours reloads into xmm0 |
| 0x122830 CVehicle::Func_122830 | 1002 | 45 -> 39 | NONMATCHING | wheel loop: `char *src = dmg + i*0x40` declared before `char *w`: the two induction adds come in the game's order (`add ebx,0x40` then `add edi,0xc0`); left: zero/9999 XMM0/XMM1 swap (18 regalloc rows), two `mov [esp+..]` moved |
| 0x130C80 CPartBoxProbe::Func_130C80 | 2123 | 175 -> 175 | NONMATCHING | named-pointer pattern on the +0x32A `mov edx,ecx` row: `c` before `inv` 179, fa70 through `m_state` 193, f264/f164 through `m_state` 201; all reverted |
| 0x12A210 CPartFx::Func_12A210 | 1681 | 353 -> 353 | NONMATCHING | the +0x8A copy is not a use-site problem: ours hoists the `m_model` reload above the swing store; the game's pointer-walk search loop (`int *p`, count in EAX, ids in ECX) tried: p/n declaration orders 379 / 373 (the loop shape then matches but the registers swap: game ECX = ids pointer + EAX = count, ours `lea ecx,[eax+0xac4]`); the 0xA4 vs 0x114 frame (three separate CMatrix temps) is what holds the score; reverted |
| 0x184BE0 SFxCrashCarEx::DoVehicleSub184BE0 | 1919 | 615 -> 615 | not attempted | the ptrcopy row (+0x6B0) is far below a frame difference (0xF4 vs 0x134) and 113 moved rows; no named-pointer lever reachable |
| 0x14F690 CTrackAudio::Func_14F690 | 1431 | 129 -> 129 | NONMATCHING | the seed step split into "A update, float read, B update" (StepRand) 149; reverted |
| 0x109190 CVehicle::Func_109190 | 213 | 2 -> 2 | NONMATCHING | not touched (92 attempts, esc566 notes) |
| 0x109560 | 1610 | 6 -> 6 | NONMATCHING | not touched (push order of one call; 40 attempts) |
| 0x122500 | 514 | 11 -> 11 | NONMATCHING | not touched (173 attempts) |
| 0x125100 CSlotCar::Func_125100 | 626 | 13 -> 13 | NONMATCHING | not touched (cmp-mem form of the byte compare; many forms tried by p591/sv50) |
| 0x151B70, 0x151D30 | 436, 393 | 8 -> 8 | NONMATCHING | not touched (esc664 proved the `mov edi,eax` tail copy is not a helper; 24 forms) |
| others (0x14A710, 0x1073E0, 0x10A490, 0x14DDF0, 0x125E20, 0x1084E0, 0x126520, 0x125490, 0x107950, 0x126D40, 0x122270) | | | not attempted | scanners (ptrcopy, cmpform, sumorder, regswap, storescan, loopcmp) have no actionable row there; regswap rows are `temp` class on 600-2000 byte functions with 300+ scores |

## What worked

1. 0x14B3D0: a pair of adjacent `int` zero stores (`Fld<int>(this,0x514) = 0; Fld<int>(this,0x518) = 0`) became
   the game's `xor eax,eax; mov [esi+0x514],eax; mov [esi+0x518],eax` when written as the 8-byte char loop
   `for (int k = 0; k < 8; k++) Fld<char>(this, 0x514 + k) = 0;` (the same loop already matches in 0x14DDF0's cousin at
   audio_015.cpp ~2772, esc222). The loop gets its own zero register where the dword stores reuse EBX (the other
   zero already live). 13 -> 6.
2. 0x14B3D0 then 6 -> 4 -> 2 by store order only (no values changed): `0x544` after `0x554`, and `0x530`/`0x538`
   exchanged (source order now 528, 530, 548, 550, 538, 540). Found by `tools/permuter.py audio/audio_015 0x14B3D0 --time 300`
   (swap_adjacent) and one hand swap; the permuter's other edits (chained `0x8C3 = (0x8CD = false)`, braces, `if (1)`)
   were not needed.
3. 0x122830: declare the induction pointer that the game advances first before the one it advances second
   (`src = dmg + i*0x40` before `w = c + 0x820 + i*0xC0`): the loop's two end-of-loop adds follow the declaration order.

## Negative results

- 0x130C80 (named-base pointer, per the w1b recipe): the game's `mov ecx,[esi+0x18]` (c in ECX, m_box in EAX) and the
  `mov edx,ecx` copy for f264/f164 are not reproduced by `c` before `inv` (179), by re-reading `m_state` for fa70 (193) or for the
  f264/f164 group (201). The copy is not at a use-group boundary in our source: c has a single value but the game's
  register choice (c in ECX, m_box in EAX) is the reverse of ours; no named-pointer form changed that.
- 0x12A210: see table. The game's search loop is `n = (signed char)count` in EAX, ids pointer ECX walking `+0xAC4` in place;
  the matching shape is `int n = m_model->count; const int *p = m_model->ids; for (k < n; k++, p++)` (the `jle`/`cmp [ecx],4`/`je`/`inc ebx`/`add ecx,4`/`cmp ebx,eax`
  /`jl` rows then agree except for EAX/ECX being swapped), but the score gets worse (373-379 vs 353) because the loop rows are a small
  part of a frame-size problem.
- 0x14F690: the game's seed step stores A, `fild` A, computes B = A + b in EAX (clobbering A), stores B and RELOADS A for the sign test;
  `StepRand` (A update, float read from the same pointer, B update) did not reproduce the reload (149).
- 0x122830: `v[3] = 9999.0f` through the 0x490 float pointer: 95 (already in the note); the XMM0/XMM1 role of zero vs 9999 is a
  colouring decision I could not steer.

## Merge items

- ltcg-matching.md / RULES.md (one line): "Two adjacent dword zero stores that the game emits with their own `xor eax,eax` (while another
  zero register such as EBX is live): write them as the 8-byte `for (k < 8) Fld<char>(this, off + k) = 0` loop (0x14B3D0 13 -> 6; same loop
  in the 0x14DDF0-era initialiser at audio_015.cpp ~2772)."
- RULES.md (one line): "Which induction pointer the game advances first = which local is declared first in the loop body (0x122830 45 -> 39:
  `src = dmg + i*0x40` before `w = c + 0x820 + i*0xC0`)."
- No header, symbols.csv or shared-harness changes were needed.

## Files changed

- src/audio/audio_015.cpp: CAudioGame1150::Init (0x14B3D0) loop clear, 0x544 and 0x530/0x538 store order, annotation not updated
  (the `// FUNCTION:` NONMATCHING note still shows the old score; coordinator: replace with "13 -> 2 w2d").
- src/traffic/C_vt_003B1188.cpp: CVehicle::Func_122830 (0x122830) loop declaration order.
- src/physics/physics_002.cpp, src/physics/corona.cpp: restored to their original text after the 0x130C80 / 0x12A210 experiments.
- Behaviour changes: none (same stores, same values; store order of independent fields and two declaration swaps).

## Follow-ups

- 0x14B3D0 at 2: remaining rows are `movss [esi+0x53c], xmm2` (game stores the entry-hoisted 15.0 from XMM2; ours reloads it into XMM0)
  and the next load's register; try making 15.0 used a second time earlier, or reorder 0x53C relative to 0x52C.
- 0x122830: the zero in XMM0 (game) vs XMM1 (ours) over the whole tail; try a named `const float zero` or moving the 0x1C0 float group.
- Scanner leads: regswap `temp` rows for 0x125E20 (+0x5BF), 0x122270 (+0x20C), 0x126520 (+0x7D3), 0x107950 (+0x61), 0x1084E0 (+0xD7)
  are single-row candidates; none was attempted here.
