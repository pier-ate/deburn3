# Matching notes: include/fx/fxtypes.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`int BreakerId(CBreakerState *state, int car);`
0x0017DF50 (state=EAX, car=ECX); body in src/fx/C_vt_003B122C.cpp (esc571: was BreakerIdBody)

The contact table at 0x731FC0: one object of 0x30-byte records (esc562/esc564). CFlowRecord::ApplyContacts
0x1643B0 walks it from its start with the two entity pointers as NAMED members (the e[2] array anchors its loop
pointer elsewhere: esc562); FxContactsAddAll 0x17AAC0 walks the same records from +4 (0x731FC4) as SFxContact.

0x00731FC4: not a separate object, the table's +4 view (one definition for the final link; esc564).
