// Non-LTCG stand-ins (RenderWare / XHV wrapper, cdecl) called by WaitDiscReady 0x21790.
static const void *volatile g_rwsink;
static volatile int g_rwint;

extern "C" void RwFileFunc_1F56A0(void *update) { g_rwsink = update; }  // 0x1F56A0
extern "C" void RwFileFunc_1F56B0(void *cancel) { g_rwsink = cancel; }  // 0x1F56B0
extern "C" char *strncpy(char *d, const char *s, unsigned int n) { g_rwsink = s; g_rwsink = d; g_rwint = n; return d; }
extern "C" void XVoiceFunc_2423E0(int a, int b, int c) { g_rwint = a + b + c; }  // 0x2423E0
