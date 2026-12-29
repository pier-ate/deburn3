// Functions shared by the menu-flow states after an event and of the two-player game, and a few globals they use.
#ifndef FRONTEND_FLOWVIEWS_H
#define FRONTEND_FLOWVIEWS_H

#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "frontend/posteventpage.h"
#include "frontend/afterrace.h"           // ScreenRefresh

#define g_twoPlayerMode IN_OBJECT(g_eventRequest, 0xc, int *)  // 0x00463AFC (mode selector read by 0x6C8B0)

extern unsigned short *g_postEventScratch[2]; // 0x00467730 (slot 1 = the popup's text block; the array is also the prompt list)

// 0x8D790 (screen on the stack, ret 4).
bool __stdcall PrepareTitleScreenPage(CB3TitleScreenPage *screen);

// flow/postevent.cpp
void AskToConfirm(CB3PostEventState *self, int code);               // 0x6B7A0 (self=EAX, code=ECX)
void __stdcall OpenPostEventPage(CB3PostEventState *self, bool fromReplay, signed char page);   // 0x6B830 (self=EAX, fromReplay=ECX, page on the stack)
// flow/twoplayer.cpp
void OpenEventMenu(CB3TwoPlayerModeSelectState *self);              // 0x6C8B0 (self=ECX)
void OpenKindMenu(CB3TwoPlayerModeSelectState *self);               // 0x6C720 (self=EAX)

// 0x7B6C0 (awarddebug.cpp): a counter the debug menu steps by a signed amount, this=EDI, one stack argument.
struct CAwardCounter
{
    unsigned m_value;
    void Adjust(int delta);
};

// 0x67330 (no arguments).
void FlowGoToResults();

#endif
