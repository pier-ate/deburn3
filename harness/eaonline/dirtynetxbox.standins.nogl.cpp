// Stand-ins for the callees of src/eaonline/dirtynetxbox.cpp (non-/GL, opaque calls; distinct bodies).
int g_eaSinkNet;

extern "C" {

int __stdcall XOnlineTaskClose(void *pXnDns) { g_eaSinkNet += (int)(long)pXnDns + 3; return g_eaSinkNet; }
void OnlineFree(void *pMem) { g_eaSinkNet += (int)(long)pMem + 4; }

void SocketAddrToText(void *pAddr, char *pText, int iLen) { g_eaSinkNet += ((unsigned char *)pAddr)[4] + pText[0] + iLen + 1; }
void SocketTextToAddr(void *pAddr, const char *pText) { ((unsigned char *)pAddr)[4] = (unsigned char)(pText[0] + 2); ((unsigned char *)pAddr)[7] = 3; g_eaSinkNet += 2; }

}
