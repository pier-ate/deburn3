p578_harnessfix report

Source of the list: build/finallink_esc63a/finaldiff.json rows with harness "differs" and state identical/masked-equal (10 functions, not 9).

va       | fn                      | result      | cause / fix
0x18050  | CInput::Init            | MATCH       | g_timeNow (a data-blob global in the final link, no src definition) was a plain definition in the driver, so the compiler hoisted its load above the stores through pads[]. Fix: definitions moved to new harness/game/game_005.standins.cpp plus `void *volatile harness_escape_g005[] = { (void *)&g_timeNow };`. (Moving the definitions alone did nothing; the escape is what matters.)
0x98d20  | BuildHelpText           | MATCH       | WStrNCat stand-in (g_hlLib clobber, dst[0]=1) was opaque; in the link the real body is visible, which changes how sep[] stores are scheduled. Fix: the stand-in in C_vt_003ABE54.help.cpp now has the real body (copy of src/cg1/string/string_001.cpp).
0x146480 | CAmbientSlots::IsAnyAudible | MATCH   | CVoice::IsPlaying stand-in called g_abFp() (clobbers XMM0); the real 0x1CCDD0 is an integer leaf touching EAX/ECX/EDX only. Fix: faithful body of the jump-table leaf (noinline) in audio_014.standins.cpp. Also fixed the stand-in's wrong fields (it read +0x31/+0x37, real reads +0x34/+0x37/[this+0xc]+0x8a). audio_014 28 -> 29, no loss.
0xf30f0  | InitGlobeSprite         | MATCH       | g_localOwnerId/g_scratchLock defined in the driver and not address-taken, so the load was hoisted above the sprite stores. Fix: `void *volatile g_fe3dEsc[] = { &g_localOwnerId, &g_scratchLock };` in fe3d.drv.cpp.
0x187ac0 | FxGlowStreaksSided      | MATCH       | CGlowPool::Add stand-in (g_sink2 + XmmBusy3 call) clobbered more XMM than the real leaf, so xorps xmm3 could not be hoisted out of the loop. Fix: real body (copy of src/render/render_016.cpp 0x42B00, noinline) in corona.drv.cpp. 0x187c70 (same note) still differs.
0x21d60  | C_vt_003AADFC::OnMessage | not fixed  | tail-call arms (jmp [edx]) vs push/call/ret; not investigated beyond reading the driver (Poll stand-in takes &msg; statemachine.cpp included as real). Ideas: real Poll body, or escape differences.
0x38d10  | Render_Begin            | not fixed  | frame 0x54 vs 0x64; tried dropping the HARNESS-LINK /d2 inliner flags (no change, reverted).
0x43020  | BeginShapeParticles     | not fixed  | not attempted beyond reading (harness already uses the real d3d8ltcg.lib + g_keepD3D).
0x44470  | BeginSparks             | not fixed  | same cause as 0x43020; not attempted.
0x16fcd0 | GetChannelRisk          | not fixed  | stack-slot swap of caller's dead param homes; driver already PIN_METHODs it; not attempted.

Matched 5 of 10.

TU counts (progress.py, before -> after), MATCH/targets:
game/game_005.cpp           1/2 -> 2/2
frontend/online/C_vt_003ABE54.cpp  2/10 -> 3/10
audio/audio_014.cpp         28/53 -> 29/53
frontend/render/fe3d.cpp    3/8 -> 4/8
physics/corona.cpp          13/54 -> 14/54
profile/profiles.cpp 8/9, render/render_009.cpp 5/8, render/render_018.cpp 1/2, render/render_020.cpp 2/4: unchanged (no edit kept).
No fresh final link was run; src changes are annotation comments only (NONMATCHING notes removed), so link state is unchanged.

New rules:
- A global that is a data-blob (no src definition) in the final link must be address-taken in the harness (harness_escape array) even when the driver defines it, or loads get hoisted above stores through pointers (0x18050, 0xf30f0). Moving the definition to another harness file is not enough.
- A stand-in for a function whose real body is small, a leaf and visible in src should be a copy of the real body (noinline), not an opaque g_fp() clobber: the opaque call clobbers XMM0-3 and changes store scheduling/constant hoisting in callers (WStrNCat 0x1B2EA0, CVoice::IsPlaying 0x1CCDD0, CGlowPool::Add 0x42B00). Check the callee's XMM use in the original disassembly.

Files changed:
harness/game/game_005.drv.cpp
harness/game/game_005.standins.cpp
src/game/game_005.cpp
harness/frontend/online/C_vt_003ABE54.help.cpp
src/frontend/online/C_vt_003ABE54.cpp
harness/audio/audio_014.standins.cpp
src/audio/audio_014.cpp
harness/frontend/render/fe3d.drv.cpp
src/frontend/render/fe3d.cpp
harness/physics/corona.drv.cpp
src/physics/corona.cpp
(harness/render/render_009.drv.cpp was edited and restored to its original text.)

Merge items: none. symbols.csv rows: none.
Pack/tool notes: tryfn prints a function's diff BEFORE its "differs" line (the lines above a name belong to that name); the 10 candidate rows carry no src/file field in finaldiff.json rows.
