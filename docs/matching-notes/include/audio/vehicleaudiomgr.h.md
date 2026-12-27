# Matching notes: include/audio/vehicleaudiomgr.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Slots 0 and 1 are this base's own overrides, called qualified by both derived classes (esc56 rule;
the base is never instantiated). Defined in vehicleaudio.cpp.

0x00148EE0 (this=ECX, ret 0x10): this base's own slot 0, loads the set's bank and sounds; both Play
overrides call it qualified (esc56 rule; the base is never instantiated). Defined in trafficaudio.cpp.

`float m_cfg[16];`
+0x08 (q16x: floats, as the table in vehicleaudio.cpp has them)

0x1372F0 / 0x136F80: CVehicleAudio's code, called on this object (esc54: forwarders, so the
final link resolves them to the one definition without an alias).
