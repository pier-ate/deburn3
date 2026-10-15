esc86_close (Opus): the functions esc82_close was assigned but didn't attempt, then 0x3D9E0.

Result: 3 MATCH (0x3D9E0, 0x1B5BC0, 0x1B3210) out of 11 attempted. 29 were assigned; 3 of those (0x1A38F0, 0x151D0, 0x197920) were already matched by esc82. Row counts below are harness diff rows.

va | size | status | attempts | note
0x3D9E0 | 176 | MATCH (2 -> 0) | 1 | R9. UpdateViewBlock (0x40660) is now declared `void __stdcall UpdateViewBlock(CGraphicsManager *gm, void *block)` with CONV_STACK(gm). The old form was `__fastcall (int unused, void *block, gm)`. All 3 game callers set EDX = block before `push gm`; the fastcall form pushed gm first. LTCG still gives 0x40660 block=EDX, gm on the stack, ret 4 (its own NONMATCHING diff is unchanged). This is the esc82 merge item, done.
0x1B5BC0 | 150 | MATCH (4 -> 0) | 3 | `x -= q*K` (or `x = x - q*K`) compiles to imul -K / add. A difference that goes into a NEW variable or straight into a store compiles to imul +K / sub. Now: `unsigned rem = seconds - years*K;`, `rem -= m_month*K` (and the same for day and hour), `m_second = rem - (rem/60)*60`. Tried before the match: constant on the left, a product local, int casts, `%`, a static const K.
0x1B3210 | 136 | MATCH (5 -> 0) | 1 | One exit. The hit is `device = g_driveDevices[j]; break;`, then a `break` out of the outer loop and one `return device;`. With the inner `return` + `return device;`, `push edi` came before the strncpy call.
0x48800 | 152 | NONMATCHING (4 rows, unchanged) | 3 | The pos.x store is scheduled one slot later. Tried: the CHudSprite::Place helper, an `off` local, a pos local, size*pivot order, a CVec2 size copy, scalar x/y, a CVec2(at) temporary, and stack locals in a driver helper (like the game caller 0x4C0A9). Same scheduling family as 0x485F0 Lerp (pilot-render: about 20 shapes). The CSpriteLink/CSpritePoolList structs moved above InitFlame so that variants.py blocks end cleanly (no code change).
0x1587E0 | 88 | NONMATCHING (unchanged) | 2 | The game does `shl ecx,2` + `[ecx+table]`. A short-array view `t[i*2]` gives the same scaled form; a CLayoutPoint struct copy is worse. Reverted.
0x53DE0 | 240 | NONMATCHING (unchanged) | 2 | owner is on the stack here, in EDX in the game. This is the open R11 case (ltcg-conventions.md R11 lists 0x53DE0 as a game exception). Its only caller, CHudWidget::Init 0x4E100, has `and esp,-16` with CVec2/CVec4 locals, yet passes 3 scratch registers. A forceinline helper holding Init's vector part in the hud_010 stand-in (temporary #ifdef in hud_standins.h) changed nothing. Reverted.
0x5FB20 | 270 | NONMATCHING (unchanged) | 1 | Analysis only. The g_trackList.count load comes after both event dwords in the game, between them in ours, so ours treats the data->event store as not aliasing g_trackList.count. The esc82 list already covers the obvious forms.
0x188CF0 | 126 | NONMATCHING (6 rows, unchanged) | 2 | The game pushes ESI at entry (not shrink-wrapped). switch: 13 rows, dir first: 6, pointer select: 18, flags first: 11. The same owner-chain idiom is in ResetTrackBloom 0x19B110 (MATCH, other globals), so an inline helper is likely, but it was not tried.
0x485F0 | 138 | NONMATCHING (not changed) | 0 | Read only. The last add is `temp.y + a.y` in the game where ours has `a.y + temp.y`; see 0x48800.
0x101790 | 652 | NONMATCHING (7 regalloc, unchanged) | 2 | A bool read and a typed peer struct for the +0x6F4 -> +0x210 test leave ECX/AL against the game's EAX/CL. Reverted.
0x1DFC0, 0x26C20 | - | not attempted | 0 | esc82 covered them already (an ECX/EDX swap with no new lead; g_session EDX vs EAX).
0xFB810, 0x1C8C10 | - | not attempted (looked at diff) | 0 | Pure hoist/schedule pairs: the order of constant loads (R8b unsolved) and `add esp,0x38` placement.
0x2AEA0 0xFE170 0xFFDD0 0x1AD00 0x1A8EE0 0x279C0 0x1BB040 0x5AA60 0x24A40 0x1B7D80 0x158080 0x53AA0 | - | not attempted | 0 | Out of budget. esc82 notes still apply.

New rules (in docs/RULES.md as the esc86 line, and in docs/research/ltcg-matching.md "esc86_close"):
- `imul r,-K; add x,r` = compound `x -= q*K` (same variable). `imul r,+K; sub x,r` = the difference goes into a new variable or a store. Evidence: 0x1B5BC0, which has both forms.
- A callee-saved push placed after an inner loop's zero-trip test, jumping to the outer epilogue = one exit (`device = hit; break;` + `break` + one `return`), not an inner `return` (0x1B3210).
- R9 also applies to `__fastcall` dummy-ECX declarations. If every caller sets EDX before `push gm`, declare `(gm, block)` as `__stdcall` with CONV_STACK(gm); LTCG keeps block in EDX. A stand-in that has to keep EDX first calls a pinned `__fastcall Sink(int, void *block)` (0x3D9E0).

Split corrections: none.

Merge items for header owners:
- include/render/water.h: UpdateViewBlock's declaration changed from `__fastcall (int, void *, CGraphicsManager *)` to `__stdcall (CGraphicsManager *gm, void *block)`. Its 3 users were updated: src/render/water.cpp, src/app/boottask.cpp:588, and the stand-ins harness/app/boottask.render.cpp and harness/debug/entitymgr.lobby.cpp. Counts kept: boottask 18/20, entitymgr 25/39. 0x134D0 still passes block in EDX.
- config/symbols.csv row 0x00040660: notes still say "not decompiled"; it is decompiled in src/render/water.cpp (NONMATCHING), and the source signature is now stdcall(gm, block). The convention column is still correct.

Proposed config/symbols.csv rows: none (no new addresses).

TU counts (before -> after; progress.py --force per TU, and a full run compared per function):
render/water 7 -> 8 / 20
cg1/timer/timer_001 5 -> 6 / 6
cg1/fs/filedevice 34 -> 35 / 38
app/boottask 18 -> 18 / 20
debug/entitymgr 25 -> 25 / 39
render/C_vt_003AB368 10 -> 10 / 27
hud/hud_010 2 -> 2 / 7
camera/camera_003 1 -> 1 / 3 (edit reverted)
net/C_vt_003AC6E8 (edit reverted to the original text)
The full progress run showed 115 "lost" matches in 4 TUs not touched by this batch (gamemodes_007, hud/strikeout, frontend/widgets C_vt_003AB4D0 and C_vt_003AB500). All 4 were LNK1104/LNK1181 build races with other agents. Each was rebuilt with --force and is back at its before count (64/76, 12/23, 12/45, 27/61). No MATCH lost.

Files changed:
include/render/water.h
src/render/water.cpp
src/app/boottask.cpp
src/cg1/timer/timer_001.cpp
src/cg1/fs/filedevice.cpp
src/render/C_vt_003AB368.cpp
harness/app/boottask.render.cpp
harness/debug/entitymgr.lobby.cpp
docs/RULES.md
docs/research/ltcg-matching.md
These were edited and then reverted to their original text: src/camera/camera_003.cpp, src/net/C_vt_003AC6E8.cpp, harness/hud/hud_standins.h, harness/hud/hud_010.standins.cpp, harness/render/C_vt_003AB368.drv.cpp.
src/render/C_vt_003AB368.cpp only had two struct definitions moved above InitFlame.
