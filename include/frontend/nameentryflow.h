// The functions that drive the save screen (CB3MyBurnoutProfileSavePage, g_screenMgr.m_myBurnoutProfileSave at 0x55AB74;
// src/frontend/screens/saveprofile.cpp).
#ifndef FRONTEND_NAMEENTRYFLOW_H
#define FRONTEND_NAMEENTRYFLOW_H

#include "frontend/screenmgr.h"

// 0x7F040 (this=ESI): opens the screen.
bool PrepareProfileSavePage(CB3MyBurnoutProfileSavePage *s);
// 0x7F9D0 (s=ESI, kind=EDI): shows the message `kind`, CB3MyBurnoutProfileSavePage::MESSAGE_.
void ShowSaveMessage(CB3MyBurnoutProfileSavePage *s, int kind);
// 0x7FC60 (event=EAX, s=ECX; the EAX operand must be declared last): takes in an event of the save system.
void ProcessSavePageCardEvent(CB3MyBurnoutProfileSavePage *s, int event);
// The name was typed: stores it and starts saving (0x7FFE0, this=ESI); the keyboard was left without it (0x800C0, s=EAX).
void ConfirmNameEntry(CB3MyBurnoutProfileSavePage *s);
void CancelNameEntry(CB3MyBurnoutProfileSavePage *s);

#endif
