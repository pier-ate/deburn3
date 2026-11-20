// Non-LTCG stand-in for RenderWare's 0x1D7D50 (cdecl, outside the LTCG part): DrawScrapes 0x453F0 calls it.
static void (*volatile g_drawFp)();
int g_scrapeDrawSink;

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_scrapeDrawSink = mode + b + a + size;
    g_drawFp();
}
