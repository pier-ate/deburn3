p372_fron report (4 assigned: 1 MATCH, 3 NONMATCHING)

va        | size  | status       | attempts | note
0x000E68F0| 0x276 | NONMATCHING  | 1        | Func_E68F0: SetRowType(n,4,4) inlined + two signed-figure labels. Structure, stores, branches right. Float constants scheduled differently (same unsolved issue as SetRowType 0xE3F20: game hoists 30.0/0.5/1.0 into XMM4/XMM1/XMM3), IntToWStr stand-in dst goes to the stack in the aligned caller, FeRowSetLabel (0xE4340, itself NONMATCHING) takes spr on the stack.
0x00072CC0| 0x28F | MATCH        | 6        | C_vt_003AC0A4::Slot0 (results screen update). progress C_vt_003AC0A4 5/7 (was 4/6).
0x0008D790| 0x298 | NONMATCHING  | 1        | Func_8D790 (screen start; size includes the 5-entry jump table at 0x8DA14). Logic complete, harness compiles; optimizer folds away the 4-pointer player array that the game keeps as runtime loops, so frame/prologue differ.
0x000E99A0| 0x2AB | NONMATCHING  | 10       | C_vt_003AB500::Release (slot 1). Went 350 -> 98 differing lines; only the first sprite free ((layer+1)<<4 then +4 vs folded +0x14) and the order of the two loop-init spills remain. (Over the 8 budget: variants.py batches counted 3+2+3.)

New matching rules
- A pointer-walk inner loop written as `void **q = p; int j = 0; do { q++; if (*q) {...; *q = 0;} j++; } while (j < 5);` over an array of sprite slots reproduced the game's register/spill allocation for a nested free loop where `for (j) spr = p[j+1]` did not (0xE99A0: 350 -> 98 differing lines). Walk the outer item base as `void **p = (void **)((char *)this + 0x18); p += 9`.
- Stand-in with `this` in EDI under an aligned caller (0xB5770 Open): `int n = g_sink[12]; g_clob(); g_sink[14] = ((int *)this)[2] + n; g_clob(); g_sink[15] = ((int *)this)[3] + n;` (CInput::ReleasePlayers pattern); a local used 2x with `(int)this + k` sent `this` to the stack.
- Virtual slot with an `and esp,-8` frame and no direct callers (Slot0 0x72CC0): CONV_ALIGN_NEED() in the body + ALIGN_NEED() in the Func_CA700/Open stand-ins reproduces the realigned frame; call it from its own unaligned noinline helper (CallSlot0) with the qualified `s->C_vt_003AC0A4::Slot0()`.
- Argument load before a `this->field = 0` store: `int first = g_73B938; q->pos[0] = 0; w.Func_CA700(first, false);` gives the game's load/push/store/call order (store after the pushes); writing the store first moves it above the global load.
- `float > limit*0.5f` early-out: `if (!(t->value > t->limit * 0.5f)) return;` gives `movss xmm1,value; comiss xmm1,xmm0; jbe` (the `<=` form gives comiss with swapped operands and jae).
- Two Play() calls differing in one bool: PlayFeStartSound() from frontend/fescreen.h reproduces the push-1/push-ebx diamond (also reused in Slot0 case 2 with phase constants 0x40 and 3).
- Item-free loop of the row widget: freed sprites use `layer + 1/layer/ (type==0 && (j==2||j==4)) ? layer+3 : layer+2` with `int type = m_1c8[i]` (signed char widened) read at loop top.

Split corrections
- None. (0x8D790's batch size 0x298 includes the 5 jump-table dwords 0x8DA14-0x8DA28; code ends at 0x8DA0E; the pack's "0x281 / disassembly ends at 0x8da11" note is the code only.)

Merge items (shared headers; additions/changes)
- include/frontend/p17_fe.h:47 CHANGED return type: `bool __stdcall Func_8D790(C_vt_003ABF14 *screen);` (was void; the game returns mov al,1). Updated the stand-in harness/frontend/flow/flow_018.drv.cpp; progress flow_018 still 7/7.
- include/frontend/widgetmgr.h: added `void Func_EE710();  // 0xEE710 (this=EBX; realigns)` to C_vt_003AB510 (0xEE710 is not decompiled yet; src declares it only as a callee).
- include/frontend/C_vt_003AB500.h: unchanged (Release/Slot0 and Func_E68F0 already declared).
- src/frontend/screens/C_vt_003AC0A4.cpp: CRowQueue pad176[2] replaced by `unsigned char phase; bool started;` (same size, offsets +0x176/+0x177).
- harness edits: C_vt_003AB500.drv.cpp (removed empty C_vt_003AB500::Release stub, added CallRelease helper and g_fe_4D4960 + escape), C_vt_003AB500.stubs.cpp (removed Func_E68F0 stand-in, added CFeNode::FreeChildren stand-in + PIN_METHOD), C_vt_003AC0A4.drv.cpp (Slot0 real; stand-ins for FreeRows, Open, FlowsPaused, Play; globals g_playerFlows raw storage, g_fx, g_sfx, g_onlinePlayers...), C_vt_003ABF14.drv.cpp (SS_FADE/OPEN/REFRESH/ALLOC/R7B, includes flow_013.music.cpp for music stand-ins, Func_C9F50/Func_EE710/SetupFull stand-ins).

Proposed symbols.csv rows (only addresses not already present; check before applying)
0x00072CC0,C_vt_003AC0A4::Slot0,function,thiscall,high,p372_fron,results screen per-frame update (harness MATCH)
0x0008D790,Func_8D790,function,stdcall,medium,p372_fron,starts the splash screen; returns true (ret 4); NONMATCHING
0x000E99A0,C_vt_003AB500::Release,function,thiscall,medium,p372_fron,widget slot 1; frees the row item sprites and root; NONMATCHING
0x000E68F0,C_vt_003AB500::Func_E68F0,function,thiscall,medium,p372_fron,adds the two-figure row (SetRowType(n,4,4) inlined); this=ESI n=EDI; NONMATCHING
0x005A9A00,g_fx.timer,data,,medium,p372_fron,head of g_fx used as a timer {value,limit,state} by 0x72CC0
0x005707B0,g_fe_5707B0,data,,low,p372_fron,float added to g_fe_5707EC when screen phase != 0 (0x8D790)
0x005707EC,g_fe_5707EC,data,,low,p372_fron,float base of the title sprite pivot y (0x8D790)

Context pack gaps / errors
- 0xE99A0 is the slot-1 Release of C_vt_003AB500 but the pack listed it without a name and the driver held an empty `C_vt_003AB500::Release` stub that had to be removed (duplicate definition).
- tools/tryfn.py prints each function's diff block BEFORE its "0x... differs" header line (and for TUs with many NONMATCHING functions it dumps everything); I used build/agent_p372_fron/show.sh to cut the block. Worth fixing in tryfn (print only the requested function).
- Pack for 0x72CC0 did not mention that `0xB5770` is C_vt_003AB488::Open (declared by p371) nor that its stand-in did not exist in the TU driver; FreeRows (0xB69E0) also had no stand-in in this driver.
- Pack for 0x8D790 listed 0xEE710 as unnamed `?` with no decl; CFeFade::Reset / SetupFull / Open / Refresh stand-ins live in SS_* macros of harness/frontend/screens/screen_standins.h (not listed in the pack).
- Pack's 0x68F0 callee list shows FeRowSetLabel as CFeTitle... "SetRowSprite" (old name); the real symbol is FeRowSetLabel (free __fastcall), and 0xE4340 string `spr` is EBX in the game.
- 0x8D790 size note in the pack (0x281) excludes the jump table (real range 0x298).
