# Matching notes: src/world/worldstream.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Streamed world geometry (config/tu_split.csv tu 507, 0x19C640-0x19DBF0, .CRT$XCU segment 488).
The pool reads blocks of "<track>streamed.dat" into status-table locks; each streamer keeps a
ring of geometry (A) and lighting (B) blocks around its view. Placeholder names.
(q37x) All code reads this file's copy of the header's 0.8 (0x003A5600): its name for the other files.

## 0x0019CD10 CWorldStream::Update

FUNCTION: 0x0019cd10 ?Update@CWorldStream@@
One step of the streaming state machine (only while the file is open and idle). The Poll() test is a
switch, not `!= 1`: a compare with 1 in the entry block counts as a use of the constant and makes it
a function-wide EBX register; the game has `dec eax` and immediates (esc17).

## 0x0019CEE0 CWorldStream::SectionOfB

Wraps a ring slot into 0..count-1. The count comes in by reference: read through the reference, the
two uses here are not merged with the reads of the same member in ReadyA / ReadyB (the game re-reads
[esi+8] / [esi+0xc] at every use; with the count read as a member, VC keeps it in EDI) (f11c).

## 0x0019CF20 CWorldStream::Follow

FUNCTION: 0x0019cf20  (h5p 62 -> MATCH: RacerSection in the harness reads only, like the game's, so m_owner stays in EBX and is written out at every use (62 -> 30); the tail is an inline with the light slot by value and m_48 by reference, and its ready test reads m_numA through a reference (30 -> 0; plain ReadyA 22). History: one instruction pair: the game stores g_streamOwner from EAX and compares EAX again, this build folds the compare; the lighting-slot loads (m_4C, m_48) and the geometry loop registers (i/numA swapped) are scheduled differently. The goto form is the closest layout found; esc343: re-reading g_streamOwner for the second compare (no `current` local) and reading m_4C into a local before the m_48 store are both neutral (62); most of the 41 operand rows are branch offsets after the 1-byte-shorter folded store path; best score 62; tried esc530 (all 27-31 differing lines vs 28): `current == owner && QueueNext()`, `current = owner; g_streamOwner = current;` with `owner == current`, `current = m_owner` (27, a member reload; not kept), a `mine` bool, QueueNext per arm (else-if), m_locked as a conditional assignment; m_48 = -1 after the ReadyB line, a `light` local (all 28): the game loads m_4C before the m_48 store and compares m_24/m_2c after, ours compares first; f11c (all 62-72, none kept): the loop's wrap through Link's WrapSlot (64: the loop's wrap rows change, the game hoists m_numA into EBP for the wrap alone and re-reads [esi+8] inside ReadyA, WrapSlot hoists nothing and m_wantA instead), through WrappedA (106), a by-value wrap helper or a `numA` local (62, 69); the owner claim as a helper with the holder by reference (72) or returning the holder (64); `int slotB = m_4C` before the m_48 store, a LightFor helper that stores m_48 and returns ReadyB (64), the whole tail as a helper taking m_4C (345))
Keeps the streamer's ring following its racer: queues blocks while the racer is within eight
sections ahead, advances the ring once the block is loaded and the racer is past it, and picks
the lighting block (m_4C) and the geometry slot (m_48) for the racer's section.

maths.h's AbsInt with the asm on a local copy of the argument (esc395): the copy is the stack-homed
variable, so the caller's own value stays in a register and is stored only at the call.

## 0x0019D100 CWorldStream::Link

FUNCTION: 0x0019d100 ?Link@CWorldStream@@ (f14 3 -> MATCH: the link blocks are read through the `links` pointer local (`links[0]`, `links[1]`) that also stores them, not through the members m_1C4 / m_1C8: with the named pointer in the address VC makes the record offset the SIB base, `[j + block + 0x12a]`. History, f11c 82 -> 3: (1) WrapSlot takes the count by reference: 82 -> 48 (by value 94); (2) the link records and m_near indexed by a plain `i` / `e` (VC makes the j = i * 0xA9 offset and the m_near cursor itself, in the game's spill order) with `int diff = offset - delta`: 48 -> 33; (3) the geometry slot through the WrappedA helper, which gives the game's `mov ebp,eax` after ReadyA's merge: 33 -> 3 (the same helper for the lighting slot: 3). Left: the SIB order of the three own-offset reads, game `[j + block + 0x12a]` (ebx+eax, ebx+ecx, eax+edx), ours `[block + j + 0x12a]`; 20 forms all 3: a member array in a block struct, `i * 0xA9` char arithmetic in four operand orders, integer address arithmetic, pointer-typed index, a [17][0xA9] array view, records ending in the offset, an explicit j loop, `int i` at the top, unsigned i (6), a `flush` local, `!= 0` test, `&&` for the two record tests; the delta ifs as ternaries: 91. Earlier: esc395 125 -> 82 with `bool distant` set in each arm (the game's BL flag) and AbsIntCopy (asm on a local copy, so `offset` stays in EDI); `signed char offset`: 107)
Links the ring around the current block: for each of the current geometry block's 17 neighbour
records, finds the matching record of the block at m_48, then fills the near-block tables
(geometry, lighting, lighting table) with the blocks that neighbour maps to.

## 0x0019D400 CWorldStream::SampleLight

FUNCTION: 0x0019d400 ?SampleLight@CWorldStream@@ (m41x 26 -> MATCH, 21 builds, plain C++, computed: the symbol numbers of a.c[i] and c.c[i]
decide the operand order of `a.c[i] += c.c[i]`; they come in chunks of 32, and the game's border between two chunks falls between the two
of element 6. That needs 10 named values more than before: UnpackCorner's index (6 calls), drop, found, lights and flip. One more or one
fewer gives 20 to 32. i1c 134 -> 26: the corners b and c turned into weighted offsets in place, one operation per statement.)

## 0x0019DB90 CStreamPool::ReleaseB

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
