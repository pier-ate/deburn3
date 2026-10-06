Batch p413_fron report

va | size | status | attempts | note
0x000D19F0 | 0x3FD (batch said 0x418) | NONMATCHING | 4 | C_vt_003AB538::Func_D19F0(unsigned sel), CONV_STACK_THIS, sel=EAX, ret 4. Switch, per-case stores, calls and loop bodies match the game; register homes differ (game: const 0 in EBX, 1 in EDI, this in ESI clobbered as item pointer in the slot loops and reloaded from the stack slot; ours: this in EBP, 1 in ESI, no zero reg, slot index spilled).
0x000EA220 | 0x400 | not-attempted | 0 | slot-0 Update(float dt) of C_vt_003AB520 (this=ECX, dt on stack, ret 4, aligned frame, fcos); out of budget. Ghidra shape is in build/decomp/frontend/widgets/widgets_007.c (FUN_000ea220).
0x000A3D80 | 0x421 | NONMATCHING | 3 | COnlineScreen3ABF34::BuildGameOptionsText() (this on stack, ret 4). Calls/args follow the game; game keeps const 0 in EBP and this in EBX, ours const 1 in EBX and this in ESI; game pops cdecl args after each WStrNCat (ours batches add esp,8); empty string for WStrFormat reuses the info record start in the game.
0x000E9DA0 | 0x464 (batch said 0x478) | NONMATCHING | 1 | C_vt_003AB520::Setup (6 int args + stack this). First draft: frame 0x64 vs 0x54, this/const homes differ, camera-target loads ordered before the two byte stores (game: after). Return value unchecked.

Counts: 0 matched / 3 attempted / 4 assigned. progress.py: widgets_007 2/10, C_vt_003AB538 5/10, C_vt_003ABF34 24/38 (all unchanged, no regressions).

New matching rules / findings
- 0xD19F0 `[esp+ebx*4+0x24]` dead stores of &slot.profile: a local pointer array indexed by the loop var is kept by the compiler (written in both loops).
- A byte `empty`/flag compare `if (v < 0)` on an unsigned char widened to int leaves `test ecx,ecx; jge` with a dead minus-sign block (0xA3D80, IntToWStr number block).
- 0xA3D80: WStrNCat returns the end pointer; the game chains `p = WStrNCat(p, ...)` in some places and re-reads the buffer pointer in others.
- Count/cur locals in 0xD19F0 are dword stack slots (mov dword [esp+..]) with ushort stores only at the end.
- FindGoalSlot(req, cur, plain, key): at 0xE9F2F the pushed values are (req, cur = sel*5-1), AL = g_fe_4A1D44 (plain), EDI = sel (key).

Split corrections
- 0xD19F0 ends at 0xD1DED (size 0x3FD); 0xE9DA0 ends at 0xEA204 (size 0x464); 0xEA220 ends at 0xEA620 (0x400): the batch sizes include padding/jump tables (0xD1DF0 table, 0xEA204 table, 0xEA620 table).

Merge items (header owners)
- include/frontend/widgetmgr.h: added `unsigned short Func_D19F0(unsigned sel);` to C_vt_003AB538 (after Func_D1930).
- include/frontend/online/screens_C_vt_003ABF34.h: added `void BuildGameOptionsText();` to COnlineScreen3ABF34.
- widgetmgr.h C_vt_003AB520::Setup keeps its old declared parameter list (6 ints); src definition uses names (mode, a, b, selected, useHeap, f); return still void (unverified).
- g_options+0x3F is `pad3F` in SGameOptions (include/game/savegame.h); read via a cast in src. Suggest renaming pad3F to a bool (0xD19F0 mode 5 label select, 0x4AE1DF).

New harness files / edits
- harness/frontend/online/C_vt_003ABF34.options.cpp (new: WStrNCat, FindTrackIndex, FindVehicleIndex stand-ins, g_fe_modeTextIds, g_fe_limitTextIds, g_optionTextIds); driver got ONL_SETTEXT_CAD00, ONL_WSTRFORMAT and a BuildGameOptionsText call.
- harness/frontend/widgets/widgets_007.setup.cpp (new: AddChild, FindGoalSlot, SetupFontText stand-ins, g_feTextHeap etc., g_2dTextDraw[2]); driver calls Setup.
- harness/frontend/widgets/C_vt_003AB538.drv.cpp: CountSaves, CSaveGame::Validate, FormatInt stand-ins, g_saveDevice/g_options/g_feCurrentScreen/g_saveSpaceNeeded, g_screenMgr storage; call to Func_D19F0.
- src: SMenuItem gained `bool m_05;` (still 8 bytes); C_vt_003AB538.cpp includes gamemodes/savestate.h and score/scoremessage.h.

Proposed config/symbols.csv rows
0x000D19F0,C_vt_003AB538::Func_D19F0,function,custom(this stack, sel=EAX; ret 4),medium,p413_fron,fills the message-box item table for the mode at +0x90; returns count
0x000A3D80,COnlineScreen3ABF34::BuildGameOptionsText,function,custom(this stack; ret 4),medium,p413_fron,lobby game-options text at this+0x1384
0x000E9DA0,C_vt_003AB520::Setup,function,custom(this stack; ret 0x1C),medium,p413_fron,builds the selectable list for a mode
0x000EA220,C_vt_003AB520::Update,function,thiscall(ret 4),low,p413_fron,virtual slot 0; per-frame list animation (screen phase switch)
0x00393A8C,g_fe_modeTextIds,data,,high,p413_fron,5 text ids indexed by lobby game mode
0x00393AA0,g_fe_limitTextIds,data,,high,p413_fron,vehicle-limit text ids (0 any, 1, class+2...)
0x0039FB50,g_fe_39FB50,data,,high,p413_fron,4 text ids 0x6DA..0x6DD of the C_vt_003AB520 rows
0x00571AFC,g_fe_571AFC,data,,medium,p413_fron,anchor x of C_vt_003AB520 row labels

Context pack misses
- 0xD19F0 was labelled "WStrCopy" in the pack (wrong name; it is a widget method at 0xD19F0, WStrCopy is only a callee).
- Pack gave no Ghidra pseudo-C; had to grep build/decomp/<tu>.c.
- FindGoalSlot's real register/stack split (pack: regs[eax edi] stack[+4,+8]) needed the call-site asm to map args.
- No SLobbyGameInfo field map beyond placeholders (m_18/m_1b/m_1f offsets needed manual derivation).
