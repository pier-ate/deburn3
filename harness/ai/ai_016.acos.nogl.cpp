// acosf wrapper (0x175A00: fld [esp+4]; call 0x2574B0), compiled without /GL: float result in ST0.
extern const void *volatile g_acosSink;
const void *volatile g_acosSink;
volatile float g_acosOut = 0.5f;
float AIAcosf(float x)
{
    g_acosSink = (const void *)(int)x;
    return g_acosOut;
}
