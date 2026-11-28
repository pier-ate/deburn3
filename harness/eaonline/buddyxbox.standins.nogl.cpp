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

void BuddyXboxDiff(BuddyXboxT *pX, BuddyXboxListT *pNew, BuddyXboxListT *pOld, void *pOut)                                              // 0x225FD0
{
    g_eaSinkBx += (int)(long)pX + (int)(long)pNew + (int)(long)pOld + (int)(long)pOut + 4;
}
int __stdcall XOnlineTaskContinue(int hTask) { g_eaSinkBx += hTask + 5; return g_eaSinkBx; }                                              // 0x31AA80
int __stdcall XOnlineTaskClose(int hTask) { g_eaSinkBx += hTask + 6; return g_eaSinkBx; }                                                 // 0x31AA8B
int __stdcall XOnlineFn31AADC(unsigned int dwTitleId) { g_eaSinkBx += (int)dwTitleId + 7; return g_eaSinkBx; }
int __stdcall XOnlineNotificationSetState(int iUser, int iFlags, BuddyXboxSessionT session, int iLen, const char *pData)
{
    g_eaSinkBx += iUser + iFlags + session.ab[0] + iLen + (int)(long)pData + 8;
    return g_eaSinkBx;
}
int __stdcall XOnlineFn31AB43(int iUser, int *phTask) { g_eaSinkBx += iUser + (int)(long)phTask + 9; return g_eaSinkBx; }
int __stdcall XOnlineFn31AB4E(int iA, int iB, int *phTask) { g_eaSinkBx += iA + iB + (int)(long)phTask + 10; return g_eaSinkBx; }
int __stdcall XOnlineFn31AB59(int hTask) { g_eaSinkBx += hTask + 11; return g_eaSinkBx; }
int __stdcall XOnlineFriendsGetLatest(int iUser, int iCount, BuddyXboxFriendT *pFriends)
{
    g_eaSinkBx += iUser + iCount + (int)(long)pFriends + 12;
    return g_eaSinkBx;
}
int __stdcall XOnlineFn31AB6F(int iIndex, int iA, int iB, unsigned short *pBuf)
{
    g_eaSinkBx += iIndex + iA + iB + (int)(long)pBuf + 13;
    pBuf[0] = 0;
    return g_eaSinkBx;
}
int __stdcall XOnlineFriendsRemove(int iUser, BuddyXboxFriendT *pFriend) { g_eaSinkBx += iUser + (int)(long)pFriend + 14; return g_eaSinkBx; }
int __stdcall XOnlineFn31AB85(int iUser, const char *pName, int iA, int *phTask)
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
int __stdcall XOnlineFriendsGameInviteRevoke(int iUser, BuddyXboxSessionT session, int iCount, BuddyXboxFriendT *pFriends)
{
    g_eaSinkBx += iUser + session.ab[2] + iCount + (int)(long)pFriends + 17;
    return g_eaSinkBx;
}
int __stdcall XOnlineFn31ABD2(int iUser, BuddyXboxFriendT *pFriend, int iAnswer) { g_eaSinkBx += iUser + (int)(long)pFriend + iAnswer + 18; return g_eaSinkBx; }
int __stdcall XOnlineFn31ABDD(int iUser, BuddyXboxFriendT *pFriend, int iAnswer) { g_eaSinkBx += iUser + (int)(long)pFriend + iAnswer + 19; return g_eaSinkBx; }
int __stdcall XOnlineFn31ABE8(int iUser, BuddyXboxFriendT *pFriend) { g_eaSinkBx += iUser + (int)(long)pFriend + 20; return g_eaSinkBx; }
int __stdcall XOnlineFn31ABFE(int iA, int iB, int iC, int *phTask, BuddyXboxEnumT *pEnum, int *pCount)
{
    g_eaSinkBx += iA + iB + iC + (int)(long)phTask + (int)(long)pEnum + (int)(long)pCount + 21;
    return g_eaSinkBx;
}
int __stdcall XOnlineFriendsRequest(int iUser, BuddyXboxXuidT xuid) { g_eaSinkBx += iUser + (int)xuid.a + 22; return g_eaSinkBx; }
int __stdcall lstrlenW(const unsigned short *pStr) { g_eaSinkBx += (int)(long)pStr + 23; return g_eaSinkBx; }

}
