// Driver for src/eaonline/buddyxbox.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/buddyxbox.h"

BuddyXboxT g_eaX;
char g_eaText[0x100];
BuddyXboxEventT g_eaEvents[25];

static void *EaAlloc(int iSize) { return g_eaText + iSize; }
static void EaFree(void *pMem) { g_eaText[0] = (char)(int)(long)pMem; }

extern "C" __declspec(dllexport) void HarnessEntry()
{
    BuddyXboxT *pX = BuddyXboxNew(EaAlloc, EaFree);
    BuddyXboxSetup(pX, 0, EaFree, pX);
    BuddyXboxStartTail(pX);
    BuddyXboxReset(pX);
    BuddyXboxSetNotify(pX, 0, pX);
    BuddyXboxSetHook(pX, 0, pX);
    BuddyXboxFriendAction(pX, g_eaText, 'D');
    BuddyXboxGameAction(pX, g_eaText, 'I');
    BuddyXboxGetName(pX, 1, g_eaText, 0x64, g_eaText);
    BuddyXboxUpdate(pX);
    BuddyXboxNotify(pX, 25, &g_eaX.aList[0], g_eaEvents);
    BuddyXboxDelete(pX);
}
