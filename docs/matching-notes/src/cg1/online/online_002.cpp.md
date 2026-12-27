# Matching notes: src/cg1/online/online_002.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001B8960 CNetClockSync::Update

FUNCTION: 0x001b8960
(formerly not matching: : the stack param `now` is read as a dword by the game (`mov ebp,[esp+8]`) but as a word here (`movzx ebp, word`), and clock sits in EBX not EDI; count is not held in BL across the loop; tried: for-loop with jbe guard (80->78), do-while under `if (count)` (77), int/unsigned-int count (77/121), n declared before sample (110), clock/now copy locals (86/63; both copies 52, kept), `unsigned int now` in the header (79, wrong mangled name PAG, reverted), count moved to function top (52), clock copy in the block (52), count after m_replies++ (86); suspect: the game's `now` type is wider than unsigned short (int-typed param), needs a header-level check; best score 52)
Folds a pending reply into the round-trip and offset averages (moving the local clock to the
remote one plus half the round trip), and sends a new request every six clock ticks.
