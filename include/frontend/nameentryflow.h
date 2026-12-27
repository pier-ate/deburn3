// The name-entry / save-delete flow object at 0x55AB74 (g_screenMgr.m_s17D8, CB3MyBurnoutProfileLoadPage) and the
// functions that drive it (src/frontend/screens/saveprofile.cpp, which has its own copy of the struct).
#ifndef FRONTEND_NAMEENTRYFLOW_H
#define FRONTEND_NAMEENTRYFLOW_H

#include "frontend/screenmgr.h"

struct SScreenState;

struct SNameEntryFlow
{
    void   *vtbl;
    bool    m_askFirst;                       // +0x04
    char    pad05[3];
    int     sub;                        // +0x08
    int     slot;                       // +0x0C
    unsigned short *text;               // +0x10 (g_feFade.m_strings.m_next block, 0x100 characters)
    unsigned short *rows[3];            // +0x14 (blocks of 0x12 characters)
    int     m_oldAutosave;                       // +0x20 the previous g_options+0x3F
    float   m_messageTime;                       // +0x24
};

bool OpenNameEntry(SNameEntryFlow *s);              // 0x7F040 (this=ESI)
void ShowSaveMessage(SNameEntryFlow *s, int kind);  // 0x7F9D0 (s=ESI, kind=EDI)
void NameEntryKey(SNameEntryFlow *s, int key);      // 0x7FC60 (key=EAX, s=ECX; the EAX operand is declared last, M36)
void ConfirmNameEntry(SNameEntryFlow *s);           // 0x7FFE0 (this=ESI)
void ScreenFinishLoadStep(SScreenState *s);         // 0x800C0 (s=EAX)

#endif
