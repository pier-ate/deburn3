Batch p45_hot report

va | size | status | attempts | note
0x001C99D0 | 0x15c | NONMATCHING | 3 | FindBankSound (src/cg1/audio/audioengine.cpp). Complete body (binary search of 16-byte entries by id - id%1600, then random variant from the two trailing hex digits of the trimmed name). Diff: original keeps bank in EBP and reuses its stack-param slot ([esp+0x2c]) for hi and for the base-digit out param, and spills the 64-bit key to the stack; ours reads bank from its slot and keeps key hi in EBP. flags is tested as a byte. Tried: CONV_STACK on params, (unsigned char)flags test.
0x0006F900 | 0x315 | MATCH | ~9 | C_vt_003AC108::OnMessage (src/frontend/flow/C_vt_003AC108.cpp). 10/10 in TU. Real body replaces the driver's empty stand-in.
0x000289D0 | 0x379 | MATCH | 2 | C_vt_003AA240::V02 (src/gamemodes/gamemodes_013.cpp). 59/70 in TU (was 58/69).

Pack note: batch sizes 0x384 / 0x39c were wrong, real ends 0x6FC15 and 0x28D49 (pack already said so).

New matching rules
- Flow-state OnMessage that calls its per-sub-state handlers (matched static-like helpers in the same TU): forward-declare the helpers __declspec(noinline) before use, otherwise LTCG inlines them into OnMessage (and the earlier matches stay MATCH).
- Block order of a switch follows the case labels in source order: jump table 0:A 2:B 3:C 5:D with C placed before B in the binary means write case 3 before case 2.
- A shared error block that two failing paths reach (one from inside an if, one inline in the else arm) and a shared tail that the inner switch default jumps into: write goto error / goto activate labels (error inside the else's failure branch, activate after "m_mode = 0"), plain nested early-returns lay the blocks out in the wrong order (0x6F900).
- `int p = pos - 1; ... if (p != 0)` moved registers (p in EDX, CgsID pair in ECX:EAX); `switch (pos) { case 1: A; break; default: B; break; }` gave the original (p in EAX, CgsID in EDX:ECX) (0x6F900 modes 5/6).
- Stand-in whose `this` the caller must see clobbered (original callee writes ESI, caller keeps its own object in EDI): write the this-derived value into a local that is used afterwards (CLobbyClient *p = this + k; use p), else LTCG keeps the caller's pointer in ESI across the call.
- CONV_STACK(product) on a stand-in with callee-pop and a char* stack arg stops the arg being promoted to EAX.
- Show stand-in (0x75DB0) must keep the full 3-call body from harness/frontend/flow/C_vt_003AC170.drv.cpp (locals x,y used after the calls) for messageId to arrive in EBX.
- Group C mode V02 (0x289D0): `and esp,-8; sub esp,8` frame is reproduced by ALIGN_NEED() in the UpdateCarParts and HudInitModeWidgets stand-ins (with the real Func_2A5D0 and the existing ScoreUpdate/Activate stand-ins in that driver this reached four W callees).

Split corrections: none.

Merge items (headers, additions only)
- include/gamemodes/gamemode.h: C_vt_003AA240 gains `virtual void V02();  // 0x289D0` (override of CGameMode::V02; vtable layout unchanged). Any harness that instantiates C_vt_003AA240 now needs a definition (only gamemodes_013.drv.cpp does today; it links the src one).
- include/gamemodes/modec.h (end): `struct CHud; void __stdcall HudInitModeWidgets(CHud *hud);` (0x52CE0, src/hud/hud_009.cpp) and `void UpdateCarParts();` (0x23DE0, src/gamemodes/gamemodes_003.cpp).
- Harness files changed: harness/cg1/audio/audioengine.drv.cpp (removed FindBankSound stand-in, added `CRandom g_soundRandom;`). Other TUs keep their own FindBankSound stand-ins (harness/audio/soundcore.standins.h, harness/audio/audio_017.drv.cpp); the pack's list of stand-ins was right.
- harness/frontend/flow/C_vt_003AC108.drv.cpp: OnMessage stand-in removed; added g_netSession storage, Show, CLobbyClient::OpenRankQuery/CloseRankQuery stand-ins. harness/frontend/flow/menuflow.drv.cpp keeps its own empty C_vt_003AC108::OnMessage (does not include the src).
- harness/gamemodes/gamemodes_013.drv.cpp: added g_hud, g_audioTime, UpdateCarParts, HudInitModeWidgets stand-ins, hudplayer_min.h include.
- src/gamemodes/gamemodes_013.cpp also includes hud/hudplayer_min.h now. It defines a local CSessionTaskView (16 dummy virtuals + Slot16) for the g_session+0x1B8 object (vehiclemodel.cpp:127 has another view of the same object; a shared declaration would be better).

Proposed symbols.csv rows (only if not already present)
0x000289D0,C_vt_003AA240::V02,function,thiscall,medium,p45_hot,group C online mode state machine (slot 2); state at +0x60; state 6 = racing/finish logic
0x0006F900,C_vt_003AC108::OnMessage,function,thiscall,medium,p45_hot,msg 0 reset 2 close rank query 3 entered state 5 dispatch result to FlowState108_* by +0x18
0x001C99D0,FindBankSound,function,custom(id=eax; bank,flags stack; ret 8),medium,p45_hot,binary search in a sound bank by id-id%1600; random variant from trailing hex digits

Pack gaps (for tools/ctxpack.py)
- 0x6F900 pack: Show (0x75DB0) listed without saying that titleId=0x81 is the stack arg after `this` (push order), messageId=EBX, prompt=EAX; had to read the existing stand-in.
- 0x289D0: HudInitModeWidgets and UpdateCarParts had no decl in include/ (pack said so); the vcall target (g_session+0x1B8, slot 16) had no class view in the pack.
- Pack did not flag that the harness driver for the TU needed new stand-ins (g_hud, g_audioTime, g_netSession storage); those came from link errors.
- 0x1C99D0: pack did not show that HexDigitValue's two out-params live in the stack-param slots of the caller (flags at +0x30, bank slot +0x2c) - visible only in the disassembly.
