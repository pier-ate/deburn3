// Stand-ins for the data of src/eaonline/cryptarc4.cpp (non-/GL; the tables are read-only game data the harness masks).
extern "C" {

int g_eaSinkArc4;
void *DirtyMemAlloc(int iSize) { g_eaSinkArc4 += iSize + 1; return &g_eaSinkArc4; }   // 0x1B9070
void DirtyMemFree(void *pMem) { g_eaSinkArc4 += (int)(long)pMem + 2; }               // 0x1B9050

extern const unsigned int g_auArc4Crc[256];
const unsigned int g_auArc4Crc[256] = { 0, 0x77073096, 0xEE0E612C };
extern const unsigned char g_aCharMapSigned[256];
const unsigned char g_aCharMapSigned[256] = { 0, 1, 2, 3 };

}
