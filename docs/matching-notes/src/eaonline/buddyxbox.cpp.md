# Matching notes: src/eaonline/buddyxbox.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x002256C0 BuddyXboxLog

FUNCTION: 0x002256C0 _BuddyXboxLog
static: the object arrives in ESI (ea3e)

## 0x002258E0 BuddyXboxClose

FUNCTION: 0x002258E0 _BuddyXboxClose (ea18e: `iLen = i = 0;` chained before the close call, `for (; ..)`; found
by the permuter)
finishes the presence enumeration: formats the xuids as "%I64x," and hands the text to pNotify

## 0x00225B60 BuddyXboxDelete

(p4x) Not in the game's image: nothing calls it and the linker dropped it (/OPT:REF). A function of the original file
between BuddyXboxStart and BuddyXboxSetCb used this literal, because "EA::CrossGame" (0x37101C) stands in front of
BuddyXboxSetCb's literals and only BuddyXboxCommand, behind it, uses it. What that function did is a guess.

## 0x00225FD0 BuddyXboxDiff

FUNCTION: 0x00225FD0 _BuddyXboxDiff (j1s 237 -> MATCH: search, event store and flush are inlined helpers)
compare the previous friends list with the freshly polled one and write one event per difference into pEvents,
handing every 25 events to BuddyXboxNotify and the pCallback4630 callback
