// Stand-ins for the callees of src/eaonline/buddyxbox.cpp (non-/GL, opaque calls with distinct bodies).
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "eaonline/buddyxbox.h"

int g_eaSinkBx;

int sprintf(char *pBuf, const char *pFmt, ...) { g_eaSinkBx += (int)(long)pBuf + (int)(long)pFmt + 1; pBuf[0] = 0; return g_eaSinkBx; }          // 0x243215
int vsprintf(char *pBuf, const char *pFmt, va_list args) { g_eaSinkBx += (int)(long)pBuf + (int)(long)pFmt + (int)(long)args + 2; pBuf[0] = 0; return g_eaSinkBx; }   // 0x2446F8
int _stricmp(const char *pA, const char *pB) { g_eaSinkBx += (int)(long)pA + (int)(long)pB + 3; return g_eaSinkBx; }                          // 0x244C51

extern "C" {

char *strncpy(char *pDst, const char *pSrc, size_t uCount) { g_eaSinkBx += (int)(long)pDst + (int)(long)pSrc + (int)uCount + 31; return pDst; }   // 0x243880
int __stdcall XOnlineTaskContinue(int hTask) { g_eaSinkBx += hTask + 5; return g_eaSinkBx; }                                              // 0x31AA80
int __stdcall XOnlineTaskClose(int hTask) { g_eaSinkBx += hTask + 6; return g_eaSinkBx; }                                                 // 0x31AA8B
int __stdcall XOnlineTitleIdIsSameTitle(unsigned int dwTitleId) { g_eaSinkBx += (int)dwTitleId + 7; return g_eaSinkBx; }
int __stdcall XOnlineNotificationSetState(int iUser, int iFlags, BuddyXboxSessionT session, int iLen, const char *pData)
{
    g_eaSinkBx += iUser + iFlags + session.ab[0] + iLen + (int)(long)pData + 8;
    return g_eaSinkBx;
}
int __stdcall XOnlineFriendsStartup(int iUser, int *phTask) { g_eaSinkBx += iUser + (int)(long)phTask + 9; return g_eaSinkBx; }
int __stdcall XOnlineFriendsEnumerate(int iA, int iB, int *phTask) { g_eaSinkBx += iA + iB + (int)(long)phTask + 10; return g_eaSinkBx; }
int __stdcall XOnlineFriendsEnumerateFinish(int hTask) { g_eaSinkBx += hTask + 11; return g_eaSinkBx; }
int __stdcall XOnlineFriendsGetLatest(int iUser, int iCount, BuddyXboxFriendT *pFriends)
{
    g_eaSinkBx += iUser + iCount + (int)(long)pFriends + 12;
    return g_eaSinkBx;
}
int __stdcall XOnlineFriendsGetTitleName(int iIndex, int iA, int iB, unsigned short *pBuf)
{
    g_eaSinkBx += iIndex + iA + iB + (int)(long)pBuf + 13;
    pBuf[0] = 0;
    return g_eaSinkBx;
}
int __stdcall XOnlineFriendsRemove(int iUser, BuddyXboxFriendT *pFriend) { g_eaSinkBx += iUser + (int)(long)pFriend + 14; return g_eaSinkBx; }
int __stdcall XOnlineFriendsRequestByName(int iUser, const char *pName, int iA, int *phTask)
{
    g_eaSinkBx += iUser + (int)(long)pName + iA + (int)(long)phTask + 15;
    *phTask = g_eaSinkBx;
    return g_eaSinkBx;
}
int __stdcall XOnlineFriendsGameInvite(int iUser, BuddyXboxSessionT session, int iCount, BuddyXboxFriendT *pFriends)
{
    g_eaSinkBx += iUser + session.ab[1] + iCount + (int)(long)pFriends + 16;
    return g_eaSinkBx;
}
int __stdcall XOnlineFriendsRevokeGameInvite(int iUser, BuddyXboxSessionT session, int iCount, BuddyXboxFriendT *pFriends)
{
    g_eaSinkBx += iUser + session.ab[2] + iCount + (int)(long)pFriends + 17;
    return g_eaSinkBx;
}
int __stdcall XOnlineFriendsAnswerRequest(int iUser, BuddyXboxFriendT *pFriend, int iAnswer) { g_eaSinkBx += iUser + (int)(long)pFriend + iAnswer + 18; return g_eaSinkBx; }
int __stdcall XOnlineFriendsAnswerGameInvite(int iUser, BuddyXboxFriendT *pFriend, int iAnswer) { g_eaSinkBx += iUser + (int)(long)pFriend + iAnswer + 19; return g_eaSinkBx; }
int __stdcall XOnlineFriendsJoinGame(int iUser, BuddyXboxFriendT *pFriend) { g_eaSinkBx += iUser + (int)(long)pFriend + 20; return g_eaSinkBx; }
int __stdcall XOnlineMutelistGet(int iA, int iB, int iC, int *phTask, BuddyXboxMutedT *pEnum, int *pCount)
{
    g_eaSinkBx += iA + iB + iC + (int)(long)phTask + (int)(long)pEnum + (int)(long)pCount + 21;
    return g_eaSinkBx;
}
int __stdcall XOnlineMutelistAdd(int iUser, BuddyXboxXuidT xuid) { g_eaSinkBx += iUser + (int)xuid.a + 22; return g_eaSinkBx; }
int __stdcall lstrlenW(const unsigned short *pStr) { g_eaSinkBx += (int)(long)pStr + 23; return g_eaSinkBx; }

}
