esc26: XMM register choice under LTCG (float param XMM, XMM numbering in bodies)
=================================================================================

Result: 0 of 8 assigned functions MATCH. 3 have their XMM problem solved (RoadWalk, FeSetPulseRect, and
SegmentHitsSphere's Dot address), with smaller diffs left. Per-TU counts are unchanged:
cameratuning 13/24, C_vt_003A93D0 7/12, C_vt_003AB4D0 8/12, math_001 8/14, ai_002 0/1. The caller TU
score_008 is still 1/1. No match was lost.

va        | size  | result      | attempts | note
0x1634A0  | 0x18C | NONMATCHING | 5  | ROOT CAUSE: the draft lacked the whole `while (dist < 0)` backward loop. With it added, every XMM register matches (dist=XMM0). Left: integers only (i in CX vs DX, m_dist not hoisted in the backward loop, the node path reuses the track register). Kept per-use node expressions (better).
0x159E80  | 0x1A8 | NONMATCHING | 5  | CAUSE: ours forwards the stores `m_b0 = fov` / `m_b4 = a` into the Solve(…, m_b0, m_b4) arguments, so fov lives until the call (XMM1). The game reloads both from the rig, so fov dies at +180 (XMM0). Any construct that broke the forwarding (CMatrix struct copy, CVec4::operator=) gave fov=XMM0, but both go out of line. No in-line blocker found. Source restored unchanged.
0xD7730   | 0x6D  | NONMATCHING | 10 | Not R8: a leaf where 0.5 is loaded at entry and interferes with the (int)t temporary (game: loaded after the zero compare, sharing XMM2). Tried: 4 m_28 forms, double literals (one gives the game's late-load shape for another constant), and a probe function using 2.0/1.0/0.5 in all 6 first-use orders (no effect at all). Unchanged.
0xD7E00   | 0xF4  | NONMATCHING | 7  | FIXED XMM: `CVec2 sz(size->x*s, size->y*s)` loads both components before storing (2 extra live XMM, t->XMM3); `CVec2 sz = *size * s` gives t=XMM1. Plus c.w/colour stored after p = anchor - half (diffs 57->25). Left: colour copy via EDI (game ESI), first size load above the pushes.
0x1B0500  | 0x150 | NONMATCHING | 10 | Fixed `lea ecx` -> `mov ecx,eax` with `const CVec4 &q = p; q.Dot(q)` (diffs 22->15). Left: pure to/from XMM3/XMM4 swap. Tried: direct seg->to/seg->from, two-step p, _mm_sub_ps dir, load order, decl order, and flags /G7, /Ox, /O1, /Ob2, /arch:SSE2.
0x169490  | 0xAD  | NONMATCHING | 12 | The commutative add destroys `now` in ours and `duration` in the game. Operand order is canonicalised (`now + duration` gives identical code). Tried: global/m_startTime reloads, += form, end local, ==-1 first, extern declaration order, driver pin sets (worse: 11/25 diffs), and flags. Unchanged.
0xD3F30   | ~0x150| NONMATCHING | 1  | Diffed only: the same "first-defined value gets the lower XMM in the game" swap (x=XMM5, 0.5=XMM6). No new variants beyond the worker's list.
0xE4270   | ~0xD0 | NONMATCHING | 3  | Register numbers already match; only the load order of zero/0.5. The constructor's right-to-left argument evaluation is NOT the cause (member assignments give the same order). Unchanged.

New matching rules (docs/research/ltcg-matching.md "Float parameters in the wrong XMM: look at the body first (esc26)"; RULES.md R8c)
- A float param in a higher XMM than the game means extra XMM values are live in OUR body. Check, in this order:
  (1) missing code: compare size and blocks (0x1634A0);
  (2) multi-argument constructors, which evaluate and load every argument before any member store: use
      the operator form that stores member by member (0xD7E00);
  (3) a store forwarded into a later read of the same field, which stretches the param's range (0x159E80).
- `p.Dot(p)` computes the address twice; `const CVec4 &q = p; q.Dot(q)` gives `lea eax / mov ecx,eax` (0x1B0500).
- Negative results: first-use order of literals in the TU does not affect allocation or load order
  (0xD7730 probe). /G7, /Ox, /O1, /Ob2 and /arch:SSE2 don't flip the equal-standing swaps. Member
  assignment and a constructor give the same constant-load order (0xE4270).
- Open: equal-standing swaps. The game gives the lower XMM to the first-defined value (to<from,
  duration<now, x<0.5); ours does the reverse. No source form found; leave these to the permuter.

Files touched
- src/camera/cameratuning.cpp (RoadWalk: backward loop, per-use node expressions, annotation)
- src/frontend/widgets/C_vt_003AB4D0.cpp (FeSetPulseRect body + annotation)
- src/cg1/math/math_001.cpp (SegmentHitsSphere q-reference + annotation)
- docs/research/ltcg-matching.md (new section), docs/RULES.md (R8c line)
- Restored unchanged: src/camera/C_vt_003A93D0.cpp, harness/ai/ai_002.drv.cpp
- Scratch: build/agent_esc26/ (h.sh harness wrapper, var.py variant runner, v_*.txt variant sets)

Split corrections: none.
Merge items for header owners: none. CVec2/CVec4 headers are unchanged.
Proposed config/symbols.csv rows: none (no new addresses).

Other NONMATCHING VAs from `nmclusters.py --show xmm` where R8c is worth checking (not edited):
- CVec2 two-argument constructor or late-built vector, with a shifted float: 0x000EEF50 (size.x*0.5 order),
  0x0004F520 (pos built last, x in XMM2), 0x000D4080 (anchor x copy in xmm6), 0x0004EF50 (t in XMM2),
  0x000CD190 (icon height XMM0 / 0.5).
- Forwarded store / long param range: 0x001631E0 and 0x001630D0 (FLT_MAX in XMM4 at entry), 0x001CA270
  (pos XMM4-6 vs XMM3-5), 0x0013E640, 0x00170100 (scale reloaded vs kept in XMM2).
- Equal-standing swap class (permuter): 0x00169490, 0x001B0500, 0x000D3F30, 0x000E4270, 0x000179D0,
  0x00024A40, 0x000EC920, 0x001CC2C0.
