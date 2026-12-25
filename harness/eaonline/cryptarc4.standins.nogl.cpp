// Stand-ins for the callees of src/eaonline/cryptarc4.cpp (non-/GL).
extern "C" {

int g_eaSinkArc4;
void *DirtyMemAlloc(int iSize) { g_eaSinkArc4 += iSize + 1; return &g_eaSinkArc4; }   // 0x1B9070
void DirtyMemFree(void *pMem) { g_eaSinkArc4 += (int)(long)pMem + 2; }               // 0x1B9050

}
