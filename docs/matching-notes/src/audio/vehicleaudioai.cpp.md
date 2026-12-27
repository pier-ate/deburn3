# Matching notes: src/audio/vehicleaudioai.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001357E0 CVehicleAudioAI::Init

FUNCTION: 0x001357e0
esc37: convention, homes (this=ESI, bank=EDI) and block layout come from the pinned InitCommon stand-in and the
nested if/else; esc85: the slot is addressed from the pool base (audio/vehiclesoundpool.h).
Loads the generic bank, looks up the two idle sounds and takes a free sound slot (this=ECX).

## 0x00135900 CVehicleAudioAI::Update

FUNCTION: 0x00135900
h4h 40 -> MATCH: StopIdle is expanded in both arms and VC merges the copies; the uses of 0 are counted before the merge, which
gives the zero ECX. A shared tail behind a goto had ECX and EDX exchanged through the whole function.
a = the racer. Starts or updates the idle loop after five frames at rest; stops it while the car moves or its audio is muted.

## 0x00135DC0 CVehicleAudioAI::UpdateIdle

FUNCTION: 0x00135dc0
StopIdle is called out of line as in the game under the driver's inlining budget (esc9); p602: storing the
unclamped volume into params first and clamping in place fixed the ClampF schedule; sv41: the velocity copy
written in each arm (not a merged car pointer) gives the game's EDX slot index.
Follows the car and fades the idle in over 30 frames.
