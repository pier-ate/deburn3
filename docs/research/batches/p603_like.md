p603_like report (matched 1 of 19 assigned; 0xc2ed0 MATCH)

va | size | status | attempts | note
0xC2ED0 | 0xF0 | MATCH | 3 | NEW. Reset: the game's loop is a rolled do/while over &m_label[] (frame = p[-2]) with `int layer = m_layer + 1;` read inside the body (shared (layer+1)*16). Pointer-walking do/while stopped the unroll (137 -> 86 insns); the layer local inside the body fixed the rest. The old note blamed the out-of-line Free; it was the loop unroll.
0xA9120 | 0x281 | NONMATCHING | 0 | not retouched (earlier note: block layout of the back arm; 24 moved/15 operand)
0xA3B30 | 0x10A | NONMATCHING | 0 | not retouched: orig reloads the id low word from its stack slot for the fallback return, ours caches it in ESI (14 extra/14 operand)
0xE4340 | 0xCC | NONMATCHING | 0 | convention (spr in EBX, ret 8, frame 0x10 vs ours stack param); not retouched
0xE47B0 | 0x8E | NONMATCHING | 0 | convention (uv=EAX, slot on stack ret 4, frame 0x1C); not retouched
0xA52F0 | 0x210 | NONMATCHING | 0 | 27 operand/18 missing/17 moved; too large for the budget
0xA5EE0 | 0x14E | NONMATCHING | 0 | not attempted
0xCAEF0 | 0x114 | NONMATCHING | 2 | 4 moved: orig stores m_active (mov [ecx+a],bl) before the m_left load, ours loads first. Tried `m_left != 0`, local `left = m_left` before the store: same. Source left as it was.
0xD76D0 | 0x5B | NONMATCHING | 3 | orig: dest via `lea edx,[eax+0x20]`, src absolute [ecx+..], one temp ESI, m_2c store via EAX. Tried int[6] element copy and loop: compiler folds the dest to [eax+0x20] (26 insns, no lea). Struct copy gives src lea/dest lea with EDI. Restored struct copy.
0xDD9C0 | 0x324 | NONMATCHING | 0 | not attempted
0xAFC00 | 0xC1 | NONMATCHING | 0 | scheduling (orig hoists the g_promptButtons[2].first load and `xor ecx,ecx` above the text branches); not retouched
0xF9240 | 0xE0 | NONMATCHING | 0 | scheduling of draw/pos.x stores; not retouched
0xF9320 | 0xE8 | NONMATCHING | 3 | draw store: orig puts it after the 1.0f movss load and before the divss; tried draw last and draw after colour (worse: 5 operand); restored the original order (best, 3 operand/2 moved)
0xEEFD0 | 0x82 | NONMATCHING | 1 | tried FreeInline in the loop: hoists (layer*16+4) (add eax,4) while the orig keeps `lea esi,[esi+edx+4]` per iteration; reverted
0x8AB50 | 0x113 | NONMATCHING | 0 | 8 regalloc (EDX vs ECX for this+8 lea), earlier agents tried many forms
0x70B40 | 0xAB | NONMATCHING | 0 | push order of the Setup `this`; not retouched
0xF2140 | 0xDF | NONMATCHING | 0 | stack slots: ours reserves 8 extra bytes (glyph at +0x10 vs game +8); not retouched
0x61E00 | 0x38 | NONMATCHING | 0 | scheduling (m_dirty store between pushes); not retouched
0x6E370 | 0x67 | NONMATCHING | 1 | annotation fixed ("symbol not found" came from `// FUNCTION: 0x6e370 NONMATCHING`; now `(NONMATCHING block order, see below)`; harness finds it). Diff 16 moved: block order (case-3 body falls through before the m_18 chain) still differs.
0x6FCF0 | 0xA4 | NONMATCHING | 0 | SetText arg register allocation; not retouched

TU counts (progress.py, before -> after): whole tree 2624 -> 2626 matched (the +2 includes other agents' work); C_vt_003AB4B8 2/6 -> 3/6 matched. No other touched TU changed (C_vt_003AB4D0, C_vt_003AB568, C_vt_003AB528, render_007, C_vt_003AC170 all restored/annotation-only).

New rule (candidate for docs/research/ltcg-matching.md): a 2-iteration loop over adjacent arrays that the compiler fully unrolls (our 137 vs orig 89 insns) is kept rolled by walking one pointer (`CFeSprite **p = m_label; do { ...p[-2]...; p++; n--; } while (n);`); the game's counter lives in a stack slot ([esp+0x10]=2). Also read (layer+1) inside the loop body, not as a hoisted local outside it.

Split corrections: none.
Merge items: none (no shared header changed).
Proposed symbols.csv rows: none.
Ctxpack notes: tryfn.py prints each function's diff BEFORE its status line (confusing with head); the pack's header says nothing about this. lookalike sources in this batch were rarely useful (the 72-79% look-alikes differ in convention, not body).

Files changed:
src/frontend/widgets/C_vt_003AB4B8.cpp
src/frontend/flow/C_vt_003AC170.cpp
