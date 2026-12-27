# Matching notes: include/eaonline/buddyapi.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(p1x) the bits of BuddyRecT::uFlags that say what the user is to us; a request sets or clears one of them (iFlags).
The meanings come from the game's own texts for them: its menu for a user (0x95510: "REVOKE FRIEND REQUEST", "ADD AS
FRIEND", ..) and the prompts of the actions (0x942B0 "Blocking messages..", 0x944B0, 0x94690).

(p1x) more bits of BuddyRecT::uFlags: the game invite between the user and the buddy, also the change code of a
'ginv' event. The client (BuddyClientApplyFlags 0x21DA70) makes four of them from the Xbox friend flags named here.

(p1x) a buddy to be added with BUDDY_TEMP as soon as the connection is up (the elements of BuddyApiT::pWaiting)

Record of one buddy (the roster entry's payload); a name string starts it.
8-aligned (ea11e: callers with a BuddyRecT local align their frame, `and esp,-8`, 0x211960 / 0x211DA0 / 0x2125F0,
and so do the client's 0x21D550 / 0x21E6E0 / 0x21E8C0); ea14e: the fields are written by BuddyClientParsePresence
0x21CCF0, which leaves no room for the 8-byte member ea11e guessed at +0xE8, so the 8-byte member shares +0x100
with pEntry (`__declspec(align(8))` cannot be used: BuddyRecT is passed by value, error C2719).

ea4a

ea11e (the rest of the module; 0x210F00 is a static of buddyapi.cpp)
