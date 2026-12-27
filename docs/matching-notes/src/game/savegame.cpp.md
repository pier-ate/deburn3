# Matching notes: src/game/savegame.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The flow owners' state variables read here.
(q33x: fields of the save flow's states, not globals: gamemodes_001.cpp CSaveFlowObject)

## 0x00018440 CSaveGame::Load

FUNCTION: 0x00018440 ?Load@CSaveGame@@
Copy a slot back into the live game. The profile goes through memcpy from a pointer taken before
the first copies (esc660): memcpy sets up count, source, destination in that order (`mov ecx,0x127`
before `add esi,0xe390`, like the records memcpy below), a struct assignment source, count, destination;
the pointer local makes the reload of the slot base its own step ahead of the count.

Validate's integrity test (version, checksum, signature), inlined there (esc250, ddc's form).

The profile's timestamp as the 4-byte aggregate Validate copies (esc660).

## 0x00018510 CSaveGame::Validate

FUNCTION: 0x00018510 ?Validate@CSaveGame@@
2: the slot is damaged; 1: it differs from what was loaded; 0: unchanged.
The timestamp is copied as a 4-byte aggregate before the compare (esc660): a scalar local is
forwarded into the compare and VC then loads the LEFT operand (`mov edx,[m_timestamp]; cmp edx,[ts]`
or the reverse with the operands swapped); an aggregate copy (or memcpy into a local) is not
forwarded, so the copy is the load and the compare is the game's `cmp [m_timestamp], edx`.
