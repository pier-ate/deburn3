// 0x1F7A90 AudioCreateListenerObj / 0x20A1F0 AudioAttachEffects (RenderWare audio, outside LTCG, cdecl):
// called by CSoundMgr::InitEngine 0x1CA350 (esc106: moved here from the driver, where /GL let LTCG see
// their bodies; recipe 8, non-LTCG stubs are compiled without /GL).
struct SListenerObj;
extern "C" void *volatile g_listenerSink[3];
void *volatile g_listenerSink[3];
extern "C" SListenerObj *AudioCreateListenerObj(int a, int b, int c)
{
    g_listenerSink[0] = (void *)(a + b + c);
    return (SListenerObj *)g_listenerSink[2];
}
extern "C" void AudioAttachEffects(void *effects, SListenerObj *l)
{
    g_listenerSink[1] = effects;
    g_listenerSink[2] = l;
}
