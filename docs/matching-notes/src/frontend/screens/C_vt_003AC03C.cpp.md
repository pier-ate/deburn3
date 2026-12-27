# Matching notes: src/frontend/screens/C_vt_003AC03C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00081140 C_vt_003AC03C::Slot0

FUNCTION: 0x00081140 ?Slot0@C_vt_003AC03C@@UAEXXZ (esc674 MATCH 91 -> 0, harness only: the driver /EXPORTs this vtable-only function (as ltcgfull does) and is linked before the TU (HARNESS-ORDER: drv-first), Play's ALIGN_NEED dropped: neither this nor Func_81320 realigns; history: body identical, only the frame: ours gets push ebp/and esp,-8 when Func_81320 is kept aligned in the harness; without that Slot0 matches but Func_81320 loses its pad; tried: ALIGN_NEED on Play/Func_141400/MenuSink/Release stand-ins, UNTRUSTED_CALL, noinline helper; esc375: without Play's ALIGN_NEED this MATCHes and 0x81320 realigns itself (20), so our link aligns a callee only when every caller does (the game's 0x81320 is aligned via Show while Slot0 is not); a vtable-free driver (storage alias, qualified direct call) gives this frame but this=ESI direct (28); a harness-only problem, the src body is right)
Per-frame update (phase 5 only): back leaves, up/down step the lobby list by one entry.
