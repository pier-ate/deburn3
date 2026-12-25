// esc333: callees of 0x3AAD0 LightVolumeDrawInstancesLit that were undefined under /FORCE:UNRESOLVED and so
// shared one address (tools/foldaudit.py FOLD/CALL/unres). Non-LTCG bodies with the game's shape:
// - FrustumTest 0x1B23F0 (RenderWare, cdecl, 2 args): a leaf saving EBP/EBX/ESI/EDI.
// (b4x: SetVertexShaderConstantNotInlineFast 0x34F9A0 comes from d3d8ltcg.lib now.)
#include <xtl.h>

struct R10Plane { float x, y, z, w; };
int FrustumTest(void *frustum, const void *corners)
{
    const R10Plane *p = (const R10Plane *)frustum;
    const float *c = (const float *)corners;
    for (int i = 0; i < 6; i++, p++)
    {
        int out = 0;
        for (int k = 0; k < 8; k++)
            if (p->x * c[k * 4] + p->y * c[k * 4 + 1] + p->z * c[k * 4 + 2] + p->w < 0.0f)
                out++;
        if (out == 8)
            return 0;
    }
    return 1;
}
