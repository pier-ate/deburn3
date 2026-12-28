// EA online SDK: BuddyXbox, the Xbox Live friends wrapper under the buddy client (0x2256C0-0x2262E0).
// The XOnline functions are the friends API of the Xbox SDK (0x31AAxx-0x31ACxx, all __stdcall).
#ifndef EAONLINE_BUDDYXBOX_H
#define EAONLINE_BUDDYXBOX_H

#ifdef __cplusplus
extern "C" {
#endif

#define BUDDYXBOX_MAX_FRIENDS 100
#define BUDDYXBOX_MAX_ENUM    250

// one friend record (0x56 bytes, 2-byte packed like XONLINE_FRIEND)
#pragma pack(push, 2)
typedef struct BuddyXboxFriendT
{
    unsigned __int64 qwXuid;        // +0x00
    unsigned int dwUserFlags;       // +0x08
    char szName[16];                // +0x0C gamertag
    unsigned int dwState;           // +0x1C XONLINE_FRIENDSTATE_FLAG_*: 1 online, 0x10 can be joined, 0x4000000 we invited him,
                                    // 0x8000000 he invited us, 0x10000000 accepted, 0x20000000 declined, 0x40000000 we asked him
    char aUnk20[0x30 - 0x20];
    unsigned int dwTitleId;         // +0x30 the title he plays
    char aUnk34[0x56 - 0x34];
} BuddyXboxFriendT;
#pragma pack(pop)

// a snapshot of the friends list: count + 100 records = 0x219C bytes
#pragma pack(push, 2)
typedef struct BuddyXboxListT
{
    int iCount;                     // +0x00
    BuddyXboxFriendT aFriend[BUDDYXBOX_MAX_FRIENDS];    // +0x04
} BuddyXboxListT;
#pragma pack(pop)

// an entry of the change list BuddyXboxDiff (0x225FD0) hands to BuddyXboxNotify (0x1C bytes)
typedef struct BuddyXboxEventT
{
    char szName[16];                // +0x00
    int iType;                      // +0x10 'A' = new friend, 'C' = his state changed, 'D' = no friend any more
    int iUnk14;                     // +0x14 the friend's state (BuddyXboxFriendT::dwState)
    unsigned int uFlags;            // +0x18 the state bits that changed ('A', 'D': all of the state)
} BuddyXboxEventT;

// one user of the mute list of Xbox Live (XONLINE_MUTELISTUSER, 0x10 bytes)
#pragma pack(push, 4)
typedef struct BuddyXboxEnumT
{
    unsigned __int64 qwXuid;        // +0x00
    int aUnk08[2];
} BuddyXboxEnumT;
#pragma pack(pop)

typedef struct BuddyXboxSessionT   // XNKID, passed by value
{
    unsigned char ab[8];
} BuddyXboxSessionT;

typedef struct BuddyXboxXuidT      // XUID, passed by value (12 bytes)
{
    unsigned int a, b, c;
} BuddyXboxXuidT;

struct BuddyXboxT;

typedef void (BuddyXboxLogT)(void *pUser, const char *pText);                                       // +0x4638
typedef void (BuddyXboxHookT)(struct BuddyXboxT *pX, const char *pName, int iFlag, unsigned int uState, unsigned int uTitle, void *pUser);  // +0x463C
typedef void (BuddyXboxNotifyT)(struct BuddyXboxT *pX, const char *pText, void *pUser);              // +0x4644

typedef struct BuddyXboxT
{
    void *(*pAlloc)(int iSize);     // +0x00
    void (*pFree)(void *pMem);      // +0x04
    int iState;                     // +0x08 1 once the first list has been compared (or after a reset): changes are news to the server
    int hTask0C;                    // +0x0C XOnlineFriendsStartup's task
    int hTask10;                    // +0x10 XOnlineFriendsEnumerate's task
    int hEnum;                      // +0x14 XOnlineMutelistGet's task
    int iCur;                       // +0x18 index of the older list, which the next poll fills; the other one is up to date
    BuddyXboxListT aList[2];        // +0x1C double buffered friends lists
    char aBuf4354[0x462C - 0x4354]; // +0x4354 change list scratch (26 BuddyXboxEventT)
    void *pUser462C;                // +0x462C
    void *pCallback4630;            // +0x4630 told of every change (BuddyClientXboxFriends 0x21E8C0)
    void *pLogUser;                 // +0x4634
    BuddyXboxLogT *pLog;            // +0x4638
    BuddyXboxHookT *pHook;          // +0x463C a friend who accepted our invite came online in this title
    void *pHookUser;                // +0x4640
    BuddyXboxNotifyT *pNotify;      // +0x4644 gets the ids of the mute list as text
    void *pNotifyUser;              // +0x4648
    BuddyXboxSessionT session;      // +0x464C
    BuddyXboxEnumT aEnum[BUDDYXBOX_MAX_ENUM];  // +0x4654 the mute list
    int iEnumCount;                 // +0x55F4
    int hTask55F8;                  // +0x55F8 another task; nothing in the game starts it
} BuddyXboxT;                       // 0x55FC

BuddyXboxT *BuddyXboxNew(void *(*pAlloc)(int), void (*pFree)(void *));                // 0x225B20
void BuddyXboxDelete(BuddyXboxT *pX);                                                 // 0x225B60
int  BuddyXboxSetup(BuddyXboxT *pX, int iUnused, void *pCallback, void *pUser);       // 0x225A80
int  BuddyXboxStart(BuddyXboxT *pX);                                                  // 0x2259F0
int  BuddyXboxStartTail(BuddyXboxT *pX);                                              // 0x225AB0
int  BuddyXboxReset(BuddyXboxT *pX);                                                  // 0x225AC0
int  BuddyXboxStop(BuddyXboxT *pX);                                                   // 0x225980
void BuddyXboxSetNotify(BuddyXboxT *pX, BuddyXboxNotifyT *pNotify, void *pUser);      // 0x225B00
void BuddyXboxSetHook(BuddyXboxT *pX, BuddyXboxHookT *pHook, void *pUser);            // 0x225FB0
int  BuddyXboxSetCb(BuddyXboxT *pX, const char *pName, int iAction);                  // 0x225BD0
int  BuddyXboxCommand(BuddyXboxT *pX, const char *pName, int iAction);                // 0x225D20
int  BuddyXboxGetName(BuddyXboxT *pX, int iIndex, void *pUnused, int iSize, char *pOut);   // 0x225F10
void BuddyXboxUpdate(BuddyXboxT *pX);                                                 // 0x226240

// internal
BuddyXboxFriendT *BuddyXboxFind(BuddyXboxListT *pList, const char *pName);            // 0x225710
int  BuddyXboxPoll(BuddyXboxT *pX, int iUser, int hTask, int hFriends, BuddyXboxListT *pList);   // 0x225760
void BuddyXboxNotify(BuddyXboxT *pX, int iCount, BuddyXboxListT *pList, BuddyXboxEventT *pEvents);   // 0x225830
void BuddyXboxClose(BuddyXboxT *pX);                                                  // 0x2258E0
int  BuddyXboxRequest(BuddyXboxT *pX, const char *pName);                             // 0x225B80
void BuddyXboxDiff(BuddyXboxT *pX, BuddyXboxListT *pNew, BuddyXboxListT *pOld, void *pOut);   // 0x225FD0 (really the older list first, then the new one)

// XDK imports
int __stdcall XOnlineTaskContinue(int hTask);                                         // 0x31AA80
int __stdcall XOnlineTaskClose(int hTask);                                            // 0x31AA8B
int __stdcall XOnlineTitleIdIsSameTitle(unsigned int dwTitleId);                                // 0x31AADC
int __stdcall XOnlineNotificationSetState(int iUser, int iFlags, BuddyXboxSessionT session, int iLen, const char *pData);   // 0x31AAE7
int __stdcall XOnlineFriendsStartup(int iUser, int *phTask);                                // 0x31AB43
int __stdcall XOnlineFriendsEnumerate(int iA, int iB, int *phTask);                           // 0x31AB4E
int __stdcall XOnlineFriendsEnumerateFinish(int hTask);                                             // 0x31AB59
int __stdcall XOnlineFriendsGetLatest(int iUser, int iCount, BuddyXboxFriendT *pFriends);   // 0x31AB64
int __stdcall XOnlineFriendsGetTitleName(int iIndex, int iA, int iB, unsigned short *pBuf);      // 0x31AB6F
int __stdcall XOnlineFriendsRemove(int iUser, BuddyXboxFriendT *pFriend);             // 0x31AB7A
int __stdcall XOnlineFriendsRequestByName(int iUser, const char *pName, int iA, int *phTask);     // 0x31AB85
int __stdcall XOnlineFriendsGameInvite(int iUser, BuddyXboxSessionT session, int iCount, BuddyXboxFriendT *pFriends);   // 0x31AB90
int __stdcall XOnlineFriendsRevokeGameInvite(int iUser, BuddyXboxSessionT session, int iCount, BuddyXboxFriendT *pFriends);   // 0x31ABB1
int __stdcall XOnlineFriendsAnswerRequest(int iUser, BuddyXboxFriendT *pFriend, int iAnswer);     // 0x31ABD2
int __stdcall XOnlineFriendsAnswerGameInvite(int iUser, BuddyXboxFriendT *pFriend, int iAnswer);     // 0x31ABDD
int __stdcall XOnlineFriendsJoinGame(int iUser, BuddyXboxFriendT *pFriend);                  // 0x31ABE8
int __stdcall XOnlineMutelistGet(int iA, int iB, int iC, int *phTask, BuddyXboxEnumT *pEnum, int *pCount);   // 0x31ABFE
int __stdcall XOnlineMutelistAdd(int iUser, BuddyXboxXuidT xuid);                  // 0x31AC0D
int __stdcall lstrlenW(const unsigned short *pStr);                                   // 0x1D3378

#ifdef __cplusplus
}
#endif

#endif
