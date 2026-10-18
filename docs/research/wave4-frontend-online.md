# Wave 4: frontend/online (W4C_frontend_online)

Group W4C_frontend_online: 25 TUs under `src/frontend/online/` (0x8DC60-0xB4650), worked by five workers (their sections follow).
Every harness MATCH is per-function evidence only, never "byte-identical". `python tools/progress.py frontend/online` at the end of the
wave: **73 matched / 113 attempted** (about 12 of the matches predate the wave: ABDEC, ABDFC, AC084, online_001). Run one TU with
`build/agent_w4s_frontend-online/h.sh <tu> [--show]`.

## Key finding: the dead `push ecx` slot and the `and esp,-8` frames are stack-alignment padding

This resolves "unexplained" item 5 of wave3-frontend-2. A callee that holds an 8/16-aligned local (0xCDDD0 `Func_CDDD0`, 0xCBE40
`SetPromptTexts` (`and esp,-16`), 0xCCC90 `Func_CCC90`) makes LTCG keep the stack aligned in its callers; the callers get a dead 4-byte slot
(`push ecx` / `pop ecx`) where parity needs fixing. Reproducing it in a harness (proven on 0x98B70, 0xB4520, 0xA7FA0, 0xA8E60, 0xA93B0,
0x92140, 0x9EA00, 0xA98E0):
1. the callee stand-ins declare a surviving aligned local (`CVec2 v(1.0f,2.0f); g_alignedPtr=&v;`); `#define ONL_ALIGNED_CALLEE` before
   `online_standins.h` does this for Func_CDDD0, SetPromptTexts, Func_CCC90 and COnlPinned::Touch;
2. the callee needs at least two distinct caller functions in the case, each with an aligned frame (`ONL_ALIGNED_FRAME();`);
3. `HarnessEntry` itself also needs an aligned local (`ONL_ALIGNED_FRAME();`) and must call the helpers non-tail.
Working driver: `harness/frontend/online/C_vt_003ABE34.drv.cpp`. Caveats: aligned mode moves `this` to the stack for functions HarnessEntry calls
directly (use a second exported entry); in ABE04 it makes the real WStrFormat stand-in tail-called and regresses 0x97FF0, so ABE04 stays out of
it; address-taken callbacks and virtual Slot0s did not respond; put the aligned local after the stand-in's first parameter use.

## Other matching rules
- A virtual call on a global's member is emitted virtually only when written through a pointer (`CLobbyClient *l = &g_netSession.m_lobby;
  l->GetRequestStatus()`); on the member expression it is devirtualised. Both forms occur in the game (0xA63D0 direct; 0x966F0 and 0x991F0 virtual).
- A status `switch` matches only with every case written out with its own `return` (`case PENDING: return;`); if-chains, `case 0: break` and
  shared tails change the `sub eax,ebx / dec / dec` chain (0x966F0, 0x991F0).
- Lobby slot 12 (0x1BAD70) takes a 0x28-byte request: slot, name (+4, unused), password (+8), a, b, c, then two callback/user pairs; the source
  store order matters (0x991F0).
- 0x97FF0 (`OnlineFormatPair`) = two `COnlineTextArg` locals (empty[30] + text) plus the real `WStrFormat` as stand-in (arg4 in EBX).
- Stand-in with `this` in EBX: two locals used three times each plus three distinct `this` fields (soundcore recipe), not a loop.
- A callee that emits `mov eax,1` while callers test AL returns `int`; `bool` gives `mov al,1`.
- Colour select `if (ok) dst = A; else dst = B;` matches; ternary or a local CVec4 does not (colour globals address-taken).
- A 64-bit id copied as a two-word struct matches only if its global is address-taken; a 16-bit global (`g_minusSign`) needs raw
  `/alternatename` storage in the driver.
- Cross-file `inline` with an out-of-line copy (0xA8B80): declare `inline` in the header, define in the .cpp, take its address in the driver.
- A byte parameter arriving in EBX is `unsigned char` (0xA28F0). 0x56E4C0 (height passed to `C_vt_003AB5D8::Init`) is a dynamic initialiser of
  the ABF94 TU (derivation unknown). Month table 0x392CF4 is `dword[13]` (entry 0 = 118).
- Tools: `tools/harness.py` `func_insns` no longer lets a conditional tail `jmp` out of the function extend the window; `tools/variants.py`
  temp files now carry the PID (parallel-safe).

## Slice: password, online_002, online_005, ABE04, ABE14, ABE34, ABE54, ABE84

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x99130 | 178 | MATCH | 3 | password ShowLobbyError (stand-ins ErrorTextId, FeFree, SetPromptTexts) |
| 0x991F0 | 800 | NONMATCHING | 12 | password Slot0: only the CUtf8Text temporary store order differs |
| 0x97FF0 | 89 | MATCH | 2 | ABE04 OnlineFormatPair |
| 0x97E30 | 163 | NONMATCHING | 8 | PollDone: register allocation only (9 lines) |
| 0x97EE0 | 262 | NONMATCHING | 5 | PollPrompt: alignment slot, this in ESI |
| 0x97AF0 | 65 | NONMATCHING | 3 | Slot0: and esp,-8 frame |
| 0x98B90 | 47 | MATCH | 1 | ABE54 PollConfirm |
| 0x98B70 | 27 | MATCH | 8 | ABE54 ClearResult (alignment recipe) |
| 0xB2FB0 | 100 | MATCH | 1 | ABE34 OnlineMessageGroup |
| 0xB4520 | 105 | MATCH | 6 | ABE34 OnlineShowBackPrompt (alignment recipe) |
| 0xB2FA0 | 15 | not a function | 0 | tail of 0xB2E50 |

Not started (all under 0x600 bytes): online_002 0x98E80; online_005 0xADFE0; ABE04 0x977D0, 0x97B40; ABE14 all 12 (0xAF7B0-0xB03B0); ABE34 0xB3020,
0xB31D0, 0xB3340, 0xB3460, 0xB34F0, 0xB36E0, 0xB3840, 0xB3A80, 0xB3C40, 0xB3E70, 0xB4100, 0xB4350, 0xB44D0, 0xB4590; ABE54 0x98050, 0x98370, 0x983E0,
0x984A0, 0x98680, 0x988D0, 0x989F0, 0x98BC0, 0x98D20; ABE84 0xB2520, 0xB2820, 0xB2860, 0xB2B90, 0xB2E50. 0x977D0 (ABE04 Activate) was fully analysed:
(persona=EAX, mode on the stack) ret 8, layout in screens_C_vt_003ABE04.h; its text-box block (g_fe_571DA0 params, g_feTexDict.Alloc, 0x1C2790,
CFeSpriteSetup::SetupPanelEx) recurs in several Activates.

## Slice: xblserver, AC094, ABF94, ABF9C (summary; the worker could not write its file)
MATCH: 0x966F0, 0x92160, 0x964F0 (evidence only: callee 0x96520 PollAuth is a this=EBX stand-in in the driver; our PollAuth sits under #if 0 in
xblserver.cpp and gives this=EDI). NONMATCHING: 0x96520, 0x95430, 0x92E70, 0x93890, 0x93AF0, 0x95EE0, callbacks 0x94E90, 0x94F10, 0x95010, 0x95090,
0x95110, 0x95E60, 0x94DF0, 0x94F90, and 0xB2350. Not started: xblserver 0x96120, 0x962C0, 0x95F10; ABF94 0x931B0, 0x932B0, 0x93500 (first bytes look like
data), 0x938C0, 0x93B60, 0x93F40, 0x942B0, 0x944B0, 0x94690, 0x94860, 0x94A30, 0x94C00, 0x95190, 0x92B30, 0x92EA0, 0x921A0; ABF9C 0xB0460, 0xB06F0, 0xB08A0,
0xB0A30, 0xB0AC0, 0xB0D20, 0xB0E50, 0xB1080, 0xB1190, 0xB12D0, 0xB15A0, 0xB23F0; AC094 0xAEE30, 0xAF090, 0xAF380. Tail-jump chains (0x931B0 to 0x932B0,
0xB0A30, 0xB15A0 to 0xB06F0, 0xAF380 to 0xAEE30) cannot match alone. The 0x95430 convention (this EAX copied to ESI, 0x105 kept in ESI) is unreproduced.

## Slice: ABFAC, AC08C, ABE74, ABE7C, AC0C0, eatos (summary; the worker could not write its file)
30 matched / 33 attempted. ABFAC 0x92140; AC08C 0xA5250; ABE74 0xA9560, 0xA98E0, 0xA99F0, 0xA9A50, 0xAA1F0, 0xAA240, 0xAB130, 0xAB240, 0xAB2A0; ABE7C 0x9C790,
0x9CB10, 0x9E590, 0x9E600, 0x9E740, 0x9E7D0, 0x9EA00; AC0C0 0xA57A0, 0xA5D80, 0xA5E30, 0xA5E70, 0xA60C0; eatos 0x90A80, 0x90AD0, 0x90B80, 0x90F20, 0x90F00,
0x90EB0, 0x8EF30. NONMATCHING: eatos 0x8DC60 (flag load hoisted), 0x8EF10 and 0x8EEC0 (aligned-mode conflict with IsFormValid). Not started: ABFAC 0x91F10,
0x919F0; AC08C 0xA4900, 0xA4CB0; ABE74 0xA9A90, 0xAA2F0, 0xA9590, 0xA9D10, 0xAAD00; ABE7C 0x9D490, 0x9E880, 0x9C910, 0x9C360, 0x9E160, 0x9DDD0; AC0C0 0xA5800
(unexplained and esp frame), 0xA5890, 0xA59A0, 0xA5AA0, 0xA5EE0, 0xA6030, 0xA52F0, 0xA5500; eatos 0x8E800, 0x8E8D0, 0x8F080, 0x90550, 0x90BC0, 0x90C50.

## Deferred (0x600 bytes or more)
ECC 0x9B530; AC0F0 0xACB90; ABF94 0x923F0, 0x95510; ABF9C 0xB1660, 0xB1A70, 0xB1EA0; AC094 0xAE320, 0xAE800; ABF34 0x9EE60, 0xA1C90, 0xA3460; ABE74 0xAA4D0;
ABE7C 0x9D580, 0x9CB60; eatos 0x8DCA0, 0x8E0C0, 0x8F580. Under the limit but not started: ABFA4 0xA6820 (1488), ABE04 0x977D0, ABE54 0x98050, ABE84 0xB2520/0xB2860.

## Split corrections
- 0xB2FA0 is the tail of 0xB2E50 (ABE84, runs to 0xB2FAF); ABE34 really starts at 0xB2FB0.
- 0x99360 is not a function start. 0xA7A40 is inside 0xA7A00; 0xADE60 is inside 0xADD60.
- 0x91EE0 is the cold tail of ABFAC Slot0 (0x919F0, ends 0x91EFA); 0xAABD0-0xAABF9 is the cold tail of ABE74 Slot0 (0xAA4D0).
- 0x9C330-0x9C352 is the last epilogue of ABECC; ABE7C starts at 0x9C360. 0x8F0D0 is inside 0x8F080; 0x8F060-0x8F07F is the epilogue of the previous function.

## Merge items (additive; names are placeholders)
- screenmgr.h owner: replace the opaque classes (C_vt_003ABE04, E34, E44, E54, E74, E7C, E8C, ECC, F34, F84, F94, F9C, FA4, FAC, AC08C, AC0C0, AC0F0,
  AC094, ABF3C, AC02C, ABDF4) by typedefs to the COnlineScreen* classes in include/frontend/online/screens_*.h.
- include/cg1/lobbyclient.h: CLobbyClient::Join(const SLobbyRequest*) (0x1BAD70, this=ECX, ret 4; lobby vtable slot 12 called directly), Func_1B9480,
  ListGames (0x1BB370), GetConfigUrl, GetPlayerPing, GetGameInfo, ProtoHttpCreate, ProtoHttpGet.
- include/net/netsession_min.h: FindFreeSlot (0x1B7E40), IsOnlineFlag5 (byte +5), ErrorTextId (0xFE7D0), Func_1B7AB0, Func_FC5D0, Func_1B7A40, FindPlayerSlot.
- Widget headers: CB3OnScreenKeyboardComponent::Func_CDDD0, CB3HelpBarComponent::SetText, CB3VOptionsSelectComponent::SetItemEnabled, CB3TableComponent::Func_ED140/Func_ECA20/Func_ED6C0,
  C_vt_003AB498::Setup, CB3ChatDisplayComponent::Func_C1ED0, CB3VSelectComponent::Func_F1DB0, CB3ScrollVSelectComponent::Func_E3980, CB3BuddyDisplayComponent::Func_BAB00/Func_BC3E0.
- Private widget fields read through workarounds (PromptState(), FePromptState(), g_fe_554954): add accessors to C_vt_003AB5A0 (+0x94) and C_vt_003AB590 (+0x14).
- Placeholder globals needing owners: g_fe_554968/55496A/554990/554994 and 55490A/554948/55494A (fields of the widgets at 0x554900/0x554940/0x554960), g_fe_463B70/74,
  g_fe_4A1D4C, g_fe_5A3759, g_fe_463B00, g_fe_463C65, g_fe_4D4B34, g_fe_57BC38/3C, g_fe_5A3749, g_xnetLink, g_fe_555994/55599C/5559A4, g_feListPivot, g_feListAnchor.
- harness/frontend/online/online_standins.h and online_globals.h are shared; stand-ins are behind ONL_* macros.

## Proposed config/symbols.csv rows (this slice; the other slices rows are in their reports below or in the worker summaries)
```
0x00099130,COnlineScreen3ABE8C::ShowLobbyError,func,"this=eax code=stack ret 4",matched,src/frontend/online/password.cpp,
0x000991F0,COnlineScreen3ABE8C::Slot0,func,"this=ecx",likely,src/frontend/online/password.cpp,NONMATCHING CUtf8Text temp order
0x00097AF0,COnlineScreen3ABE04::Slot0,func,"this=ecx",likely,src/frontend/online/C_vt_003ABE04.cpp,NONMATCHING and esp frame
0x00097E30,COnlineScreen3ABE04::PollDone,func,"this=stack ret 4",likely,src/frontend/online/C_vt_003ABE04.cpp,NONMATCHING regalloc
0x00097EE0,COnlineScreen3ABE04::PollPrompt,func,"this=esi",likely,src/frontend/online/C_vt_003ABE04.cpp,NONMATCHING
0x00097FF0,OnlineFormatPair,func,"a=eax dst fmt b=stack",matched,src/frontend/online/C_vt_003ABE04.cpp,
0x00098B70,COnlineScreen3ABE54::ClearResult,func,"this=eax",matched,src/frontend/online/C_vt_003ABE54.cpp,
0x00098B90,COnlineScreen3ABE54::PollConfirm,func,"this=stack ret 4",matched,src/frontend/online/C_vt_003ABE54.cpp,
0x000B2FB0,OnlineMessageGroup,func,"kind=eax",matched,src/frontend/online/C_vt_003ABE34.cpp,
0x000B4520,OnlineShowBackPrompt,func,"no args",matched,src/frontend/online/C_vt_003ABE34.cpp,
0x001BAD70,CLobbyClient::Join,func,"this=ecx request=stack ret 4",likely,,lobby vtable slot 12 called directly
0x001B7E40,CNetSession::FindFreeSlot,func,"this=ecx",likely,,
0x001C2790,CFeSpriteDef::SetupTextBox,func,"this=esi xmm6 7 stack ret 0x1C",likely,,2D library text box
0x00571DA0,g_feTextBoxParams,data,,likely,,
```

## Worker report report_ecc-f84-c0b8-c0f0-o4.md

## Slice: C_vt_003ABECC, C_vt_003ABF84, C_vt_003AC0B8, C_vt_003AC0F0, online_004

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x099510 | 209 | MATCH | 5 | ECC BuildOptionList; `int mode = m_mode;` declared inside the loop after `id`, goto-style loop |
| 0x096B00 | 46 | MATCH | 1 | ABF84 Slot2 |
| 0x096B30 | 46 | MATCH | 1 | ABF84 Slot3 |
| 0x096B60 | 51 | NONMATCHING | 6 | shared `return 1` block placed after the compare (game: before, jumped back to) |
| 0x0A8B80 | 20 | MATCH | 1 | CloseMenuWidget out-of-line copy of an `inline` fn (needs harness fix, below) |
| 0x0A8D70 | 91 | MATCH | 1 | CloseEntryWidgets |
| 0x0A8DD0 | 98 | MATCH | 1 | row callback |
| 0x0A8E40 | 26 | MATCH | 1 | name callback |
| 0x0A7F50 | 73 | MATCH | 1 | RestoreState |
| 0x0A7FA0 | 65 | MATCH | 3 | LeaveState (needs aligned-frame harness) |
| 0x0A8E60 | 60 | MATCH | 5 | PollLeavePrompt (aligned-frame harness) |
| 0x0A93B0 | 101 | MATCH | 4 | PollPrompt6 (aligned-frame harness) |
| 0x0A7FF0 | 244 | NONMATCHING | 8 | ResetMenu: items[2]/[3] stores via ESI+0x10 vs EDI+0x40 |
| 0x0A8EA0 | 216 | NONMATCHING | 6 | PollLobbyRequest: block order/constant hoisting; virtual call needs pointer local |
| 0x0A9420, 0x0A94C0 | 145 | NONMATCHING | 3 | prompt callbacks: dead push ecx; call-per-branch shape |
| 0x0A7130 | 176 | NONMATCHING | 4 | Slot0 dispatcher: aligned frame/push ecx, tail jmps |
| 0x0A71E0 | 560 | NONMATCHING | 2 | UpdateMenu: register/constant allocation |
| 0x0AA... AC0F0: 0xABD70 | 160 | MATCH | 2 | CloseWidgets |
| 0x0ADF90 | 66 | MATCH | 2 | AddItem (m_numItems is unsigned char) |
| 0x0ABB20, 0x0AC720 | 101, 51 | NONMATCHING | 3 | dead push ecx, aligned mode not reproduced |
| 0x0ADF10, 0x0AC920 | 126 | NONMATCHING | 1 | callbacks as 0xA9420 (ADF10 is byte-identical to A9420) |

Counts: 13 MATCH of 21 attempted (assigned 69).

Not started (not-attempted): ECC 0x995F0 0x99B90 0x99E20 0x9A0D0 0x9A3A0 0x9A580 0x9A8D0 0x9AC40 0x9ADB0 0x9AFE0 0x9BBA0 0x9BF20 (0x9B530 deferred, 1636 bytes); ABF84 0x96BA0 0x96FE0 0x97520; AC0B8 all (0xAB320, 0xAB520, 0xAB620, 0xAB750); AC0F0 0xAB850 0xAB9C0 0xABB90 0xABD70-done, 0xABE10 0xAC170 0xAC440 0xAC760 0xAC9A0 0xADD60 (0xACB90 deferred, 4549 bytes); online_004 0xA6EE0 0xA7410 0xA76D0 0xA7A00 0xA80F0 0xA8330 0xA84A0 0xA86D0 0xA8BA0 0xA8F80 0xA9120. Reason: time; most depend on big inlined widget code (0xA8330 inlines the text box open), RNG/track-list inlines (0x9AC40/0x9ADB0, cf. NONMATCHING PickRandomUnlocked), or Slot-state logic needing many stand-ins.

### New rules
- Harness tool bug fixed (tools/harness.py func_insns): a conditional tail `jmp` out of the function extended the compared window to 4096 bytes, so 0xA8B80 and 0xA8D70 could not match. Jumps whose target is at/after the next function start no longer extend `reach`.
- Dead `push ecx`/`pop ecx` + `call` instead of tail-jmp = aligned-stack mode: needs ONL_ALIGNED_CALLEE, `ONL_ALIGNED_FRAME()` in HarnessEntry and in >=2 caller helpers, and every stand-in callee of the target holding an aligned local (add it to Func_A80F0 etc.). Worked for 0xA7FA0, 0xA8E60, 0xA93B0; not for address-taken callbacks (no callers) or Slot0.
- A call through `CLobbyClient *lobby = &g_netSession.m_lobby;` is virtual (`mov eax,[obj]; call [eax+0xC]`); through the member expression it is direct.
- Inline functions with out-of-line copies (0xA8B80): declare `inline` in the header, define in the .cpp under the FUNCTION annotation, take its address in the driver.
- Menu pad queries inline as `g_game.input.pads[padOfPlayer[0]].menu.rep[k].pressed` (0x4AE74C = rep[2] up, 0x758 down, 0x764 accept, 0x77C back, 0x7AC rep[10]).
- Ghidra splits: 0xA7A00 and 0xA7A40 are one function (0xA7A00-0xA7D33); 0xADE60 is inside 0xADD60 (not a start); 0xA8B80 is the 20-byte tail-jump copy.

### Split corrections
0xA7A40 not a start (part of 0xA7A00); 0xADE60 not a start (inside 0xADD60, which ends at 0xADED2).

### Merge items
- screenmgr.h: C_vt_003ABDF4 -> COnlineScreen3ABDF4 (screens_online_004.h), C_vt_003ABE8C -> COnlineScreen3ABE8C, C_vt_003ABECC/ABF84/AC0F0 likewise (screens_<tu>.h in include/frontend/online/).
- widgetmgr.h: added CB3TableComponent::Func_ECA20 (0xECA20, this+4 pointers, ret 0x14) and Func_ED6C0 (0xED6C0, this on stack); needs a field accessor for C_vt_003AB5A0 +0x94 (PromptState(), screens_C_vt_003AC0F0.h) and C_vt_003AB590 +0x14 (g_fe_554954).
- tools/harness.py: tail-jmp reach fix (above).
- netsession_min.h: CNetSession::ErrorTextId (earlier, 0xFE7D0).

### Proposed symbols.csv rows
0x000A7130,COnlineScreen3ABDF4::Slot0,func,"this=ecx",likely,src/frontend/online/online_004.cpp,NONMATCHING
0x000A7FF0,COnlineScreen3ABDF4::ResetMenu,func,"this=edi",likely,src/frontend/online/online_004.cpp,NONMATCHING
0x000A8B80,CloseMenuWidget,func,"",matched,src/frontend/online/online_004.cpp,inline copy
0x000A8D70,CloseEntryWidgets,func,"",matched,src/frontend/online/online_004.cpp,
0x000A8DD0,OnlineMenuRowCallback,func,"cdecl 9 args",matched,src/frontend/online/online_004.cpp,
0x000A8E40,OnlineMenuNameCallback,func,"cdecl 9 args",matched,src/frontend/online/online_004.cpp,
0x00099510,COnlineScreen3ABECC::BuildOptionList,func,"this=eax",matched,src/frontend/online/C_vt_003ABECC.cpp,
0x00096B60,CompareOnlineRows,func,"cdecl",likely,src/frontend/online/C_vt_003ABF84.cpp,NONMATCHING
0x000ADF90,COnlineScreen3AC0F0::AddItem,func,"this=eax textId=esi ret 8",matched,src/frontend/online/C_vt_003AC0F0.cpp,
0x000ABD70,COnlineScreen3AC0F0::CloseWidgets,func,"this=eax",matched,src/frontend/online/C_vt_003AC0F0.cpp,

## Worker report report_abfa4_abf34.md

## Slice: C_vt_003ABFA4.cpp, C_vt_003ABF34.cpp (fork of W4C_frontend_online)

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0xA6DF0 | 86 | MATCH | 2 | ABFA4 Slot1 (FreeWebText inlined + wide buffer) |
| 0xA6E50 | 133 | MATCH | 4 | StartTextDownload; lobby web fields are CLobbyClient m_web* (0x57C1B8..) |
| 0xA66A0 | 382 | NONMATCHING | 5 | Activate: game has dead `and esp,-8` frame (`this` at [ebp+8]); retry with ONL_ALIGNED_FRAME recipe not done |
| 0xA6820 | 1488 | not-attempted | 0 | ABFA4 Slot0 (also `and esp,-8`) |
| 0x9EE60 | 2344 | deferred (>=0x600) | 0 | ABF34 Slot0 |
| 0xA1C90 | 2474 | deferred | 0 | |
| 0xA3460 | 1597 | deferred | 0 | |
| 0xA1AB0 | 13 | MATCH | 1 | Slot1: clears lobby m_buddyCb |
| 0xA48D0 | 35 | MATCH | 1 | FindEntry |
| 0xA4880 | 66 | MATCH | 1 | AddEntry |
| 0xA29C0 | 91 | MATCH | 4 | SetRowCallbacks; write `m_rows[row].x` separately (no row pointer) |
| 0xA41B0 | 101 | MATCH | 1 | OnlineConfirmPressed |
| 0x9FA30 | 36 | MATCH | 1 | cdecl lobby callback |
| 0x9F790 | 58 | MATCH | 3 | callback; `tag` param volatile (reloaded), text in EDX |
| 0xA2FC0 | 61 | MATCH | 1 | ClosePopup |
| 0xA1220 | 46 | MATCH | 4 | ConfirmPrompt, needs aligned-callee recipe (ShowRows stand-in) |
| 0x9F9C0 | 101 | MATCH | 4 | PollPrompt, same recipe; Func_A01F0 stand-in this=EAX |
| 0xA4800 | 118 | MATCH | 1 | OnlineAveragePing |
| 0xA28F0 | 206 | MATCH | 3 | SetRowStyle: `flags` must be `unsigned char` to arrive in EBX |
| 0xA3AA0 | 140 | MATCH | 5 | OnlineLoadGameInfo; CgsID built via union of two dwords, split-store order matters |
| 0xA19B0 | 246 | MATCH | 2 | OnlineCheckLobbyReady; call lobby via a pointer (virtual call), not `g_netSession.m_lobby.X()` (devirtualised) |
| 0xA3420 | 62 | NONMATCHING | 10 | ScrollBack: register allocation only (this ECX vs EDX) |
| 0xA2A20 | 181 | NONMATCHING | 8 | SetRowIcon: only the icon-slot block (7 lines) |
| 0xA3000 | 197 | NONMATCHING | 4 | ShowDetail: bool args load `xor eax,eax; mov al,x`, push ecx slot; aligned-callee recipe not resolved |
| 0xA3B30 | 266 | NONMATCHING | 6 | VehicleClass: game reloads id low word from its slot, we cache in ESI |
| 0xA4790 | 108 | not-attempted | 0 | text-size helper (SetImage 0x1C19A0 call, `and esp,-16`) |
| 0xA1450,A1560,A16E0,A1870,A1250,A2640,A2760,A2AE0,A2C20,A2DC0,A3C40,A3D80,A4220,A30D0,9ED10,9FA60,9FC20,9FE30,A01F0,A05B0,A07F0,A0BF0,A0EA0,A1AC0 | | not-attempted | 0 | remaining; A1450 shares the OnlineIsController inline with A19B0 |

Totals: ABFA4 2 matched / 3 attempted / 4 assigned; ABF34 14 matched / 18 attempted / 48 assigned.

### New rules
- Dead `push ecx`/`pop ecx` and non-tail final call = alignment padding because a callee holds an aligned CVec2 local (ShowRows 0x9FC20 and 0xA01F0 here). Recipe: stand-ins with an aligned local, plus >=2 aligned-frame helper callers in the driver that call the callee directly. Do NOT define ONL_ALIGNED_CALLEE for a TU where it makes unaligned targets (OnlineCheckLobbyReady, ClosePopup) regress; give only the real aligned callees the local.
- `g_netSession.m_lobby.GetRequestStatus()` on the object is devirtualised; the game calls through a pointer (`CLobbyClient *lobby = &...; lobby->X()`): `call [edx+0xC]`.
- A `byte` parameter arriving in EBX (SetRowStyle) is `unsigned char`, not `unsigned`.
- Row records addressed as `this + row*0x48` with fields at fixed displacements: write `m_rows[row].f = ...` per field (no row pointer) to keep the displacement unfused.
- `bool` members load as `xor eax,eax; mov al,[x]` when passed as int; movzx for unsigned char.
- Lobby web download fields are CLobbyClient::m_web* (+0x4BC..+0x4CC), not a separate object.

### Split corrections
None found.

### Merge items
- include/cg1/lobbyclient.h (added): GetConfigUrl 0x1BA710, GetPlayerPing 0x1BB530, GetGameInfo 0x1BC710, ProtoHttpCreate 0x219020, ProtoHttpGet 0x219570.
- include/net/netsession_min.h (added): FindPlayerSlot 0x1B8650, ErrorTextId 0xFE7D0, CNetPlayer::Name4B8().
- include/frontend/C_vt_003AB498.h: Setup 0xD0150; C_vt_003AB540.h: Func_C1ED0; C_vt_003AB5A8.h: Func_CED80; widgetmgr.h: CB3VSelectComponent::Func_F1DB0.
- include/frontend/online/screens_C_vt_003ABFA4.h, screens_C_vt_003ABF34.h (new). Screens' class names: COnlineScreen3ABFA4 / 3ABF34; screenmgr.h opaque classes should become typedefs.
- Panel state byte (g_widgetMgr+0xF04) is read via FePromptState() in screens_C_vt_003ABF34.h; belongs in C_vt_003AB5A0.
- Placeholders needing owners: g_fe_4A1D4C (0x4A1D4C), g_fe_5A3759 (0x5A3759), g_fe_463B00, g_fe_463C65, g_fe_4D4B34.
- ABFA4 TU-local statics (0x4057B0 box pos/size/pivot; 0x56EE18 scroll anchor; 0x56EE24 = 368.0; 0x56EE44 = box height).

### Proposed symbols.csv rows
0x000A6DF0,COnlineScreen3ABFA4::Slot1,func,thiscall,matched,src/frontend/online/C_vt_003ABFA4.cpp,
0x000A6E50,StartTextDownload,func,"no args",matched,src/frontend/online/C_vt_003ABFA4.cpp,
0x000A66A0,COnlineScreen3ABFA4::Activate,func,"this=stack ret 4",likely,src/frontend/online/C_vt_003ABFA4.cpp,NONMATCHING and esp frame
0x000A1AB0,CB3OnlineLobbyPage::Slot1,func,thiscall,matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A48D0,CB3OnlineLobbyPage::FindEntry,func,"this=edx id=esi",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A4880,CB3OnlineLobbyPage::AddEntry,func,"this=eax text=esi ret 8",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A29C0,CB3OnlineLobbyPage::SetRowCallbacks,func,"row=eax this=ecx",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A28F0,CB3OnlineLobbyPage::SetRowStyle,func,"row=eax this=ecx flags=bl",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A2A20,CB3OnlineLobbyPage::SetRowIcon,func,"row=eax this=edx ret 0xC",likely,src/frontend/online/C_vt_003ABF34.cpp,NONMATCHING
0x000A3420,CB3OnlineLobbyPage::ScrollBack,func,"this=ecx",likely,src/frontend/online/C_vt_003ABF34.cpp,NONMATCHING
0x000A2FC0,CB3OnlineLobbyPage::ClosePopup,func,"this=eax",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A3000,CB3OnlineLobbyPage::ShowDetail,func,"this=eax",likely,src/frontend/online/C_vt_003ABF34.cpp,NONMATCHING
0x000A1220,CB3OnlineLobbyPage::ConfirmPrompt,func,"this=esi",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x0009F9C0,CB3OnlineLobbyPage::PollPrompt,func,"this=stack ret 4",matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A3B30,CB3OnlineLobbyPage::GetCarClass,func,"id=stack ret 8",likely,src/frontend/online/C_vt_003ABF34.cpp,NONMATCHING
0x0009F790,OnPlayerName,func,cdecl,matched,src/frontend/online/C_vt_003ABF34.cpp,lobby callback
0x0009FA30,OnPlayerListEvent,func,cdecl,matched,src/frontend/online/C_vt_003ABF34.cpp,lobby callback
0x000A4800,OnlineAveragePing,func,cdecl,matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A41B0,OnlineConfirmPressed,func,cdecl,matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A3AA0,OnlineLoadGameInfo,func,cdecl,matched,src/frontend/online/C_vt_003ABF34.cpp,
0x000A19B0,OnlineCheckLobbyReady,func,cdecl,matched,src/frontend/online/C_vt_003ABF34.cpp,
0x001B8650,CNetSession::FindPlayerSlot,func,"this=ecx id=edi",likely,,
0x001BB530,CLobbyClient::GetPlayerPing,func,"this=edi ret 8",likely,,
0x001BC710,CLobbyClient::GetGameInfo,func,"this=ecx ret 4",likely,,
0x001BA710,CLobbyClient::GetConfigUrl,func,"this=esi ret 8",likely,,
