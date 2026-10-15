p608_close: 18 assigned, 1 matched (0x988D0), 17 NONMATCHING (not all re-attempted; see notes)

va | score before -> after | status | cause / note
0x988D0 | 11 -> MATCH | MATCH | Func_98BC0() belongs INSIDE `if (*cursor != old)`: the game's `je` for cursor==old goes to a bare return (0x989E2), the type-skip goes to the tail jmp. Also the item type is a local (`unsigned char type = Items()[m_40].type`), which removed the extra lea.
0xB0E50 | 14 -> ~8 | NONMATCHING | store order `list->pos = *start + *first; *total = rows; list->count = rows;` cut 5 operand+extra+missing to 3 operand + 2 moved; left: game loads dx=[ef8], then add [ef0], and stores total before pos. int/short pos locals were worse.
0xCB040 | 9 | NONMATCHING | regalloc xmm2/3/4; 3 variants (hoisted one/half/x/y locals, y-only local, shared pivot) all worse (18, 18, 37 rows).
0xD4180 | 9 | NONMATCHING | btnPivot slot [ebp-0x1c]: braces around btn block (no change), btnPivot at top, textPos-first in the alt arm (slots ok but init order breaks): all worse.
0x6A100 | 11 | NONMATCHING | 4 variants (!=3 first, ptr after, early return) none beat the original (push esi before cmp, not shrink-wrapped).
0xB5AE0, 0xEA640 | 11 | NONMATCHING | same family as 0xCD560/0xEEFD0: FreeInline list reload ECX/EDX order; not attempted beyond notes.
0xB8730 | 11 | NONMATCHING | call into 0xB6ED0 (CFeTallySprite::Setup, NONMATCHING in-TU, this on stack, game this=EAX); not fixable here.
0x61E00 | 12 | NONMATCHING | scheduling (store between pushes); not retried.
0x6E410 | 12 | NONMATCHING | `push edi` before the switch test: game edi is only the `mov edi,1` SetState arg; not retried.
0x85DB0 | 12 | NONMATCHING | callee 0x85880 (Func_85880) is NONMATCHING with this on the stack (game this=EAX): the call-site rows come from that, not from this function. Fix 0x85880's convention first.
0x98370 | 12 | NONMATCHING | known frame/EBX issue; not retried.
0x6DAC0 | 13 | NONMATCHING | now only 5 stack-slot rows: orig struct {found at esp+0x17, info at 0x18}, ours 4 lower (0x13/0x14) with the same 0x44 frame. A leading `int` in the struct grew the frame by 8 (16 rows): reverted.
0x6E4C0 | 13 | NONMATCHING | not retried (p594 tried 9 variants).
0x7F9D0 | 13 | NONMATCHING | `push ecx` (game reuses ECX=0x550CB0 after the 0xD5AD0 Release call, which keeps ECX) vs ours push imm: the 0xD5AD0 stand-in/convention should preserve ECX; not done.
0x84DD0 | 13 | NONMATCHING | 3 variants (byte local, pointer-to-flags, do/while) all 8 rows, no gain.
0xCD560 | 13 | NONMATCHING | FreeInline / manual inline variants: 7 rows each, no gain (layer*16 vs layer*16+4 hoist; same as 0xEEFD0).
0x9E880, 0xC9870, 0xED960 | 14 | NONMATCHING | looked at the diffs only (scheduling/order of independent loads/stores); not attempted.

TU counts (progress.py): C_vt_003ABE54 4/10 (0x988D0 now matches; was 3/10), C_vt_003AB5D0 6/12 (unchanged), C_vt_003ABF9C 5/15 (unchanged), C_vt_003AB568 3/5 (unchanged), flow_019 3/9 (unchanged).

New matching rule: when a branch target differs by a few bytes (`je +0x112` vs `+0x105`), disassemble the ORIGINAL target (xbedis) before touching registers: here it was a bare ret, meaning a call lives inside the `if`, not after it.

Files changed:
src/frontend/online/C_vt_003ABE54.cpp
src/frontend/online/C_vt_003ABF9C.cpp
src/frontend/widgets/C_vt_003AB5D0.cpp   (btnPivot wrapped in a brace block in Func_D4180; no behaviour change, still NONMATCHING, same rows)

Context pack gaps: tryfn.py prints each function's diff BEFORE its status line (confusing; whole-TU diffs of other functions are interleaved); variants.py replaces everything up to the next `// FUNCTION:`, so static/extern lines in between must be copied into the variant file.
