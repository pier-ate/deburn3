// Front-end 3D helpers (config/tu_split.csv tu 336, 0xF2E70-0xF67B0, .CRT$XCU segment 317:
// headers H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/fe3d.h"
#include "frontend/feicons.h"           // CFeSpriteDef, g_feWhite

// FUNCTION: 0x000f3170
// The two multiplies stay separate statements (written as one expression the compiler folds them
// into a single multiply by 182.04). Unsigned short targets convert on x87 through _ftol2.
void CSprite::SetAngles(float pitch, float yaw)
{
    float p = pitch * (1.0f / 180.0f);
    float y = yaw * (1.0f / 360.0f);
    angle0 = (unsigned short)(p * 65535.0f);
    angle1 = (unsigned short)(y * 65535.0f);
}

// FUNCTION: 0x000f31b0
void CSprite::SetScale(float x, float y)
{
    scale0 = (unsigned short)(x * 65535.0f);
    scale1 = (unsigned short)(y * 65535.0f);
}

// FUNCTION: 0x000f2e70  (NONMATCHING: the game recomputes the latitude clamp and lat*90-90 inside the column loop (lat lives in its stack slot, reloaded after each call) where this hoists them; also the out-of-line CMatrix::Rotation (0x11900: axis=EAX, slot pushed) has another convention here. tried: address-taken lat)
// Fills the globe's three tables, one vertex per (row, column).
void CGlobeMesh::Build()
{
    int n = 0;
    for (int i = 0; i < kGlobeRows; i++) {
        float lat = (float)(i - 16) * 0.0625f;
        for (int j = 0; j < kGlobeCols; j++) {
            float lon = (float)(j - 32) * 0.03125f;

            float c = lat;
            if (c > 0.875f)
                c = 0.875f;
            else if (c < -0.875f)
                c = -0.875f;
            c *= 1.1428572f;
            pos[n] = Vec4Add(g_unitX * (lon * 2.0f), g_unitY * c);

            CMatrix m1 = CMatrix::Rotation(g_unitY, lon * -180.0f);
            CMatrix m2 = CMatrix::Rotation(m1.row[0], lat * 90.0f - 90.0f);
            up[n] = m2.row[1];
            dir[n] = GlobeDirection(lon, lat);
            n++;
        }
    }
}

// FUNCTION: 0x000f3000
// Rotation (0x11900) and TransformPoint (0x13CA0) are called out of line, as in the game, under the driver's
// inlining budget (HARNESS-LINK, esc9); both results are assigned (read back through the returned pointer).
// __stdcall: slot=EDI, lon=XMM0, lat on the stack, ret 4.
CVec4 __stdcall GlobeDirection(float lon, float lat)
{
    CMatrix m;
    m = CMatrix::Rotation(g_unitY, lon * -180.0f);
    if (lat > 0.875f)
        lat = 0.875f;
    else if (lat < -0.875f)
        lat = -0.875f;
    lat *= 1.1428572f;
    CVec4 p = Vec4Add(-g_unitZ, g_unitY * lat);
    CVec4 r;
    r = TransformPoint(m, p);
    return r;
}

// FUNCTION: 0x000f30f0  (NONMATCHING: draw-callback store comes after the g_localOwnerId load, and the first pos store is scheduled earlier; tried CVec4/raw temps, sequential statements)
bool InitGlobeSprite(CFeSpriteDef *spr)
{
    CVec2 p(0.0f, 0.0f);                // named locals keep four separate stack slots
    CVec2 s(0.0f, 0.0f);
    spr->pos = p;
    spr->size = s;
    spr->colour = g_feWhite;
    spr->draw = DrawGlobe;
    g_globeMesh = (CGlobeMesh *)g_scratchLock.TryAcquire(g_localOwnerId);
    if (!g_globeMesh)
        return false;
    g_globeMesh->Build();
    return true;
}
