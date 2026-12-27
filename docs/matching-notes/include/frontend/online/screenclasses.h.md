# Matching notes: include/frontend/online/screenclasses.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(p5x) The online screens' real classes under the names CScreenMgr uses for them. Included by frontend/screenmgr.h in front of CScreenMgr
when SCREENMGR_REAL_SCREENS is defined, which only src/frontend/screenmgr.cpp does: it constructs g_screenMgr and so writes the vtables, and
their slots must be the functions the screens' own files define (COnlineScreen3ABDEC::Slot0 0xAF610, not a second name C_vt_003ABDEC::Slot0
that no file defines). Every other file keeps screenmgr.h's opaque classes of the same sizes.
MERGE ITEM (screenmgr.h owner): give CScreenMgr's members these types everywhere.
