# Matching notes: include/frontend/gamebrowserview.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0xA9590 COnlineScreen3ABE74::Activate (this on the stack, ret 0xC) seen on the lobby list screen
g_screenMgr.m_s9550. gamebrowser.h cannot be included next to screenviews.h
(SOnlineRow is defined in both), so the flow state calls it through this partial view of the class.
The view must carry the real class name: under its own name (CLobbyScreenView, before esc591) the call
stayed unresolved in the whole-program link, Activate lost its only caller there and realigned itself
(`and esp,-8`), which is not the game's frame (final-link.md "esc591").
MERGE ITEM: drop the view when the two headers are unified (include gamebrowser.h instead).
