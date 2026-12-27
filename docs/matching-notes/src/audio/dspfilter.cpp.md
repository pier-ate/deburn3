# Matching notes: src/audio/dspfilter.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00152800 SDspFilterSlot::Create

esc469: built in every configuration (was B3_MVP || B3_FINAL_DRAFTS: "a real body moves `effects` from EBX
to the stack and so changes CEngineDsp::Init 0x1526A0"; re-checked: Init and the TU's other MATCHes stay MATCH).
Creates the effect (filter slot) `index` on the effects object: default parameters (everything
at full scale but the drive), the parameter records pushed to the DSP, then the DSP voice and its
reverb-style send. Returns the voice handle. Fields past +0x50 are reached through a local view
(CDspFilter is padded to 0x54 in SDspFilterSlot).
esc669 (67 -> MATCH): the pushed value is an int local of its own, not a member of one struct with the
SDspParam record: the game keeps it at esp+4, below the ToFixed temporaries, and the record at esp+0x18
(`struct { int value; SDspParam p; } b` put both above the temporaries: 48 stack-slot rows; the same struct
or the two locals inside a block: 78 / 85; the declaration order and place of value/p change nothing).
p.data is stored before p.mode and desc[2] last (the game's store order). The harness also needed distinct
sinks for the Rw20BC60/Rw20BC40 stand-ins (ICF folded them with RwDspSetValueF).
FUNCTION: 0x00152800 ?Create@SDspFilterSlot@@

## 0x00152B00 HEADER_INLINE

FUNCTION: 0x00152b00 ?ToFixed@CDspFilter@@
esc83: the conversion is TruncSS (inline-asm cvttss2si on a memory operand, include/audio/dspfilter.h).

## 0x00152B50 __declspec

FUNCTION: 0x00152b50
f8b: `extern inline` (a COMDAT, esc514/esc516): its caller 0x159240 moves `settings` out of ECX to EDI as if
this call clobbered every scratch register, although the body never writes EDX.

## 0x00152CC0 CDspFilter::Commit

FUNCTION: 0x00152cc0 (MATCH l1a 4 -> 0: in the pushes of 0x20 and 0x2C the game loads the value before the handle, in the other
four the handle first. MATCH_VOLATILE reads of both values, and of the handle in 0x2C, are the only form found in about 2,800
(push helpers by value / reference, getters, value and handle locals, id first, groups of three); the two values alone fix 0x20 only.
h4h 63 -> 4: the remainder in an `unsigned` local before the test, and the param block set up in the order data, mode, size with the
kind re-read from the member.)
Pushes the filter parameters to the DSP every m_5c-th call (this=ESI). Fields past +0x50 are
reached through a local view (CDspFilter is padded to 0x54 in SDspFilterSlot).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
