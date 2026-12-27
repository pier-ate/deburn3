# Matching notes: src/frontend/screens/C_vt_003AC0D8.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const unsigned short g_feBlankText[];`
0x0038F358  L" " (an object: a literal scores 5 in 0x74750, esc245)

## 0x00074750 C_vt_003AC0D8::Func_74750

FUNCTION: 0x00074750 (esc245: the blank text is the .rdata object g_feBlankText, stored help-then-title; the driver pins IsSelectedLocked and gives SetText a loop, as ddc's)
Sets the header (g_widgetMgr+0xA98) and the help text (+0xD08) for the page: `state` set shows a blank.

## 0x00074940 C_vt_003AC0D8::Func_74940

Slot0 is compiled only into the MVP link: the harness driver (harness/frontend/screens/C_vt_003AC0D8.*) has a
Slot0 stand-in and none of the ~25 callees below (input, sfx, widgets), so enabling it needs those
stand-ins first; the body has not been compared yet either (see the NONMATCHING note).
(f42o) The music mode 0x411BE4 and the flag 0x411C15 are CSoundMgr members (+0x68D4 / +0x6905): as externs of
their own nothing escaped them in the whole-program link and the load was hoisted over the m_0C store (f42m).

## 0x00074C60 C_vt_003AC0D8::Slot0

FUNCTION: 0x00074c60 ?Slot0@C_vt_003AC0D8@@UAEXXZ
(history: esc251 decompdecomp's live body (Func_74750's first argument inverted at every call site vs the first
transcription, exits written with PlayFeBackSound/PlayFeStartSound, g_profile stored to a MATCH_VOLATILE slot) and its
Slot0 callee stand-ins (harness .slot0.cpp, SS_F0EA0); esc326 MATCH, three fixes: g_soundMgr.m_musicMode (g_soundMgr+0x68D4)
escaped again in the driver (esc305 had un-escaped it: 11 -> 19), FeFaderBegin writes the fader through a reference
local with the layers read from g_widgetMgr.m_w0000 (the `add ecx,2` right after the lea, as 0x8B210), and the
three widget Release stand-ins defined (unresolved, they shared one address: the last 4))
The page screen's per-frame update: page 0 (region list), 1 (vehicle picker), 2/4 (event picker).

`#if 0`
esc251: the first transcription (Func_74750 arguments guessed the other way round), kept for reference

## 0x000755D0 C_vt_003AC0D8::Slot1

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
