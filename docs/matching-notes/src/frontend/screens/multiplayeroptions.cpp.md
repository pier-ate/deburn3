# Matching notes: src/frontend/screens/multiplayeroptions.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The page's choice tables (q10x: one array of ten in core/gamedata.cpp until now).

## 0x00085700 C_vt_003AC0E0::Activate

FUNCTION: 0x00085700 ?Activate@C_vt_003AC0E0@@
esc160: the entry pushes need an aligned entry (SS_R7B NEED stand-ins + a provider caller in the driver, as
the game's 0x6B380 pads for it); then the indexed loop gives the game's edi/ebp/esi order.
Activation (this in EBX; called from the flow state at 0x6B590): formats the three numbers,
counts the connected pads and opens the title and widgets.

## 0x00085880 C_vt_003AC0E0::Func_85880

FUNCTION: 0x00085880 ?Func_85880@C_vt_003AC0E0@@QAEXH@Z
(esc581: MATCH from permuter --gen mix, reduced to one change: body[1].m_10 stored through a named `row1`
pointer local. History: esc122 tried: the three body[1] stores in each arm (15), a `first` body pointer (74), a widget pointer local (28), `body - 1` (99), EF170 stand-in reading body[1].m_04 (46/80: moves its header to ECX); only the call set-up of Func_EF170: the game stores body[1].m_0e/m_10 before `push ecx; mov eax,ebp; mov esi,widget` and m_04 after; ours sets up all three args first, then the three stores. esc117 fixed the entry (this=EAX copied to EDI, header EBP, a on the stack, ret 4; was this on the stack, 96 -> 15): SetItemEnabled is (item, on), and a is an int; tried for the tail: m_04 stored first (16), g_k398CC0 for the 240.0f literal (15), ALIGN_NEED in the EF170 stand-in (15); suspect: the scheduler's view of the EF170 call sequence (stand-in effects); best score 15)
Lays out the five rows of the screen, hands them to the options widget and sets each row's value.

matching (esc581): the m_10 store through its own pointer to the row keeps the m_0e/m_10 stores ahead
of the Func_EF170 argument set-up, as in the game (through `body`: 15).

## 0x00085AC0 C_vt_003AC0E0::Func_85AC0

FUNCTION: 0x00085AC0 ?Func_85AC0@C_vt_003AC0E0@@QAEXXZ
(esc117: matched once 0x85880's entry was fixed: SetItemEnabled(item, on) + int a.)
Idle input of the row list: tracks the pad count, accept/back leave the screen, up/down move the
highlighted row, left/right change its value.

`v->m_0c = (char)kValues[v->m_cursor[2]];`
q3x: 0x85B95 reads 0x391CB4; `g_fe_391C8C[.. + 10]` is behind that table

## 0x00085DB0 C_vt_003AC0E0::Func_85DB0

FUNCTION: 0x00085db0 ?Func_85DB0@C_vt_003AC0E0@@QAEXXZ
(esc117: matched once 0x85880's entry was fixed; the movzx push of count comes from Func_85880(int a).)
Left/right on the selected row changes its value (wrapping); on the first row it rebuilds the layout.
