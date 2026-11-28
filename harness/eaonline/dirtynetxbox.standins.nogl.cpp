// Stand-ins for the callees of src/eaonline/dirtynetxbox.cpp (non-/GL, opaque calls; distinct bodies).
int g_eaSinkNet;

extern "C" {

int __stdcall XOnlineTaskClose(void *pXnDns) { g_eaSinkNet += (int)(long)pXnDns + 3; return g_eaSinkNet; }
void OnlineFree(void *pMem) { g_eaSinkNet += (int)(long)pMem + 4; }
void *DirtyMemAlloc(int iSize) { g_eaSinkNet += iSize + 5; return &g_eaSinkNet; }                  // 0x1B9070
void __stdcall XNetFn_3392B4(void *pAddr) { g_eaSinkNet += (int)(long)pAddr + 6; }                  // 0x3392B4
void SocketFn_2206A0(void *pDst, int iSize, int iValue) { g_eaSinkNet += (int)(long)pDst + iSize + iValue + 7; }   // 0x2206A0

struct XnS3 { unsigned int a[3]; };
int __stdcall XOnlineTaskContinue(int hTask) { g_eaSinkNet += hTask + 8; return g_eaSinkNet; }
int __stdcall XOnlineGetUserSession(int iA, XnS3 user, int iB, void *pTask, void *pLookup) { g_eaSinkNet += iA + user.a[0] + iB + (int)(long)pTask + (int)(long)pLookup + 9; return g_eaSinkNet; }   // 0x31AB16
int __stdcall XNetFn_31AB0B(void *pAddr, void *pKid, void *pKey) { g_eaSinkNet += (int)(long)pAddr + (int)(long)pKid + (int)(long)pKey + 10; return g_eaSinkNet; }
int __stdcall XNetFn_3392A9(void *pKid, void *pKey) { g_eaSinkNet += (int)(long)pKid + (int)(long)pKey + 11; return g_eaSinkNet; }
int __stdcall XNetXnAddrToInAddr(void *pAddr, void *pKid, unsigned int *pIn) { g_eaSinkNet += (int)(long)pAddr + (int)(long)pKid + 12; *pIn = g_eaSinkNet; return g_eaSinkNet; }
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize) { g_eaSinkNet += uSelect + iBufSize + (int)(long)pBuf + 13; return g_eaSinkNet; }

}
