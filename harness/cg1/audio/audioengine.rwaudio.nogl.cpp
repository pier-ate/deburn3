// 0x1F6C40 (RenderWare audio, outside LTCG, cdecl): called by CSoundBankList::Init 0x1C9B30 (m15).
extern "C" void *volatile g_rwAudio1F6C40Sink;
void *volatile g_rwAudio1F6C40Sink;
extern "C" void *RwaWaveDictReadCreate(void *arg)
{
    void *r = g_rwAudio1F6C40Sink;
    g_rwAudio1F6C40Sink = arg;
    return r;
}
