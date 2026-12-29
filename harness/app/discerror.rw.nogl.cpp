// Non-LTCG stand-ins (RenderWare / XHV wrapper, cdecl) called by InitPadsFilesAndSound 0x21790.
static const void *volatile g_rwsink;
static volatile int g_rwint;

// esc330: the two stored into one sink had identical bodies and the linker folded them to one address
// (tools/foldaudit.py FOLD/CALL/icf); the game stores to 0x41B404 / 0x41B408, so two sinks.
static const void *volatile g_rwUpdate, *volatile g_rwCancel;
extern "C" void RwFileFunc_1F56A0(void *update) { g_rwUpdate = update; }  // 0x1F56A0
extern "C" void RwFileFunc_1F56B0(void *cancel) { g_rwCancel = cancel; }  // 0x1F56B0
extern "C" char *strncpy(char *d, const char *s, unsigned int n) { g_rwsink = s; g_rwsink = d; g_rwint = n; return d; }
extern "C" void VoipSetEffects(int a, int b, int c) { g_rwint = a + b + c; }  // 0x2423E0
