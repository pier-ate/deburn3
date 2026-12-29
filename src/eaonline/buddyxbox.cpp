// EA online SDK: BuddyXbox, the Xbox Live friends wrapper under the buddy client. C code, compiled without /GL
// (see tagfield.cpp).
// It keeps two snapshots of the friends list (aList[iCur] is the older one, the other is up to date), polls the XOnline
// friends enumeration tasks, reports the differences through pChange and pHook, and hands the mute list to pNotify.
// The Xbox-only parts are the XOnline* imports.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "eaonline/buddyxbox.h"

#define XONLINETASK_S_SUCCESS       0x1500F0
#define XONLINETASK_S_RESULTS_AVAIL 0x1500F1

extern "C" {

// FUNCTION: 0x002256C0 _BuddyXboxLog
static void BuddyXboxLog(BuddyXboxT *pX, const char *pFmt, ...)
{
    char acBuf[0x1000];
    va_list args;

    va_start(args, pFmt);
    vsprintf(acBuf, pFmt, args);
    va_end(args);
    if (pX->pLog)
        pX->pLog(pX->pLogUser, acBuf);
}

// FUNCTION: 0x00225710 _BuddyXboxFind
BuddyXboxFriendT *BuddyXboxFind(BuddyXboxListT *pList, const char *pName)
{
    int i;

    for (i = 0; i < pList->iCount; i++)
    {
        if (_stricmp(pList->aFriend[i].szName, pName) == 0)
            return &pList->aFriend[i];
    }
    return 0;
}

// FUNCTION: 0x00225760 _BuddyXboxPoll
// lets the friends enumeration go on: 0 = a new list is in pList, -2 = the enumeration has ended, -1 = nothing new or failed
int BuddyXboxPoll(BuddyXboxT *pX, int iUser, int hTask, int hFriends, BuddyXboxListT *pList)
{
    BuddyXboxFriendT *pFriend;
    int iResult;
    int i;

    if (hTask && hFriends)
    {
        if (XOnlineTaskContinue(hTask) < 0)
        {
            BuddyXboxLog(pX, " ERROR: XOnlineTaskContinue(hFriends) returned FAILURE\n");
            return -1;
        }
    }
    else
    {
        return -1;
    }
    iResult = XOnlineTaskContinue(hFriends);
    if (iResult == XONLINETASK_S_RESULTS_AVAIL)
    {
        pFriend = pList->aFriend;
        pList->iCount = XOnlineFriendsGetLatest(iUser, BUDDYXBOX_MAX_FRIENDS, pFriend);
        BuddyXboxLog(pX, " **** ENUM COUNT *** %d \n", pList->iCount);
        for (i = 0; i < pList->iCount; i++, pFriend++)
        {
            BuddyXboxLog(pX, "**** %s %x tid:%x xuid:%I64u  $%016I64x \n", pFriend->szName, pFriend->dwState,
                         pFriend->dwTitleId, pFriend->qwXuid, pFriend->qwXuid);
        }
        BuddyXboxLog(pX, " **** ENUM\n");
        return 0;
    }
    return (iResult != XONLINETASK_S_SUCCESS) ? -1 : -2;
}

// Tells pHook of each friend who accepted our game invite and has just come online in this title.
// FUNCTION: 0x00225830 _BuddyXboxNotify
void BuddyXboxNotify(BuddyXboxT *pX, int iCount, BuddyXboxListT *pList, BuddyXboxEventT *pEvents)
{
    int i;

    if (iCount > 25)
        iCount = 25;
    for (i = 0; i < iCount; i++)
    {
        BuddyXboxEventT *pEvent = &pEvents[i];
        BuddyXboxFriendT *pFriend;

        if (pEvent->iType == 'C' && (pEvent->uFlags & 1))
        {
            pFriend = BuddyXboxFind(pList, pEvent->szName);
            if (pFriend && (pFriend->dwState & 0x10000000) && (pFriend->dwState & 0x4000000) && (pFriend->dwState & 1)
                && XOnlineTitleIdIsSameTitle(pFriend->dwTitleId) && pX->pHook)
            {
                pX->pHook(pX, pFriend->szName, 1, pFriend->dwState, pFriend->dwTitleId, pX->pHookUser);
            }
        }
    }
}

// FUNCTION: 0x002258E0 _BuddyXboxPollMuteList
// once the request for the mute list has ended: formats its xuids as "%I64x," and hands the text to pNotify; what does not fit
// into the text is left out. Whether it went well isn't tested: after a failure the text is empty, because XOnlineMutelistGet
// sets the count to 0 at its start.
// `iLen = i = 0` must stand in front of the close call
void BuddyXboxPollMuteList(BuddyXboxT *pX)
{
    char acBuf[0xFA0];
    int iLen;

    if (pX->hMuteTask && XOnlineTaskContinue(pX->hMuteTask))
    {
        unsigned int i;

        iLen = i = 0;
        XOnlineTaskClose(pX->hMuteTask);
        pX->hMuteTask = 0;
        acBuf[0] = 0;
        for (; i < (unsigned int)pX->iMutedCount; i++)
        {
            if (iLen >= 0xF8C)
                break;
            iLen += sprintf(&acBuf[iLen], "%I64x,", pX->aMuted[i].qwXuid);
        }
        if (pX->pNotify)
            pX->pNotify(pX, acBuf, pX->pNotifyUser);
    }
}

// FUNCTION: 0x00225980 _BuddyXboxStop
int BuddyXboxStop(BuddyXboxT *pX)
{
    int iResult;

    if (pX->hFriendsTask)
    {
        XOnlineFriendsEnumerateFinish(pX->hFriendsTask);
        do
        {
            iResult = XOnlineTaskContinue(pX->hFriendsTask);
            XOnlineTaskContinue(pX->hStartupTask);
        } while (iResult == 0);
        XOnlineTaskClose(pX->hFriendsTask);
        pX->hFriendsTask = 0;
    }
    if (pX->hStartupTask)
    {
        XOnlineTaskClose(pX->hStartupTask);
        pX->hStartupTask = 0;
    }
    if (pX->hTask55F8)
    {
        XOnlineTaskClose(pX->hTask55F8);
        pX->hTask55F8 = 0;
    }
    return 0;
}

// starts the enumeration of the friends and asks for the mute list; -1 if the friends cannot be had
// FUNCTION: 0x002259F0 _BuddyXboxStart
int BuddyXboxStart(BuddyXboxT *pX)
{
    if (pX && (XOnlineFriendsStartup(0, &pX->hStartupTask) < 0 || (pX->hFriendsTask == 0 && XOnlineFriendsEnumerate(0, 0, &pX->hFriendsTask) < 0)))
    {
        BuddyXboxLog(pX, " ERROR: XOnlineFriendsStartup returned FAILURE\n");
        return -1;
    }
    pX->iMutedCount = -1;
    if (XOnlineMutelistGet(0, BUDDYXBOX_MAX_MUTED, 0, &pX->hMuteTask, pX->aMuted, &pX->iMutedCount) < 0)
        pX->hMuteTask = 0;
    BuddyXboxPollMuteList(pX);
    return 0;
}

// FUNCTION: 0x00225A80 _BuddyXboxSetup
int BuddyXboxSetup(BuddyXboxT *pX, int iUnused, void *pCallback, void *pUser)
{
    int iResult = -1;

    if (pX)
    {
        pX->pChange = pCallback;
        pX->pChangeUser = pUser;
        iResult = BuddyXboxStart(pX);
    }
    return iResult;
}

// FUNCTION: 0x00225AB0 _BuddyXboxStartTail
int BuddyXboxStartTail(BuddyXboxT *pX)
{
    return BuddyXboxStart(pX);
}

// stops the friends' tasks (a request for the mute list goes on) and forgets both lists
// FUNCTION: 0x00225AC0 _BuddyXboxReset
int BuddyXboxReset(BuddyXboxT *pX)
{
    BuddyXboxStop(pX);
    pX->iCur = 0;
    memset(pX->aList, 0, sizeof(pX->aList));
    memset(pX->aEventBuf, 0, sizeof(pX->aEventBuf));
    pX->iState = 1;
    return 0;
}

// FUNCTION: 0x00225B00 _BuddyXboxSetNotify
void BuddyXboxSetNotify(BuddyXboxT *pX, BuddyXboxNotifyT *pNotify, void *pUser)
{
    pX->pNotify = pNotify;
    pX->pNotifyUser = pUser;
}

// FUNCTION: 0x00225B20 _BuddyXboxNew
BuddyXboxT *BuddyXboxNew(void *(*pAlloc)(int), void (*pFree)(void *))
{
    BuddyXboxT *pX;

    if (!pAlloc || !pFree)
        return 0;
    pX = (BuddyXboxT *)pAlloc(sizeof(BuddyXboxT));
    memset(pX, 0, sizeof(BuddyXboxT));
    pX->pAlloc = pAlloc;
    pX->pFree = pFree;
    return pX;
}

// FUNCTION: 0x00225B60 _BuddyXboxDelete
void BuddyXboxDelete(BuddyXboxT *pX)
{
    if (pX && pX->pFree)
        pX->pFree(pX);
}

// Not in the game's image: nothing calls it and the linker dropped it (/OPT:REF). A function of the original file
// between BuddyXboxStart and BuddyXboxFriendAction used this literal, because "EA::CrossGame" (0x37101C) stands in front of
// BuddyXboxFriendAction's literals and only BuddyXboxGameAction, behind it, uses it. What that function did is a guess.
int BuddyXboxAnnounce(BuddyXboxT *pX, int iState)
{
    return XOnlineNotificationSetState(0, iState, pX->session, 13, "EA::CrossGame");
}

// asks the user pName to be a friend and waits for the end of it (the task is not closed); 0x80152007 (he is on the list
// already) is no error
// FUNCTION: 0x00225B80 _BuddyXboxRequest
int BuddyXboxRequest(BuddyXboxT *pX, const char *pName)
{
    int hTask;
    int iResult;

    iResult = XOnlineFriendsRequestByName(0, pName, 0, &hTask);
    if (iResult == 0)
    {
        iResult = XOnlineTaskContinue(hTask);
        while (iResult != XONLINETASK_S_SUCCESS && iResult >= 0)
            iResult = XOnlineTaskContinue(hTask);
    }
    if (iResult == (int)0x80152007 || iResult == XONLINETASK_S_SUCCESS)
        iResult = 0;
    return iResult;
}

// FUNCTION: 0x00225BD0 _BuddyXboxFriendAction
// one friends operation on pName (his record in the newer list): 'D' / 'R' / 'V' remove, 'E' / 'J' say yes / no to his friend
// request, 'I' ask him, 'M' mute
int BuddyXboxFriendAction(BuddyXboxT *pX, const char *pName, int iAction)
{
    BuddyXboxFriendT *pFriend;
    int iResult = -1;
    int iCur;

    if (!pX)
        return -1;
    iCur = pX->iCur;
    BuddyXboxLog(pX, " **** DOING Operation On  %d:%c  on:%s: \n", iAction, (char)iAction, pName);
    pFriend = BuddyXboxFind(&pX->aList[(iCur + 1) % 2], pName);
    if (!pFriend)
    {
        if (iAction == 'D' || iAction == 'R')
            return 0;
        if (iAction != 'I')
            return -1;
    }
    switch (iAction)
    {
    case 'D':
    case 'R':
    case 'V':
        iResult = XOnlineFriendsRemove(0, pFriend);
        if (iResult == 0 || iResult == 1)
            iResult = 0;
        break;
    case 'J':
        iResult = XOnlineFriendsAnswerRequest(0, pFriend, 0);
        break;
    case 'E':
        iResult = XOnlineFriendsAnswerRequest(0, pFriend, 1);
        break;
    case 'I':
        iResult = BuddyXboxRequest(pX, pName);
        break;
    case 'M':
        iResult = XOnlineMutelistAdd(0, *(BuddyXboxXuidT *)pFriend);
        break;
    default:
        BuddyXboxLog(pX, "\n UNKNOWN ACTION TYPE --- NOT DONE \n");
        break;
    }
    return iResult;
}

// FUNCTION: 0x00225D20 _BuddyXboxGameAction
// the game invitation side: 'E' / 'J' say yes / no to his invite, 'R' remove it, 'I' invite him (announces the "EA::CrossGame"
// session), 'V' revoke that, 'N' join his game
int BuddyXboxGameAction(BuddyXboxT *pX, const char *pName, int iAction)
{
    BuddyXboxFriendT *pFriend;
    BuddyXboxFriendT aCopy;
    int iResult = -1;
    int iCur = pX->iCur;
    char cAction = (char)iAction;

    BuddyXboxLog(pX, " **** DOING Game On  %d:%c  on:%s: \n", iAction, cAction, pName);
    pFriend = BuddyXboxFind(&pX->aList[(iCur + 1) % 2], pName);
    if (!pFriend)
        return -1;
    switch (iAction)
    {
    case 'I':
        if ((pFriend->dwState & 0x4000000) == 0)
        {
            pX->session.ab[0] = 'E';
            pX->session.ab[1] = 'A';
            pX->session.ab[2] = 'C';
            XOnlineNotificationSetState(0, 1, pX->session, 13, "EA::CrossGame");
            aCopy = *pFriend;
            iResult = XOnlineFriendsGameInvite(0, pX->session, 1, &aCopy);
        }
        break;
    case 'V':
        aCopy = *pFriend;
        iResult = XOnlineFriendsRevokeGameInvite(0, pX->session, 1, &aCopy);
        break;
    case 'R':
        iResult = XOnlineFriendsAnswerGameInvite(0, pFriend, 2);
        if (iResult == 0 || iResult == 1)
            iResult = 0;
        break;
    case 'J':
        if ((pFriend->dwState & 0x8000000) > 0)
            iResult = XOnlineFriendsAnswerGameInvite(0, pFriend, 0);
        break;
    case 'E':
        if ((pFriend->dwState & 0x8000000) > 0)
            iResult = XOnlineFriendsAnswerGameInvite(0, pFriend, 1);
        break;
    case 'N':
        if ((pFriend->dwState & 0x10) > 0)
        {
            iResult = XOnlineFriendsJoinGame(0, pFriend);
            if (iResult >= 0)
                iResult = 0;
        }
        break;
    default:
        BuddyXboxLog(pX, "\n UNKNOWN ACTION TYPE --- NOT DONE \n");
        iResult = -2;
        break;
    }
    BuddyXboxLog(pX, "\n *****Did Action %d:%c  status is: %d \n", iAction, cAction, iResult);
    return iResult;
}

// FUNCTION: 0x00225F10 _BuddyXboxGetName
// the English name of the title iIndex (a title id), narrowed into pOut (iSize bytes); 0, or -1 on failure
int BuddyXboxGetName(BuddyXboxT *pX, int iIndex, void *pUnused, int iSize, char *pOut)
{
    unsigned short awName[101];
    int iResult;
    int i;

    pOut[0] = 0;
    if (pX->hStartupTask && pX->hFriendsTask && iIndex > 0)
    {
        iResult = XOnlineFriendsGetTitleName(iIndex, 1, 100, awName);
        for (i = 0; i < lstrlenW(awName) && i < iSize - 1; i++)
            pOut[i] = (char)awName[i];
        pOut[i] = 0;
        return (iResult >= 0) - 1;
    }
    return -1;
}

// FUNCTION: 0x00225FB0 _BuddyXboxSetHook
void BuddyXboxSetHook(BuddyXboxT *pX, BuddyXboxHookT *pHook, void *pUser)
{
    pX->pHook = pHook;
    pX->pHookUser = pUser;
}

// the index of the friend with pFriend's id in pList, or -1
static __forceinline int BuddyXboxIndexOf(const BuddyXboxListT *pList, const BuddyXboxFriendT *pFriend)
{
    int i;

    for (i = 0; i < pList->iCount; i++)
    {
        if (pList->aFriend[i].qwXuid == pFriend->qwXuid)
            return i;
    }
    return -1;
}

// writes event iEvents of pEvents: the kind ('A', 'C', 'D'), the changed state bits, the friend's state and name
static __forceinline void BuddyXboxPutEvent(BuddyXboxEventT *pEvents, int iEvents, int iType, unsigned int uFlags,
                                            const BuddyXboxFriendT *pFriend)
{
    BuddyXboxFriendT oFriend = *pFriend;
    BuddyXboxEventT *pEvent = &pEvents[iEvents];

    pEvent->iType = iType;
    pEvent->iState = (int)oFriend.dwState;
    pEvent->uFlags = uFlags;
    strncpy(pEvent->szName, oFriend.szName, 16);
}

// hands the collected events on
static __forceinline void BuddyXboxFlushEvents(BuddyXboxT *pX, int iEvents, BuddyXboxListT *pNew)
{
    BuddyXboxNotify(pX, iEvents, pNew, (BuddyXboxEventT *)pX->aEventBuf);
    if (pX->pChange)
        ((void (*)(BuddyXboxT *, int, int, void *, void *))pX->pChange)(pX, iEvents, pX->iState, pX->aEventBuf, pX->pChangeUser);
}

// FUNCTION: 0x00225FD0 _BuddyXboxDiff
// compare the previous friends list with the freshly polled one and write one event per difference into pEvents,
// handing every 25 events to BuddyXboxNotify and the pChange callback
void BuddyXboxDiff(BuddyXboxT *pX, BuddyXboxListT *pPrev, BuddyXboxListT *pNew, void *pOut)
{
    BuddyXboxEventT *pEvents = (BuddyXboxEventT *)pOut;
    int iEvents = 0;
    int i;
    int j;

    for (i = 0; i < pNew->iCount; i++)
    {
        j = BuddyXboxIndexOf(pPrev, &pNew->aFriend[i]);
        if (j == -1)
        {
            BuddyXboxPutEvent(pEvents, iEvents, 'A', pNew->aFriend[i].dwState, &pNew->aFriend[i]);
            iEvents++;
        }
        else if (pPrev->aFriend[j].dwState != pNew->aFriend[i].dwState)
        {
            BuddyXboxPutEvent(pEvents, iEvents, 'C', pPrev->aFriend[j].dwState ^ pNew->aFriend[i].dwState, &pNew->aFriend[i]);
            iEvents++;
        }
        if (iEvents >= 25)
        {
            BuddyXboxFlushEvents(pX, iEvents, pNew);
            iEvents = 0;
        }
    }
    for (i = 0; i < pPrev->iCount; i++)
    {
        j = BuddyXboxIndexOf(pNew, &pPrev->aFriend[i]);
        if (j == -1)
        {
            BuddyXboxPutEvent(pEvents, iEvents, 'D', pPrev->aFriend[i].dwState, &pPrev->aFriend[i]);
            iEvents++;
        }
        if (iEvents >= 25)
        {
            BuddyXboxFlushEvents(pX, iEvents, pNew);
            iEvents = 0;
        }
    }
    if (iEvents != 0)
    {
        BuddyXboxFlushEvents(pX, iEvents, pNew);
    }
}

// per-frame update: a new friends list goes into the older of the two and is compared with the other
// FUNCTION: 0x00226240 _BuddyXboxUpdate
void BuddyXboxUpdate(BuddyXboxT *pX)
{
    BuddyXboxListT *pNew;
    int iResult;

    if (!pX)
        return;
    pNew = &pX->aList[pX->iCur];
    iResult = BuddyXboxPoll(pX, 0, pX->hStartupTask, pX->hFriendsTask, pNew);
    if (iResult == 0)
    {
        pX->iCur = (pX->iCur + 1) % 2;
        BuddyXboxDiff(pX, &pX->aList[pX->iCur], pNew, pX->aEventBuf);
        pX->iState = 1;
    }
    else if (iResult == -2)
    {
        BuddyXboxStop(pX);
    }
    if (pX->hTask55F8)
        XOnlineTaskContinue(pX->hTask55F8);
    BuddyXboxPollMuteList(pX);
}

}   // extern "C"
