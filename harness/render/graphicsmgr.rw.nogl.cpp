// Non-LTCG stand-ins for the RenderWare engine start-up calls and the XDK video queries used by
// CGraphicsManager::OpenRenderWare (0x3D690): opaque, pointers escape, scratch registers clobbered.
static void (*volatile g_gmFp)();
static const void *volatile g_gmEsc[4];
static volatile int g_gmR;

extern "C" {
int  RwEngineInit(void *a, unsigned b, unsigned c) { g_gmEsc[0] = a; g_gmFp(); return g_gmR + b + c; }
void RwEngineFunc_1DD310(int a) { g_gmR = a; g_gmFp(); }
void RwEngineFunc_1ED200() { g_gmFp(); }
int  RwEngineOpen(void *p) { g_gmEsc[1] = p; g_gmFp(); return g_gmR; }
int  RwEngineFunc_1DB150(void *p) { g_gmEsc[2] = p; g_gmFp(); return g_gmR + 1; }
int  RwEngineStart() { g_gmFp(); return g_gmR + 2; }
void RwEngineFunc_1DADC0() { g_gmFp(); g_gmR = 3; }
void RwEngineFunc_1DAE20() { g_gmFp(); g_gmR = 4; }
unsigned long __stdcall XGetVideoStandard() { g_gmFp(); return g_gmR; }
unsigned long __stdcall XGetVideoFlags() { g_gmFp(); return g_gmR + 5; }
unsigned long __stdcall XGetAVPack() { g_gmFp(); return g_gmR + 6; }
// xapilib's default allocator, reached from d3d8ltcg's inlined CreateTexture (0x3D890).
void *__stdcall XMemAlloc(unsigned long size, unsigned long attr) { g_gmFp(); return (void *)(g_gmR + size + attr); }
void __stdcall XMemFree(void *p, unsigned long attr) { g_gmEsc[3] = p; g_gmR = attr; g_gmFp(); }
}
