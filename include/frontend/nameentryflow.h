// The functions that drive the save screen (CB3MyBurnoutProfileSavePage, g_screenMgr.m_myBurnoutProfileSave at 0x55AB74;
// src/frontend/screens/saveprofile.cpp).
#ifndef FRONTEND_NAMEENTRYFLOW_H
#define FRONTEND_NAMEENTRYFLOW_H

#include "frontend/screenmgr.h"

bool PrepareProfileSavePage(CB3MyBurnoutProfileSavePage *s);              // 0x7F040 (this=ESI)
void ShowSaveMessage(CB3MyBurnoutProfileSavePage *s, int kind);  // 0x7F9D0 (s=ESI, kind=EDI)
void ProcessSavePageCardEvent(CB3MyBurnoutProfileSavePage *s, int event);      // 0x7FC60 (event=EAX, s=ECX; the EAX operand is declared last, M36)
void ConfirmNameEntry(CB3MyBurnoutProfileSavePage *s);           // 0x7FFE0 (this=ESI)
void CancelNameEntry(CB3MyBurnoutProfileSavePage *s);       // 0x800C0 (s=EAX)

#endif
