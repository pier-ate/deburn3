// Stand-ins for the callees of src/eaonline/dirtynetxbox.cpp (non-/GL, opaque calls; distinct bodies).
int g_eaSinkNet;

extern "C" {

int __stdcall XOnlineTaskClose(void *pXnDns) { g_eaSinkNet += (int)(long)pXnDns + 3; return g_eaSinkNet; }
void OnlineFree(void *pMem) { g_eaSinkNet += (int)(long)pMem + 4; }
void *DirtyMemAlloc(int iSize) { g_eaSinkNet += iSize + 5; return &g_eaSinkNet; }                  // 0x1B9070
void __stdcall XNetFn_3392B4(void *pAddr) { g_eaSinkNet += (int)(long)pAddr + 6; }                  // 0x3392B4
void SocketFn_2206A0(void *pDst, int iSize, int iValue) { g_eaSinkNet += (int)(long)pDst + iSize + iValue + 7; }   // 0x2206A0

}
