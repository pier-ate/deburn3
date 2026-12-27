# Matching notes: include/net/sessionhost.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Session host test, inlined in the game modes (0x28310, 0x288A0, 0x2A440), CB3OnlineStage::Stop
(0x1ADF0) and the front end (0x8AFF0): in a game, its owner; else the host. esc33/esc41 merged
five static copies into this one.

The game calls IsGameOwner through the lobby's vtable, so `lobby` is a pointer (a CLobbyClient,
or the game modes' CLobbyIface view of the same object): a direct call devirtualises. Inlined,
its two returns are jump-threaded into the caller's test (esc23 'Block layout').
