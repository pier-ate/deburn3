# w49af: structural repair of five NONMATCHING drafts

Scores re-measured 2026-11-22 with tools/harness.py (before -> after). 0 MATCH lost in every TU (tuscore --cmp).

| va | function | before | after | note |
|----|----------|--------|-------|------|
| 0x4FCA0 | HudDrawBoostIcon (hud_003) | 189 | 130 | statement order of the two player-car reads |
| 0x4E450 | HudDrawPopupBar (C_vt_003AB32C) | 187 | 187 | slot layout, nothing moved it |
| 0x14A710 | CAudioGame1150::Func_14A710 (audio_015) | 185 | 185 | scheduler grouping, note only |
| 0x13DCA0 | CEngineLayers::Update (vehicleaudio) | 204 | 204 | temps decoded, note only |
| 0x1989A0 | SlamImpl (score) | 198 | 198 | stand-in param registers, 7 bodies tried |

## Levers

1. 0x4FCA0: reading `right` and `left` (two inlined `GetPlayerCar(0)->steer*` reads, each a `test numPlayers / setle / dec / and`
   index computation) BEFORE `f = t - (float)(int)t` and `pulse = 1 - f*f` in the source: 189 -> 130. The game has the first
   player-count test before `cvttss2si` and the second between `f*f` and the pulse subtraction. Orders tried (t first, score):
   right,f,pulse,left 176; f,right,pulse,left 188; pulse,right,left 193; right,f,left,pulse 171; right,left,f,pulse 130 (kept);
   f,right,left,pulse 189. Rule: when the game interleaves an inlined global-indexed read with float arithmetic, move the
   read ahead of the arithmetic in the source and measure all orders; a chain of independent reads moves the scheduler's
   placement of everything after it (the constants `1.0` and the XMM homes followed).
2. Negative results (0x4FCA0): the game's Lerp result and the glow colour share one CVec4 slot at [esp+0x50] (both `lea ecx,[esp+0x5c]`
   after the three pushes). One function-scope `colour` used for both loops scores 205 (reference alias `CVec4 &glow = colour` 223);
   declaration order of lit/dim and a function-scope glow change nothing.
3. 0x1989A0: the harness stand-ins CSfxPlayer::Func_140480/140610 (harness/score/score.drv.cpp) get car=EAX pos=EDX; the game passes
   pos=EAX and car=EDX (call at 0x198A0B: `mov edx,[ebp+8]; lea eax,[esp+0x28]`). Tried 7 bodies (pos first/car first in the shifts, pos
   used three times, pos kept across g_fp(), car deref'd before or after the call, pos.x read): car is always EAX unless it falls to
   the stack or ESI (pos=EAX then). The harness is restored to the original body (198). The untried route is linking the real
   C_vt_003AD188.cpp bodies (a harness file that includes them) for score; the real callee copies EAX to ESI and derefs `[edx+0x13f4]`.
4. 0x13DCA0: decoded the temps. g_layerScaleB (3.0, XMM0) is stored to two slots ([esp+0x18], [esp+0x1c]) at the top, g_layerScaleA
   (1.0, XMM4) just before each use ([esp+0x14], then [esp+0x18] again after the first B product dies). a = (pos + right*B) + fwd*A,
   b = (pos - right*B) + fwd*A. The game also reads noKind as a dword for the last push and uses EAX for the this test (ours ESI).
5. 0x14A710: the difference is the scheduler: ours emits two same-value stores back to back from one XMM0 load; the game keeps source order
   and CSEs each constant over the stores in between (XMM4/5/1/7 hoisted before `push esi`).

## Proposed RULES.md line

- (w49af) Two inlined `GetPlayerCar(0)->field` reads (each a count test + `dec/and` index) next to float arithmetic: put the reads
  BEFORE the arithmetic in the source and try every order (0x4FCA0: right,left,f,pulse 130 vs the arithmetic-first 189); the reads' position
  moves the constant loads and XMM homes of everything after them.

## Files changed

- src/hud/hud_003.cpp (code + note)
- src/hud/C_vt_003AB32C.cpp (note only)
- src/audio/audio_015.cpp (note only)
- src/audio/vehicleaudio.cpp (note only)
- src/score/score.cpp (note only)
- harness/score/score.drv.cpp (touched during experiments; restored to its original text)
- docs/research/batches/w49af.md
- build/agent_w49af/ (scratch: h.py runs a TU's harness build with progress.py's file list)
