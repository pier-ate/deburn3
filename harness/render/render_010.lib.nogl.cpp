// esc333: callees of 0x3AAD0 LightVolumeDrawInstancesLit that were undefined under /FORCE:UNRESOLVED and so
// shared one address (tools/foldaudit.py FOLD/CALL/unres). Non-LTCG bodies with the game's shape:
// - FrustumTest 0x1B23F0 (RenderWare, cdecl, 2 args): a leaf saving EBP/EBX/ESI/EDI;
// - D3DDevice_SetVertexShaderConstantNotInlineFast 0x34F9A0 (ECX, EDX, count on the stack, ret 4): saves
//   ESI/EDI, rep-movsd copy into the constant cache, then the push-buffer path calls out (0x351A20).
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

static DWORD g_r10Const[192 * 4];
static void (*volatile g_r10Kick)();
void D3DFASTCALL D3DDevice_SetVertexShaderConstantNotInlineFast(INT reg, CONST void *data, DWORD count)
{
    memcpy(&g_r10Const[(reg & 0xFF) * 4], data, count * 4);
    g_r10Kick();
}
