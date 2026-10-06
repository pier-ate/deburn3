p402_fron report

va | size | status | attempts | note
0x000A4900 | 0x2c0 (batch said 0x3ac) | NONMATCHING | ~8 | COnlineScreen3AC08C::Activate(int a, bool c), this+a+c on the stack (ret 0xC). Only store/push scheduling in the a==-1 arm differs (help.list.pos/text stores vs push of list/this; m_state/m_count/pos/last stores vs ListBuddies arg pushes). Prologue, sfx, cell loop (pointer walk, CMenuItem view of m_cells), prompt arms match.
0x000A4BC0 | 0xf0 (not in batch; ListBuddies callback pushed by Activate) | NONMATCHING | 2 | OnlineListEntryCb. Game has dead push ecx/pop ecx (aligned mode) and reloads m_filled for m_count after the m_last store.
0x000A4CB0 | 0x583 (batch 0x594) | not-attempted | 0 | Slot0 state machine (jump table, shared prompt tails); out of tool budget.
0x000E2D80 | 0x3b1 | NONMATCHING | 1 | C_vt_003AB588::Setup first transcription (393 diff lines): game list=ECX items=EDX tex in EBX, inlines CFeSprite::SetImage x2 and MoveBar(0.0f); ours calls SetImage out of line, items on stack.
0x000759F0 | 0x3b5 | not-attempted | 0 | screens_008 is listed in build/esc/claimed.txt (esc41 harness-only), skipped as instructed.

Progress: C_vt_003AC08C 1/3 (RefreshCounts still MATCH), C_vt_003AB588 1/5 (Init still MATCH); no regressions.

New matching rules / findings
- Activate's `this` is a STACK param (callers push obj, a, c; ret 0xC): declared signature was (int a, int b, bool c) -> corrected to (int a, bool c), this via CONV_STACK_THIS() in src.
- The compiler reuses the incoming `this` stack slot to spill: `lea eax,[ebp+0x145c]; mov [esp+0x14],eax` then `mov edx,[esp+0x14]` for Setup's items arg. Meaning: items = (CMenuItem*)m_cells (CMenuItem {text, enabled}), written as `CMenuItem *items = (CMenuItem*)m_cells` walked in the cell loop with a pointer walk (indexed form gives [edi+eax*8]).
- Setup(list, items) 2nd arg is the cell array: m_cells is the CMenuItem[100] of the list widget 0xC8C.
- SetHelp stand-in: float width must be stored first (`g_sinkF = width`) to stay in XMM0; (int)width use made it a stack push of the constant.
- 0x4688A0/0x46889C = CFeHelpText g_fe_46889C {text, list{pos,count}}.

Split corrections
- 0xA4900 size is 0x2c0, then the ListBuddies callback 0xA4BC0-0xA4CAB (0xec), then Slot0 0xA4CB0-0xA5233, RefreshCounts 0xA5250. The callback was missing from the batch list; I defined it in src/frontend/online/C_vt_003AC08C.cpp.

Merge items (headers)
- include/frontend/online/screens_C_vt_003AC08C.h: Activate signature changed to (int a, bool c) (no other users); added declaration `bool OnlineListEntryCb(int,const char*,int,int,bool,void*)`.
- (no other shared header edits.)
- New harness files: harness/frontend/online/C_vt_003AC08C.act.cpp, C_vt_003AC08C.strncpy.nogl.cpp, harness/frontend/widgets/C_vt_003AB588.setup.cpp; driver edits in C_vt_003AC08C.drv.cpp and C_vt_003AB588.drv.cpp.
- Setup in AB588 uses new externs declared locally in the .cpp (g_fe_571890, 5718E0, 57191C, 571970, 57190C); datadefs owner should place them.

Proposed config/symbols.csv rows
0x000A4900,COnlineScreen3AC08C::Activate,function,stack-this-stack2-ret0xC,medium,p402_fron,makes the screen current; room id -1 lists buddies else prompt/SelectRoom
0x000A4BC0,OnlineListEntryCb,function,cdecl,medium,p402_fron,CLobbyClient::ListBuddies callback; appends an entry to COnlineScreen3AC08C

Context pack gaps
- Pack listed 0xA4900 size 0x3ac / 0xA4CB0 0x594 (real 0x2c0 / 0x583) and did not list the callback 0xA4BC0 pushed as an immediate (not a function in the split).
- Pack did not say that Activate's declared params (a,b,c) were wrong (this is on the stack).
- Globals 0x4688A0/0x46889C (g_fe_46889C) showed as "no decl" though include has CFeHelpText g_fe_46889C in other TUs.
