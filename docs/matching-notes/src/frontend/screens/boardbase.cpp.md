# Matching notes: src/frontend/screens/boardbase.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003ABF84. Part of boardinput.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

## 0x0008A060 COnlineScreen3ABF84::SetMask

`#define g_fe_56D870 (*(SFeStyle *)&g_feBoardRecordTemplate.m_20)`
its style part, 0x56D870 (m15w: one object, not two)
