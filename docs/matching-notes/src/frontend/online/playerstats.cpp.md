# Matching notes: src/frontend/online/playerstats.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const wchar_t kNoOptionText[] = L"---";`
0x00394570 (p5x: a constant array in the game)

---- rankresults.cpp until q2x (tools/filemerge.py) ----

## 0x000ADFE0 OnlineListOpenOn

FUNCTION: 0x000adfe0 ?OnlineListOpenOn@@YG_NPAXPBD@Z
esc141: the help text read into a local before the pos store (84 -> 52). esc143: the tracker tail tests
the request status itself (`int status = 1; ... status = GetRequestStatus(); if (status == 1)`): one
shared epilogue after the state=3 block as the game; a bool `started` gave a second epilogue (52) or a
setcc (30).
Opens the menu of the lobby list screen `screen` ("Searching" panel, one menu item, help bar and
prompt buttons) for the lobby name `name`, then asks the lobby tracker to start; the prompt
changes once the request is accepted.

esc600: IntToWStr written in an inline candidate. The aligned Func_AE800 called it directly through
FORMAT_SIGNED, which took IntToWStr's dst out of EAX for the whole program (sublink string/wstring + this TU; the
game keeps EAX). Same rule as worldtime's RaceMsgDigits (esc598); harness scores unchanged.

## 0x000AE320 COnlineScreen3AC094::Slot0

esc682 (esc568 wrapper; tools/hubscan.py depth-2 culprit of WStrFormat 0x1B2FF0's EBX): the aligned Func_AE800
called FormatTextArgs 0x7CC90 directly.

## 0x000AE800 COnlineScreen3AC094::Func_AE800

FUNCTION: 0x000ae800 ?Func_AE800@COnlineScreen3AC094@@QAEXXZ
i4o 194 -> MATCH: a block of its own from the title mark to the icon (the name buffer then shares the slots of the CVec2
temporaries before and after it), the header stores in the original's order, the row records written in full, and
g_feTextures escaped in the harness (the game loads it only after the icon's stores).
w55c 274 -> 194 (and Func_AEE30 123 -> 57): the harness FormatMoney / IntToWStr stand-ins were opaque (g_ecClob),
so g_minusSign / g_thousandSep were reloaded per site; both are now call-free leaves (IntToWStr the real body via
common/inttowstr_leaf.h INTTOWSTR_REAL_BODY) and the game's SI/DI hoist appears. FORMAT_SIGNED negates before
the minus-sign store (the game's `neg ecx; mov [eax],si`). StatTotalText takes total/rest by value (the
game's late `mov [esp+..],0xAD` just before the call).
(this=EBX) Fills the six caption/value texts of the options screen, builds its six-row list layout
(the title row shows the selected car's name and icon) and opens the text box over it.

esc602: FormatDistanceText/FormatCountText (both reach IntToWStr) called through inline candidates. Together with
screens/driverdetails (their home) this object took IntToWStr 0x1B2EF0's dst out of EAX (keep-ddmin pair C_vt_003AC094 +
screens/driverdetails); with these wrappers the sublink gives IntToWStr eax ecx (= game). Same rule as StatDigits above.

## 0x000AEE30 COnlineScreen3AC094::Func_AEE30

FUNCTION: 0x000aee30
j1o 57 -> MATCH: the signed numbers through an inline function, not the macro, with GetCarId's real body in the harness
(57 -> 23: this = EAX, index = ECX); the text ids of cases 9 and 11 through the inline `x > -1 ? table[x] : unknown`
of case 7, whose own test folds away (the bank is then loaded first: 1); WStrNCpy's real body in the harness (0).
(Older, answered by that: i1o 57 unchanged: 14 parameter orders / static forms (57-108), the real GetCarId and WStrNCpy bodies, text locals, an unsigned switch. Older: structure and every case body match except register roles: with IntToWStr's real convention (value=ECX) we get this=ECX/index=EAX (game this=EAX/index=ECX) and the bank/table loads of cases 9, 11 are ordered bank-first; with a value=EDX stand-in the roles matched; tried: macro vs forceinline helper, unsigned value, bank local, inline_depth(0) for the out-of-line WStrCpy; esc351: every copy is the plain WStrCopy (0x1B2DF0; the game cross-jumps the caption copy into case 7's call and all "--" fallbacks into one `mov ecx,L"--"` block, which needs one callee symbol: mixing the header-inline WStrCpy COMDAT and WStrCopy kept them apart) 149 -> 123; left: the this/index role swap and case 6 (m_34) cross-jumped into case 13's sign tail (the game keeps case 6 separate: `mov dx,[minus]; neg ecx; mov [esi],dx` vs case 13 `mov ax,..; mov [esi],ax; neg ecx`); case 6 with neg-before-store is the same code (123))
Writes the text of option `index` into dst: with flag 0 its caption, otherwise its current value
(this = EAX, index = ECX under LTCG).

`text = kNoOptionText;`
esc391 BEHAVIOUR FIX: the game's fallback is "---" (0x394570, mov ecx at 0xAEF3D), was "--"

## 0x000AF090 COnlineScreen3AC094::Func_AF090

FUNCTION: 0x000af090 ?Func_AF090@COnlineScreen3AC094@@QAE_NXZ
i4o 42 -> MATCH: the cell pivots are CVec2 temporaries inside the row loop (VC stores the constant pair once in front of
the loop, which had looked like function-scope locals), the box vectors have a block of their own (all three sets
share the slots +0x18 / +0x20 / +0x28), and the (-1, -1) pair is built before m_1c is set and copied after it.
(this=ESI)
Builds the list layout (seven item records, the footer and the seven rows of two styled cells),
shows the scrolling text box (g_widgetMgr+0x49D0) over it and fills the rows.

## 0x000AF380 COnlineScreen3AC094::UpdateList

esc682: stubloop on WStrFormat 0x1B2FF0's EBX named UpdateList -> Func_AEE30. Wrapping that call fixed the
sublink but cost both functions (123 -> 138, 28 -> 38); wrapping Func_AEE30's FormatMoney / FormatBankText
calls (OptMoney / OptBankText) fixed it with both scores unchanged.
FUNCTION: 0x000af380 ?UpdateList@COnlineScreen3AC094@@
j1o 28 -> MATCH: the caption is an inlined helper (1); `index` is declared before `sp`, which decides base and index of
the `lea ecx,[eax+edi-3]` (0; ~45 forms of the sum itself did not move it). (Older, answered by that: the game's strength-reduced base pointer is the sprite array (+0xBE4, text at -0x384, other at -0x5D8) and its WStrCpy copy uses the dst-src offset form; ours bases on m_text and walks both; game also reloads `this` from [ebp+8] after the textbank load (ebx reused); tried: baseline, sprite local first, three pointer walks (sp/tp/op), sprite-only walk, sprite pointer per row (&m_sprites[i]), index as i+m_index-3; CONV_STACK_THIS on the baseline and sprite-walk forms (tie / 122); best score 74; esc348: 74 -> 28 with a `dst = m_text[i]` local read before the text test (the game loads it once before `je`; gives the dst-src offset WStrCpy loop) and `*sp` in the clear branch too (the sprite array becomes the strength-reduced base, +0xBE4); left: register roles only, the call to Func_AEE30 (game index=EAX from EBX, ours ECX) follows 0xAEE30's own this/index swap (see its note), so fix 0xAEE30's convention first)
Fills the seven rows around the selected caption: the text, and a colour that fades with the
distance from the middle row; rows outside the list are cleared.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
