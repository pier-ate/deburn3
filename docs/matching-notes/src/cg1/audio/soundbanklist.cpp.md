# Matching notes: src/cg1/audio/soundbanklist.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

audio/soundbanklist: the game's source file of row 580 of config/xcu/header_profiles.csv. Part of audioengine.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).
(q37x) All code reads this file's copy of the header's 10 (0x003A7F34): its name for the other files.

## 0x001C9C80 CSoundBankList::Load

FUNCTION: 0x001c9c80 ?Load@CSoundBankList@@QAEPAXPBDHH@Z
esc78: BankRead declares name before slot; with (slot, owner, name, ..) the two zero register args
were set up name (EDI) first, the game sets slot (ECX) first (R9: right to left in declaration order).

## 0x001C9E50 CSoundBankList::FindSound

FUNCTION: 0x001c9e50 ?FindSound@CSoundBankList@@QAEPAUCSound@@PB_KH@Z
esc87: the bank is a typed sub-object pointer taken first and the flag is read THROUGH it (`b->loaded`):
that gives the game's bank=EAX (lea above the je) and flag=CL. `node->loaded` + `node->bank` (array
decay) put the flag in AL and the bank lea in ECX after the branch.
