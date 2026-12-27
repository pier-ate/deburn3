# Matching notes: src/frontend/widgets/buddyreadmail.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000BC4F0 C_vt_003AB508::Func_BC4F0

FUNCTION: 0x000bc4f0 ?Func_BC4F0@C_vt_003AB508@@QAE_NPBD00@Z (h5w MATCH 96 -> 0: each empty-string check is an if / else with the conversion called in both arms (39), the text scale is CVec2(2, 2) / size (31), and the panel's pivot member is written and passed as Raw<CVec2>(0x20), without a pointer local (0). History: w52i: returns bool true as the game (`mov al,1` at 0xBC9AC before the epilogue; the caller 0xAF946 ignores it), return type in the decorated name (`X` -> `_N`); f13d 245 -> 100: g_font escaped in the driver (the game reloads it per call; ours kept it in EBX and spilled &m_20), pivot declared before anchor, the panel's size before its anchor with m_items[4] re-read, text box params in BuildText's order. NOT kept (duplicated call, ruled out while NONMATCHING): each empty-string check as `if (*a) Utf8ToUnicodeChecked(a, ..); else Utf8ToUnicodeChecked("Unknown", ..);` scores 43: the game sets the other arguments up before the jne (`cmp byte [edx],0; mov eax,[edi+0xc]; push 0x10; jne; mov edx,"Unknown"`), the kept ternary (same code as a `name` local) picks the string first and also moves the SetTextScale stores before it (100). Left: (0) those three sites, (1) the game returns true (`mov al,1`): the header says void (merge item), (2) `xorps xmm7` at entry (ours 4 rows later), (3) the m_20 zero stores go through EBX after the `lea` (ours [edi+0x20] before it; AssignRef and a named zero CVec2 are the same code), (4) the first SetTextScale stores textScale.x after the second divide. Earlier: p0/p1/p2 string locals vs field re-reads, sprite locals vs m_items re-reads)
Online message box (this=EDI, three message strings on the stack, ret 0xC): a panel with two title
captions, two names (UTF-8 converted into the widget's text heap) and the message text box.

## 0x000BC9C0 C_vt_003AB508::Release

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
