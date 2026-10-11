p481_conv report (0 of 12 matched; 1 convention fixed, 11 examined/not matched)

va | size | status | attempts | note
0x00108EF0 | 160 | NONMATCHING | 0 edits (1 diff run) | not a boundary problem: only the load/schedule order of [edi+0x204]/[edi+0x1cc]/ebx push differs (scheduling); left as is
0x001637C0 | 166 | NONMATCHING | 0 edits (1 diff run) | not a boundary problem: callee (CQuatPos::ToMatrix 0x13E50 / 0x40AE0) stand-ins vs ours and body-wide slot differences; left as is
0x001C4950 | 166 | NONMATCHING | 0 edits (1 diff run) | not a boundary problem: store/load scheduling and spill slot offsets (esp+8 vs +0x10); left as is
0x0006DD70 | 173 | NONMATCHING | 0 edits (1 diff run) | tryfn window shows the whole flow_019 handler; existing note (state in ECX, m_done store order) stands; no new idea; left as is
0x00178AD0 | 173 | NONMATCHING | 0 | existing note (node/view/out register naming, 0x178B80 stand-in conv) stands; not attempted
0x0015C070 | 177 | NONMATCHING | 0 | existing note (16-aligned frame, who-flag in DL) stands; not attempted
0x001B81B0 | 177 | NONMATCHING | 0 | body-level (strength-reduction base +0xA8); not attempted
0x000509B0 | 180 | NONMATCHING | 0 | existing note (EBP frame once Rebuild calls SetImage/Setup); not attempted
0x000FAC70 | 188 | NONMATCHING | 4 | boundary now fixed, see below; one difference left: EBX pushed at entry in the game, lazily around the pass calls in ours
0x000B6ED0 | 190 | NONMATCHING | 0 edits (1 diff run) | analysed only: the game callers (0xB6D00) pass this=EAX (fresh Alloc result), anchor=ESI, pivot=EDX, size=ECX; declaration (anchor,pivot,size) is right; this-on-stack cause still open (note kept)
0x000315C0 | 203 | NONMATCHING | 0 | body-level (matrix read through EAX); not attempted
0x00074680 | 205 | NONMATCHING | 0 | existing note (index in EDX); no new idea; not attempted

0xFAC70 FeEndView (src/net/net_002.cpp), the only function changed:
 - The game's FeEndView is a sprite draw callback (its address is stored in C_vt_003AB4D0.cpp:1704), so it keeps the declared all-stack convention (stack[+8] = bounds, unused first param). The driver called it directly, so LTCG put bounds in EDI. Fix: PIN_FUNC(FeEndView) in harness/net/net_002.drv.cpp (no source change; CONV_STACK in the body also worked but is not needed).
 - FeViewPassA stand-in (0x41480, original regs[ebx]) took the record in ESI. Now uses the recipe-5 shape (call, then a two-local loop, then two uses of rec after it): it takes the record in EBX like the game.
 - CGraphicsManager::RenderWater stand-in (0x3D9E0, this=ESI, pass=EDI): replaced the one-liner by the body shape of harness/app/worldtime.standins.cpp; now the call site sets `xor edi,edi; mov esi,&g_graphicsManager` like the game.
 - Left: the game pushes EBX/ESI/EDI at entry; ours pushes EBX only around the PassA/PassB calls (Lazy saves, RULES esc23). Function stays NONMATCHING; annotation updated.
 Files changed: src/net/net_002.cpp (FUNCTION note only), harness/net/net_002.drv.cpp (PIN_FUNC FeEndView, PassA, RenderWater). TU status unchanged: 1 of 3 functions matched before and after (SetupPanel); no regression.

New matching rules:
 - A function whose address the original stores as a callback (sprite draw hook) must be PIN_FUNC'd in the driver or LTCG customises its convention (bounds in EDI instead of the stack). Check "who stores &F" with xbedis --callers / grep for the cast.
 - Stand-in for a callee whose only register is EBX (PassA 0x41480): rec used twice after the loop, loop with two int locals, as in recipe 5; worked first time here.

Split corrections: none.
Merge items: none (no include/ changes).
Proposed symbols.csv rows: none.
Context pack / tool notes: tryfn.py output for a target that is a stand-in-harness extent can print the neighbouring function's diff after the status line (0xB6ED0 printed a different function's body, and the 0xFAC70 diff printed DrawFePanel's); the diff for the requested target is hard to find in the output. equiv.py "different (convention)" is frequently wrong for these 12: five of the first six are scheduling/regalloc differences with the same boundary.
Tool calls used: about 37.
