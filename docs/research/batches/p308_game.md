p308_game report (matched 0 / attempted 4 / assigned 4)

va | size | status | attempts | note
0x0005C380 | 0x689 | NONMATCHING | 1 | StrikeSpriteDraw (game_010.cpp). Frame 0x114 vs 0x154. Blocked by the out-of-line Lerp 0x340E0: the game calls it with a/b/t all on the stack, our header-inline COMDAT copy takes b in ECX. A harness stand-in named Lerp gives LNK2005 against the COMDAT copy (tried, removed). The game also builds the shadow colours/origins through CVec4/CVec2 stack temporaries. Semantics (six Draw2DPoly calls per quad, dissolve via CRandom, 0.036/2.7778 shadow ring) are reconstructed.
0x0005DFD0 | 0x6EE | NONMATCHING | 1 | MeasurePromptText (game_010.cpp). Game: EBP frame without `and esp`, quad coordinates built through CVec2 operator temporaries (store to stack, reload as ints), loop pointers spilled to [ebp-N]; ours plain float code with `and esp,-8`. Needs CVec2-operator rewrite. Function statics kScale/kOffset reproduce the lazy-init flags (0x75481C bits 0/1).
0x00015F10 | 0x68E | NONMATCHING | 1 | CRaceObj::LoadStep (new name, gameobj.cpp, bool, this on stack ret 4). Compiles/links; harness uses /FORCE:UNRESOLVED so ~45 callees keep default conventions; flow, jump table (byte table + dword table) and field offsets follow the game. Batch said 0x6e0; extent is 0x68E (ends 0x1659E, jump tables follow).
0x000165F0 | 0x6D8 | NONMATCHING | 1 | CRaceObj::FrameStep (new name, gameobj.cpp, void, this on stack ret 4). Same harness caveat. Batch said 0x708; extent is 0x6D8 (table at 0x16CC8).

Budget note: at ~50 tool calls; the four functions are large and need ~45 callee stand-ins (gameobj) or CVec2-operator reshaping (game_010), so I stopped after one compare each rather than spend retries blind.

Progress checks: progress.py gameobj 43/52 (was 43/50 before adding the two); progress.py game_010 0/5 (was 0/3; nothing matched before).

New matching rules / findings
- 0x5DFD0 and 0x5C380: `static float a[4] = {...}` function statics with constant initialisers compile to .data arrays with a shared flag word (0x75481C bit 0 = first-declared array at 0x7547B4, bit 1 = second at 0x7547A4); the game also reads them via an alias `[eax*4+0x7546F0]` = kScale[c-0x31] (same address, compiler-merged index forms).
- 0x165F0 id generator is the reassociated one-expression form `a = (a<<16) + ((a>>16) + b); b += a` (sar edx / add edx,ecx / add eax,edx), i.e. NOT CRandom::Int()'s canonical order: written inline here.
- 0x15F10 / 0x165F0 `xor ebx,ebx` in the entry stretch is the constant-zero register (esc17); the final `xor al,al` return-false block is shared (one `return false` target).
- 0x40820 is __stdcall (push 0x4D6618; ret 4): the pack's "regs[ebx]" for 0x15F10 is not a real register parameter (the function pushes ebx at entry and uses it as zero).

Split corrections
- 0x15F10 size 0x68E (not 0x6E0), 0x165F0 size 0x6D8 (not 0x708): the jump-table data at 0x1659E..0x165F0 and 0x16CC8.. were counted as code in the batch sizes.
- 0x5DFD0 size per ctx pack is 0x6EE; Ghidra says 0x6E8 (ends 0x5E6BD+1 = 0x5E6BE).

Merge items (shared headers; additions only)
- include/game/raceobj.h: added `bool LoadStep(); // 0x00015F10` and `void FrameStep(); // 0x000165F0` to CRaceObj (placeholder names).
- Header owner (core/vec4.h / render_007): the out-of-line Lerp (0x340E0) should take all three args on the stack (name the parameters directly in the asm, as src/render/render_007.cpp's NONMATCHING note says); callers of the out-of-line copy (0x5C380, 0x542D0 hud_010 sites that don't inline) can't match until then.
- Placeholder externs added in src/game/gameobj.cpp (need owners/definitions in final link): g_4D6B2C 0x4D6B2C, g_3EAD58 0x3EAD58, g_feView4D6B30 0x4D6B30, g_feFlag555D5A 0x555D5A, g_feSprites557A50 0x557A50, g_app25F4 0x4A7184, g_app2609 0x4A7199, g_4A719C 0x4A719C, g_gm4D64D8 0x4D64D8, g_activePadTable 0x4AED45, g_onlinePlayersTable 0x4AE724. Also externs of g_slotData (profile/profiles.cpp), g_entityMgr, g_feFade. Several of these alias fields of existing globals (g_app+0x25F4 = CAppState::m_25f4, g_app+0x2609, g_graphicsManager+0x368, g_widgetMgr+0x5E2A, g_onlinePlayers = existing name in screens_C_vt_003ABF34.h, g_activePad): ltcgfull will need them replaced by member accesses or the proper names.
- New placeholder callee declarations in gameobj.cpp: WaitDiscReady(CRaceObj*) 0x21790 (EBX), StatusTable_Update(CStatusTable*) 0x23800 (really C_vt_003AAE48::Update; class has no header), EntityMgr_Release 0x1AA990, EntityMgr_Prepare 0x1AA100 (stdcall), RwObjectRelease 0x1D9280, RwCameraSetup 0x1D9420, ResetPlayerSlotsB 0x190430, plus local forward decls for ResetRecords, CheckVehicleDb, RegisterBoostBarTuning, RegisterRumbleTuning, UpdateDebugMaxima and a local `class CSaveDevice { int Reset(); }` (cg1/savedevice.h needs <xtl.h>).
- Harness: harness/game/gameobj.drv.cpp now has `// HARNESS-LINK: /FORCE:UNRESOLVED` and calls g_race.LoadStep()/FrameStep() (existing functions unaffected: 43 still MATCH). harness/game/game_010.drv.cpp: removed the MeasurePromptText and PromptDrawC stand-ins (real definitions now in src), added 2D-library globals/stand-ins (g_2dCorners/UVs, Flush2D, D3DDevice_SetPalette, g_strikeColours, g_strikeSlide, g_breakerRandScale, g_hudColourMid/Lo, g_keepStrike pin).
- src/game/game_010.cpp: CPromptTextView::m_12 changed char -> unsigned char (local struct); `PromptDrawC` declaration replaced by StrikeSpriteDraw (include/hud/strikeout.h declaration, same address); src/hud/strikeout.cpp already references StrikeSpriteDraw (its harness stand-in at harness/hud/strikeout.drv.cpp stays valid).

Proposed config/symbols.csv rows (addresses not already present; check before applying, 0x5C380 exists as StrikeSpriteDraw)
0x00015F10,CRaceObj::LoadStep,func,member (this on stack; ret 4),low,p308_game,start-up load state machine (state at +0x2E1E8; returns true when done)
0x000165F0,CRaceObj::FrameStep,func,member (this on stack; ret 4),low,p308_game,per-frame step: mode switch 1..0xC then views flush
0x0005DFD0,MeasurePromptText,func,custom (scale=EAX; view on stack),low,p308_game,lays text out as a quad strip into g_2dCorners/g_2dUVs; returns vertex count
0x00021790,WaitDiscReady,func,custom (EBX),guess,p308_game,called first by LoadStep (state 1/0x18)
0x003FFA60,g_strikeColours,data,CVec4[2],guess,p308_game,colour pair of prompt type 5 (read by StrikeSpriteDraw)
0x0054FE0C,g_strikeSlide,data,float[2],guess,p308_game,StrikeSpriteDraw fade slide constants
0x004D6B2C,g_4D6B2C,data,int,guess,p308_game,copied to g_frameCountNext each frame
0x003EAD58,g_3EAD58,data,float,guess,p308_game,countdown (-1 = off), decremented by audio step * 24 per tick in FrameStep
0x00757 4B4 placeholder row intentionally omitted

(Ignore the last line: the 0x7547B4/0x7547A4 statics are MeasurePromptText's function-local kScale/kOffset arrays; rows would be 0x007547B4,MeasurePromptText::kScale,data,float[4],medium,p308_game,static init flag 0x75481C bit0 / 0x007547A4,MeasurePromptText::kOffset,data,float[4],medium,p308_game,static init flag bit1.)

Context pack errors / gaps
- 0x15F10: "regs[ebx(fwd 0x40820)]" is spurious (0x40820 is stdcall with the pointer pushed); the pack should not treat push/pop-saved EBX read as a parameter.
- 0x15F10/0x165F0 sizes include the following jump-table data (batch sizes 0x6E0/0x708 vs real code 0x68E/0x6D8).
- Callee 0x21790 is listed under src/app/discerror.cpp with a stand-in in game_006.drv.cpp named ResetInputMenus(CInput*); it is called here with EBX = the race object: the stand-in name/signature does not describe it.
- Callee 0x23800 C_vt_003AAE48::Update has no header (class lives in a .cpp), so a src caller can't name it.
- 0x340E0 Lerp: pack says "regs[eax] stack[a,b,t]" but our header COMDAT copy gets b in ECX; ctxpack could flag that the header form conflicts (harness cannot override it).
- Pack listed 0x5DD40 DrawFadeQuads as a "symbol not found" case already in build/progress.json (pre-existing; not touched).
