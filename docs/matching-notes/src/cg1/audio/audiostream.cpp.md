# Matching notes: src/cg1/audio/audiostream.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001CE050 CAudioStreamPool::Init

FUNCTION: 0x001ce050
esc37: device/buffers pinned to the stack; `buffers + i * size` (not a walked pointer) lets the compiler load
buffers only inside the count>0 guard (push edi after the jle), as the game does.

## 0x001CE290 StreamReadData

FUNCTION: 0x001ce290
i2a (8 -> MATCH): both ends of the second copy are locals read before the counter updates, with the read
position updated before m_available; the updates in front of the locals give 8.
WMA decoder input: hands out `size` bytes at `offset` from the ring (copying a wrapping request
into the scratch area after the ring); 0 if the data isn't buffered.

## 0x001CE6A0 CAudioStream::Play

FUNCTION: 0x001ce6a0
f7c 21 -> MATCH: the entry is read through the member m_entry, never through a local. The value VC forwards
from the m_entry store keeps its register (EAX) to the end of the block, so m_table and the two sum operands
are loaded into registers of their own (`mov ecx,[esi+0x254]; add eax,ecx`, `mov edx,[eax+8]; add ecx,edx`)
and the sum is one statement; a local `entry` gave `add eax,[mem]` and reused EAX (21-107 in every form).
Starts song `song` of the bank at `path`, `offset` bytes in (one step per call; true once the
stream is primed).

## 0x001CEB10 CAudioStream::Update

FUNCTION: 0x001ceb10
(esc292: MATCH with three changes: a `found` flag for the free-packet search (a constant flag lets cl thread
the not-found exit straight out; `if (i >= N) break` left a re-test on the found path, 18 -> 10); pContext
cleared before dwMaxSize = m_decoded (10 -> 8); memset instead of `= { 0 }`, which keeps the dead zero store
to pvBuffer the game has (8 -> 0).)
Decodes into free packets and queues them on the stream (at most eight per call).
