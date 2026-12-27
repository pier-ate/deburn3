# Matching notes: src/cg1/fs/savedevice.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001B4CF0 CSaveDevice::Poll

FUNCTION: 0x001b4cf0
Advances the current unit's state machine. mode 0 blocks on pending I/O, mode 1 polls.
(f3d) READING and WRITING are two case arms with the same body: the arms are merged after
register allocation, and the second use of `wait` is what puts it in ECX (one shared arm: EDX).
