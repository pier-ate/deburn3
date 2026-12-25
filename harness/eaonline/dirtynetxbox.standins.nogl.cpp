// Stand-ins for the callees of src/eaonline/dirtynetxbox.cpp (non-/GL, opaque calls; distinct bodies).
int g_eaSinkNet;

extern "C" {

int __stdcall XOnlineTaskClose(void *pXnDns) { g_eaSinkNet += (int)(long)pXnDns + 3; return g_eaSinkNet; }
void OnlineFree(void *pMem) { g_eaSinkNet += (int)(long)pMem + 4; }
void *DirtyMemAlloc(int iSize) { g_eaSinkNet += iSize + 5; return &g_eaSinkNet; }                  // 0x1B9070
void __stdcall XNetUnregisterKey(void *pAddr) { g_eaSinkNet += (int)(long)pAddr + 6; }                  // 0x3392B4
int BuddyHexParse(__int64 *pValue, unsigned int uLength, const unsigned char *pText) { g_eaSinkNet += (int)(long)pValue + (int)uLength + (int)(long)pText + 7; return 0; }   // 0x2206A0

struct XnS3 { unsigned int a[3]; };
int __stdcall XOnlineTaskContinue(int hTask) { g_eaSinkNet += hTask + 8; return g_eaSinkNet; }
int __stdcall XOnlineGetUserSession(int iA, XnS3 user, int iB, void *pTask, void *pLookup) { g_eaSinkNet += iA + user.a[0] + iB + (int)(long)pTask + (int)(long)pLookup + 9; return g_eaSinkNet; }   // 0x31AB16
int __stdcall XOnlineGetSession(void *pAddr, void *pKid, void *pKey) { g_eaSinkNet += (int)(long)pAddr + (int)(long)pKid + (int)(long)pKey + 10; return g_eaSinkNet; }
int __stdcall XNetRegisterKey(void *pKid, void *pKey) { g_eaSinkNet += (int)(long)pKid + (int)(long)pKey + 11; return g_eaSinkNet; }
int __stdcall XNetXnAddrToInAddr(void *pAddr, void *pKid, unsigned int *pIn) { g_eaSinkNet += (int)(long)pAddr + (int)(long)pKid + 12; *pIn = g_eaSinkNet; return g_eaSinkNet; }
unsigned int SocketHtonl(unsigned int uAddr) { g_eaSinkNet += uAddr + 14; return g_eaSinkNet; }   // 0x214BF0 (dirtynet.cpp, p4x)
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize) { g_eaSinkNet += uSelect + iBufSize + (int)(long)pBuf + 13; return g_eaSinkNet; }

}
