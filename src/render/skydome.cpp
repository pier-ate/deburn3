// The sky dome: 0x32020 builds its 33 x 8 vertices and their indices, 0x32580 draws it around the camera. Its first
// texture is drawn by the game itself, into a render target of its own (0x4A1D04).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include <xtl.h>
#include "rw/rwcore.h"
#include "core/vec4.h"
#include "render/graphicsmgr.h"
#include <xgmath.h>
#include <string.h>
#include "core/maths.h"
#include "core/conv.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename or move them alone.
#include "world/skytexture.h"           // krSkyDomeStart 0x004D7058, krSkyTop 0x004D9154, krMirrorV0 0x004D9164, krLowerSkyV1 0x004D9168
const float krDomeUpperSide = 1.0f;                                     // the upper half of the dome, and the lower one, which is mirrored
const float krDomeLowerSide = -1.0f;

const float krDomeRingRowSpacing = krTwoPi / 24.0f;                     // 0x004D9174 0.261799 from one point of a ring to the next one above it: six steps from the rim to the top
const float krRingRimStep = krTwoPi / 32.0f;                            // 0x004D916C 0.19635 from one ring to the next, round the dome

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Where the code below has the same values, it must keep them as numbers.
inline float UnplacedConstants64(float r) { return r * krDomeUpperSide + r * krDomeLowerSide; }

extern D3DSurface *g_effectTarget;              // 0x004A1D04
extern D3DSurface *g_effectSavedTarget;         // 0x004A1D08
extern D3DSurface *g_effectSavedDepth;          // 0x004A1D0C
extern D3DVertexBuffer *g_effectVB;             // 0x004A1CF8 the dome's vertices
extern int          g_skyDomeUpperIndexData;            // 0x004A1CFC the dome's indices
int g_skyBackdropTex;                                        // 0x0045BC10 the sky's textures: world/environment.cpp sets all three
int g_skyCubeTex;                                            // 0x0045D118
int g_skyViewTex;                                            // 0x0045D11C
extern "C" void LightDraw(int a, int b, int c);   // 0x001D7D10 (RW draw, cdecl; world/entitymgr.cpp)


// One vertex of the sky dome (0x20 bytes; the second texture coordinate set is only filled for pass 1).
struct SDomeVert
{
    float    x, y, z;
    unsigned diffuse;
    float    u, v, u2, v2;
    SDomeVert() {}                                      // must stay: it decides where the array lies in memory
};
extern SDomeVert g_domeVerts[33 * 8 - 1];       // 0x004D7060 (33 rings of 8 without the last vertex, which is not uploaded)
extern int   g_skyDomeLowerIndexData;                  // 0x004A1D00 (second index buffer pointer)
char g_skyDomeUpperIndices[2688];                            // 0x0045BC18 (0x540 indices of two bytes)
char g_skyDomeLowerIndices[2688];                            // 0x0045C698
char g_unknown45BB90[0x80];                                  // 0x0045BB90 nothing touches it (it can also be carmeshdraw.cpp's)
int g_skyDomeIndexCount;                                     // 0x0045D120
int g_45D124;                                                // 0x0045D124 only cleared, by CB3World::Construct


// FUNCTION: 0x00032020
// Builds one half of the sky dome (pass 0: the lower one, mirrored by k; pass 1: the upper one): 33 rings of 8 vertices
// into the locked vertex buffer, and 1344 indices into the index memory. The angle round the dome gives u, the height v.
// Nothing draws the lower half: only this function reads g_skyDomeLowerIndexData.
// The array has no place for the last vertex, the top of the last ring. The loop writes it all the same, over krSkyTop, which is not
// read again after the second call; and the last triangle takes the first vertex of the lower half for it. That is not seen, because
// the triangle then lies in a plane through the camera.
// Must stay: the vertices as one flat array with one running index, the order of the stores, and the sine, the cosine
// and u written out at each use (the compiler computes them once).
void BuildSkyDome(int pass)
{
    float vRange, k, vLo;                           // vRange: first the high end of v, then the length of v's range (must stay one variable)
    int vbOffset;
    int base;
    unsigned short *indexDest;
    CONV_STACK(pass);
    // The dome's sizes and factors. They must stay named: as literals they change the index loops.
    float pi = 3.1415927f;
    float toTurn = 1.0f / (2.0f * pi);              // the angle round the dome as 0..1
    float toQuarter = 2.0f / pi;                    // the angle up from the rim as 0..1
    float toV2 = 1.1764705f;
    float skirt = -0.25f;                           // the rim's height
    int rings = 33;
    int points = 8;
    int segments = points - 1;
    int half = rings / 2;
    int vertices = rings * points - 1;              // 0x107: the last vertex is not uploaded
    int vertexBytes = vertices * sizeof(SDomeVert); // 0x20E0
    if (pass == 0) {
        k = -1.0f;
        vLo = krMirrorV0;
        vRange = krLowerSkyV1;
        vbOffset = vertexBytes;
        base = vertices;
        indexDest = (unsigned short *)g_skyDomeLowerIndexData;
    } else {
        k = 1.0f;
        vLo = krSkyDomeStart;
        vRange = krSkyTop;
        vbOffset = 0;
        base = 0;
        indexDest = (unsigned short *)g_skyDomeUpperIndexData;
    }
    float angle = 0.0f;
    float y0 = k * skirt;
    float inv = 1.0f / k;
    vRange -= vLo;
    int vert = 0;
    for (int ring = 0; ring < rings; ring++) {
        float elevation = 0.0f;                     // the angle up from the rim
        g_domeVerts[vert].x = (float)(cosf(angle) * 1.0);   // ONLY-MATCHING: the rim's radius 1.0, as a double
        g_domeVerts[vert].y = y0;
        g_domeVerts[vert].z = (float)(sinf(angle) * 1.0);
        g_domeVerts[vert].diffuse = 0xFF00;
        float u = angle * toTurn;
        g_domeVerts[vert].u = angle * toTurn;
        g_domeVerts[vert].v = inv * y0 * vRange + vLo;
        vert++;
        for (int j = 0; j < segments; j++) {
            float up = elevation * toQuarter;       // 0 at the rim, 1 at the top
            float sq = up * up;
            float rr = 1.0f - sq;
            g_domeVerts[vert].x = cosf(angle) * rr;
            float yy = (up * 2.0f - sq) * k;
            g_domeVerts[vert].y = yy;
            g_domeVerts[vert].z = sinf(angle) * rr;
            g_domeVerts[vert].diffuse = 0xFF00;
            g_domeVerts[vert].u = u;
            yy = yy * inv;
            g_domeVerts[vert].v = yy * vRange + vLo;
            if (pass == 1) {                        // the second coordinate set (+0x18 / +0x1C: 0x32249 / 0x32255)
                g_domeVerts[vert].u2 = (angle * toTurn) * 2.0f;   // the brackets must stay
                g_domeVerts[vert].v2 = 1.0f - yy * toV2;
            }
            vert++;
            elevation = elevation + krDomeRingRowSpacing;
        }
        angle = krRingRimStep + angle;
    }

    BYTE *data;
    D3DVertexBuffer_Lock(g_effectVB, vbOffset, 0, &data, 0);
    memcpy(data, g_domeVerts, vertexBytes);

    short idx[1344];
    int n = 0;
    for (int ring = 0; ring < half; ring++) {
        short first = points * ring;
        short ringA = base + first;                 // the first vertices of two neighbouring rings
        int j = 0;                                  // must stay between ringA and ringB
        short ringB = base + first + points;
        do {
            idx[n] = ringA + j;
            idx[n + 1] = ringB + j;
            idx[n + 2] = ringA + j + 1;
            n += 3;
            idx[n] = ringB + j;
            idx[n + 1] = ringA + j + 1;
            idx[n + 2] = ringB + j + 1;
            n += 3;
            j++;
        } while (j < segments);
        short farRingA = base + points * (ring + half);     // the same half the way round
        j = 0;
        short farRingB = base + points * (ring + half + 1);
        do {
            idx[n] = farRingA + j;
            idx[n + 1] = farRingB + j;
            idx[n + 2] = farRingA + j + 1;
            n += 3;
            idx[n] = farRingB + j;
            idx[n + 1] = farRingA + j + 1;
            idx[n + 2] = farRingB + j + 1;
            n += 3;
            j++;
        } while (j < segments);
    }
    // All 1344 indices, 0xA80 bytes.
    memcpy(indexDest, idx, sizeof(idx));
}

// FUNCTION: 0x000323d0
// No blending, alpha test or z-writes; z-test on; no culling.
void BeginEffectPass()
{
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZENABLE, TRUE);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
}

// FUNCTION: 0x000324a0
// Default culling back on, stages 0 and 1 disabled, stage 1 wrapping in v, textures unbound.
void EndEffectPass()
{
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[1] = NULL;
}

// The passes that draw something. The callers also pass 0 and 5, which draw nothing. 2 returns at once; nobody passes it,
// and what it was is not known.
enum ESkyPass
{
    SKYPASS_VIEW     = 1,               // in a player's view
    SKYPASS_CUBE     = 4,               // in the picture of the surroundings that the cars reflect
    SKYPASS_MIRRORED = 6                // the mirrored sky for the water (CEnvironment::DrawEffectsAndFlare), shaders as in a view
};

// FUNCTION: 0x00032580
// Draws the sky dome for one pass (ESkyPass; the others draw nothing), centred on the camera and scaled to
// 1000 less than the distance of the far plane.
void DrawSkyDome(int mode)
{
    if (mode == 2)
        return;
    float scale = g_graphicsManager.m_farDistance - 1000.0f;
    g_rwXbStageTexture[0] = g_skyBackdropTex ? g_effectTarget : 0;
    CVec4 pos = *(const CVec4 *)g_graphicsManager.m_eye;
    __declspec(align(16)) float m[16];
    m[1] = 0.0f; m[2] = 0.0f; m[3] = 0.0f;
    m[4] = 0.0f; m[6] = 0.0f; m[7] = 0.0f;
    m[8] = 0.0f; m[9] = 0.0f; m[11] = 0.0f;
    m[12] = pos.x; m[13] = pos.y; m[14] = pos.z;
    m[0] = scale; m[5] = scale; m[10] = scale;
    m[15] = 1.0f;
    XGMATRIX world = *(XGMATRIX *)m;
    D3DDevice_SetStreamSource(0, g_effectVB, 0x20);
    if (mode == SKYPASS_VIEW) {
        RwXbSetVertexShader(g_graphicsManager.m_skyDomeVS);
        RwXbSetPixelShader(g_graphicsManager.m_skyDomePS);
        g_rwXbStageTexture[1] = (void *)g_skyViewTex;
        RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    } else if (mode == SKYPASS_CUBE) {
        RwXbSetVertexShader(g_graphicsManager.m_skyDomeMode4VS);
        RwXbSetPixelShader(g_graphicsManager.m_skyDomePS);
        g_rwXbStageTexture[1] = (void *)g_skyCubeTex;
    } else if (mode == SKYPASS_MIRRORED) {
        RwXbSetVertexShader(g_graphicsManager.m_skyDomeVS);
        RwXbSetPixelShader(g_graphicsManager.m_skyDomePS);
        g_rwXbStageTexture[1] = (void *)g_skyViewTex;
    } else {
        return;
    }
    XGMatrixMultiply((XGMATRIX *)m, &world, (XGMATRIX *)g_graphicsManager.m_viewProjMatrix);
    XGMatrixTranspose((XGMATRIX *)m, (const XGMATRIX *)m);
    D3DDevice_SetVertexShaderConstant4(0x70, m);
    float half[4] = { krHalfFrame, 0.5f, 0.5f, 1.0f };
    D3DDevice_SetPixelShaderConstant(0, half, 1);
    LightDraw(D3DPT_TRIANGLELIST, 0x540, g_skyDomeUpperIndexData);
    D3DDevice_SetStreamSource(0, NULL, 0);
}

// FUNCTION: 0x00032810
// Saves the current render target and depth buffer and renders into the effect target with no
// depth buffer (the same as CGraphicsManager::PushRenderTarget, 0x3C810, on globals).
void PushEffectTarget()
{
    D3DDevice_GetRenderTarget(&g_effectSavedTarget);
    D3DDevice_GetDepthStencilSurface(&g_effectSavedDepth);
    D3DDevice_SetRenderTarget(g_effectTarget, NULL);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// The `= 0` must stay: such globals lie in a block of their own.
D3DVertexBuffer *g_effectVB = 0;                         // 0x004A1CF8
int g_skyDomeUpperIndexData = 0;                                 // 0x004A1CFC
int g_skyDomeLowerIndexData = 0;                                // 0x004A1D00
D3DSurface *g_effectTarget = 0;                          // 0x004A1D04
D3DSurface *g_effectSavedTarget = 0;                     // 0x004A1D08
D3DSurface *g_effectSavedDepth = 0;                      // 0x004A1D0C
SDomeVert g_domeVerts[33 * 8 - 1];                       // 0x004D7060
// ==== end of data ====
