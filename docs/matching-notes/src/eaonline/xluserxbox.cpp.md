# Matching notes: src/eaonline/xluserxbox.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

the result of the last NetConn state when an XlUser was destroyed (.bss 0x41CD30: state, 0x41CD34: tag)
file statics (ea21e): VC then knows no pointer store aliases them, and XlUserDestroy loads both fields before
storing either, as in the game (extern globals: a reload after each store, score 8)

`static int g_XlUserLastState = 0;`
(p4x) initialised: the zero data then stand in this order

## 0x00210710 XlUserFn_210710

FUNCTION: 0x00210710 _XlUserFn_210710 (static: plain /O2 passes the config in EDI and the ref in ESI, ea3e)

## 0x002107B0 XlUserUpdate

FUNCTION: 0x002107B0 _XlUserUpdate (the two flag tests as if / else if, not one `||`: ea3e's permuter run found it)

## 0x002109B0 XlUserDestroy

FUNCTION: 0x002109B0 _XlUserDestroy (ea21e: 8 -> MATCH with the two globals file-static)

## 0x002109F0 XlUserStatus

FUNCTION: 0x002109F0 _XlUserStatus (ea17e: the member at every use, no local status pointer)

## 0x00210A80 XlUserFn_210A80

The NetConn status of each entry of the message table (XlUserDefaultConfig), 0 = the last one (.rdata 0x36F7E4; q27x: with '-svc', which the search
below does not compare again)

## 0x00210BB0 XlUserFn_210BB0

FUNCTION: 0x00210BB0 _XlUserFn_210BB0 (k4s 7 -> MATCH)

## 0x00210D80 XlUserGetName

FUNCTION: 0x00210D80 _XlUserGetName (ea23e: 29 -> MATCH; a result local zeroed at its declaration and set on
both arms (the game's `xor esi,esi` before the call), and the name starts at +0x35, after its length byte at
+0x34 (the old +0x39 was a behaviour bug))
the signed-in user's gamertag into pOut (when there is room); 1 when it is there, else 0 / the error
