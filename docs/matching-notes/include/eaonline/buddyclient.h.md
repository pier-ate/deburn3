# Matching notes: include/eaonline/buddyclient.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The client's public functions (src/eaonline/buddyclient.cpp), called by BuddyApi (src/eaonline/buddyapi.cpp).
Requests take (reply callback, its argument, timeout in seconds); some of them ignore the trailing arguments
BuddyApi passes (ea17e: declared with them, so both sides agree).
