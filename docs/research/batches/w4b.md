# w4b: 0x115130 CarMgrCall (main), 0x110AF0 EntityBankUpdate_110AF0 (backup)

No MATCH gained; no MATCH lost (tools/tuscore.py --cmp: 23/37 score 0, 2 changed, 0 gained, 0 lost).
A permuter ran per function (900 s / 420 s, 6 workers), stopped before finishing.

| va | size | before | after | note |
|----|------|--------|-------|------|
| 0x115130 CarMgrCall | 3700 | 604 | 376 | structural repair below; frame still 0x124 vs 0x114 |
| 0x110AF0 EntityBankUpdate_110AF0 | 1585 | 315 | 240 | sweep entry copy + nested overlap test |

## 0x115130 block map (game vs source)

Frame `and esp,-16; sub esp,0x114`; ebx/esi/edi pushed after the myPos copy. Game slots (esp-relative, after the pushes):
0x14 limit, 0x18 range, 0x1c cars-loop pointer / traffic dist / f, 0x20 case-0 vector, 0x30 `d`, 0x44..0x5c clamp temps +
IsNearZero float + force, 0x60 Length tmp, 0x78 nearCount, 0x7c dist (Length's own `r` slot: no separate store), 0x80 nd[4],
0x90 pos copy, 0xA0 myPos, 0xB0 nc[4], 0xC0..0x11F the other six switch vectors (one slot per arm).

1. Prologue: myPos copy (int moves), id scan `m_ids[0..3]`, range/force (wide A pair, narrow B pair, else two FindCarIndex).
2. Traffic loop: edi = &g_trafficDrivers[0].m_174, pointer walk ending `cmp edi,0x63DE24`; calls 0x111750 with racer=EBX,
   mgr=ESI, then reloads both from [ebp+8]/[ebp+0xC].
3. Cars loop over `mgr->m_cars` (mgr = the parameter): i in EDI, c in ESI, f in EBX, walking pointer in [esp+0x1c]; near
   list: sorted insertion, `nd[k-1]`/`nc[k-1]` indexed from 1-based k, `limit = nd[3]` when the list is full.
4. Pool loops (0x71E894 stride 0x4E0 x64, 0x70F894 stride 0x780 x32): ABSOLUTE addresses and masks (0x734FA8 / 0x734FB0).
   They name the singleton g_carMgr (0x64B310), not the `mgr` parameter; both end on `cmp esi,end`, i only feeds `__allshl`.
5. Tail: SetPartTarget, then the near list walked backwards (nc[n-1], n--).

### What changed structurally (604 -> 376)
- Near list: `float dist` (Length's `r` slot is the variable, no extra store) + `float nd[4]; SBlastCar *nc[4]` indexed `k-1`
  (the draft's nd[5]/nc[5] with nd[0]=dist cost 0x20 frame bytes and an extra store). 0-based `k = n-1` unrolls the shift
  loop (+150): keep the 1-based `k`.
- **Comparison direction is code**: `while (0 < k - 1 && ...)` instead of `k - 1 > 0 && ...` moved `d` and the case-0 vector to
  the game's slots 0x30 / 0x20 (604-ish -> 376, 150 points). Same idea gained 75 on 0x110AF0 (`a.0x84 < b.0x94`).
- Traffic loop: `for (int ti...) &g_trafficDrivers[ti]` gives the game's pointer end compare (the draft's
  `drv < g_trafficDrivers + 254` made a stack down-counter).
- Pool loops use `(SMgrBlast *)&g_carMgr` (absolute addresses, pointer IV) instead of `mgr->`.
- `CVec4 d` block-scoped in the cars loop (frame 0x134 -> 0x114 in that step).
- Case 1 / 4 / default vectors declared at function scope (permuter finding; kickB/kickE/kickD).
- `m_flags |= 1` before `m_mode = 2`.
- Behaviour: none changed. The permuter's best.cpp had `nearCount = ++n` inside the tail loop (infinite loop): rejected, a
  semantic bug the guard did not catch ("flagged").

### Left (376)
- Frame 0x124 vs 0x114: nc/myPos slots 0x10 high; the final tail loop strength-reduces nc[n-1] into a pointer IV where the
  game has `[esp+esi*4+0xac]`.
- Register homes: game car=EBX, mgr=ESI, i=EDI, cars-loop pointer in memory; ours differs, and the conv verdict says
  0x111750 takes mgr in EDI in ours vs ESI in the game (same TU, score 44, loop count / mgr swap; `int count = Count()` hoist
  tried, no change). Fixing 0x111750's register homes should clear most of CarMgrCall's remaining regalloc rows.

## 0x110AF0
`SSweep entry = sweep[e]; if (entry.isMin)` and the overlap test as `if (A && B && CanSlotsInteract && a94 > b84) { if (a84 < b94
&& count < 0x100) {...} }` (permuter 240; the hoists of `t` and `racer` to function scope it also made gave nothing once the
nesting was in, not kept). Left: spilled a/b pointers ([esp+0x28]/[esp+0x30]) and cur in [esp+0x24].

## Merge items
- None for include/. harness/vehicle/surfaces.carmgr.cpp is a new stand-in: `CCarMgr g_carMgr;` (0x64B310) so the src's
  `extern CCarMgr g_carMgr` resolves in this TU's harness (racestate.h's full CCarMgr cannot share the driver's TU).
  g_entityTable in the driver is the same object under another name (aliasscan will list it).
- Suggested RULES line: "A comparison's operand direction (`0 < k - 1` vs `k - 1 > 0`) changes slot assignment and loop code, not only the
  cmp: try both directions of every inner compare in a NONMATCHING function (0x115130 604 -> 376 in one token; 0x110AF0 -315 -> 240)."
- Suggested RULES line: "Game reads a global pool by absolute address inside a function that also uses its `mgr` parameter = the pool loops name the
  singleton (g_carMgr), not the parameter (0x115130 pool loops)."

## Files changed
src/vehicle/surfaces.cpp (CarMgrCall, EntityBankUpdate_110AF0, both FUNCTION notes), harness/vehicle/surfaces.carmgr.cpp (new).
Scratch: build/agent_w4b/ (run.sh, run2.sh, logs; build/agent_w4b_before.json is the tuscore baseline).

## Follow-ups
- 0x111750 register homes (mgr ESI / loop count EDI) then re-score CarMgrCall.
- CarMgrCall: `nc` / myPos slot order (frame 0x124 -> 0x114), cars-loop IV (i in EDI, pointer spilled), the tail pointer IV.
