// A few functions and globals of the menu flow without a header of their own: the title screen, the pages after an event, the choice
// of a game for several players, and a counter of the debug menu.
#ifndef FRONTEND_FLOWVIEWS_H
#define FRONTEND_FLOWVIEWS_H

#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "frontend/posteventpage.h"
#include "frontend/afterrace.h"           // ScreenRefresh

#define g_twoPlayerMode IN_OBJECT(g_eventRequest, 0xc, int *)  // 0x00463AFC MULTI_ (game/gamemodes.h): the kind of game chosen for several players

// 0x00467730 Two things that have nothing to do with each other: [0] is no pointer but the CFeListPos of the pages after an event
// (which one is up, how many there are), [1] the text of the search for saves (screens/savesearch.cpp).
extern unsigned short *g_postEventScratch[2];

// 0x8D790 (screen on the stack, ret 4): opens the title screen (screens/titlescreen.cpp).
bool __stdcall PrepareTitleScreenPage(CB3TitleScreenPage *screen);

// flow/postevent.cpp: "are you sure?" before the result `code` (CFrontEndShared::RESULT_) is carried out; opens a page (PAGE_).
void AskToConfirm(CB3PostEventState *self, int code);               // 0x6B7A0 (self=EAX, code=ECX)
void __stdcall OpenPostEventPage(CB3PostEventState *self, bool fromReplay, signed char page);   // 0x6B830 (self=EAX, fromReplay=ECX, page on the stack)
// flow/twoplayer.cpp: SELECT MODE (OpenKindMenu), then the menu or the list of junctions for the mode chosen there.
void OpenEventMenu(CB3TwoPlayerModeSelectState *self);              // 0x6C8B0 (self=ECX)
void OpenKindMenu(CB3TwoPlayerModeSelectState *self);               // 0x6C720 (self=EAX)

// A figure of the profile (Burnout points, crash damage) that the debug menu changes. Adjust, 0x7B6C0 (screens/awarddebug.cpp;
// this=EDI, one stack argument): `delta` (1 or -1) counts in the figure's highest digit, so 4000 becomes 5000.
struct CAwardCounter
{
    unsigned m_value;
    void Adjust(int delta);
};

// 0x67330 (flow/resulttitle.cpp): what follows the title after an event, the results; or the loading screen, when a replay comes
// first and is still being loaded.
void FlowGoToResults();

#endif
