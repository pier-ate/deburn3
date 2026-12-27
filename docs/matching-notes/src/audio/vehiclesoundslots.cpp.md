# Matching notes: src/audio/vehiclesoundslots.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AD190: the game's source file of row 403 of config/xcu/header_profiles.csv. Part of trafficaudio.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x0014A0D0 CVehicleSoundSlot::Set

FUNCTION: 0x0014a0d0
esc211: voiceB sits at +0x98 (a missing pad had it at +0x78), Update3D is the real body (voice=EBX), and the
gain row is indexed out[i] in the loop (a walking gain pointer took EDI from the voiceB walker).
Per-frame engine sound of the slot: while the source car is audible, gathers its engine
parameters, limits their change, evaluates the layer curves and drives every layer's voices.
src = the engine audio source (the racer); `layer` is unused here.
