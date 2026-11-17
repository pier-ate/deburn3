// esc690 (libleaf rows): the call-free RenderWare audio / online leaves of audioengine.drv.cpp, compiled
// without /GL so LTCG cannot read what they keep (esc689 rule 1; RenderWare is outside LTCG). Neutral for this
// TU's scores (73/80 before and after): the old "leaf, keeps ECX/EDX" /GL bodies were not what the matches
// depended on.
static void *volatile g_rlEsc;
static volatile int g_rlSink;
static volatile float g_rlGain;
static volatile float g_rlF;
struct SOnlineMemHooks;
static char g_rlHooks[64];
extern "C" {
float RwSoundGetGain(void *h) { g_rlEsc = h; return g_rlGain; }     // 0x20BCD0
int RwSoundGetPosition(void *h) { g_rlEsc = h; return g_rlSink; }   // 0x20BDB0
SOnlineMemHooks *GetOnlineMemHooks() { return (SOnlineMemHooks *)g_rlHooks; }
void RwSoundSetPan(int h, float v) { g_rlSink = h; g_rlF = v; }     // 0x20C290
void RwSoundSetLooped(int h, int v) { g_rlSink = h; g_rlSink = v; } // 0x20BDC0
}
