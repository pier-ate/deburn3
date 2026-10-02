// Physics debug drawing (provisional; config/tu_split.csv tu 385, 0x1319C0-0x132950).
// Not yet attempted: 0x131F60 (the suspension/wheel overlay, 0x9DF bytes).
#include "physics/physicsdebug.h"

// FUNCTION: 0x001319c0
void CDebugArrow::Set(const CVec4 &colour, const CVec4 &tail, const CVec4 &tip, const CVec4 &head1, const CVec4 &head2)
{
    CRGBA rgba;
    rgba.Set(colour);
    v[0].SetPos(tail);
    v[0].colour = rgba;
    v[1].SetPos(tip);
    v[1].colour = rgba;
    v[2].SetPos(head1);
    v[2].colour = rgba;
    v[3].SetPos(tip);
    v[3].colour = rgba;
    v[4].SetPos(tip);
    v[4].colour = rgba;
    v[5].SetPos(head2);
    v[5].colour = rgba;
}

// FUNCTION: 0x00131a80
void CPhysicsDebug::DrawBoxes()
{
    CVec4 colour;
    colour.x = 0.6f;
    colour.y = 1.0f;
    colour.z = 0.6f;
    colour.w = 1.0f;
    CDebugBox box;
    CDebugVertex v[24];
    for (int i = 0; i < 24; i++)
        v[i].colour.Set(colour);
    for (int part = 0; part < 7; part++) {
        GetBox(part, &box);
        const CVec4 &m = box.min;
        const CVec4 &M = box.max;
        v[0].x = M.x;  v[0].y = M.y;  v[0].z = M.z;
        v[1].x = M.x;  v[1].y = m.y;  v[1].z = M.z;
        v[2].x = M.x;  v[2].y = M.y;  v[2].z = M.z;
        v[3].x = m.x;  v[3].y = M.y;  v[3].z = M.z;
        v[4].x = M.x;  v[4].y = M.y;  v[4].z = M.z;
        v[5].x = M.x;  v[5].y = M.y;  v[5].z = m.z;
        v[6].x = m.x;  v[6].y = M.y;  v[6].z = m.z;
        v[7].x = m.x;  v[7].y = M.y;  v[7].z = M.z;
        v[8].x = m.x;  v[8].y = M.y;  v[8].z = m.z;
        v[9].x = M.x;  v[9].y = M.y;  v[9].z = m.z;
        v[10].x = m.x; v[10].y = M.y; v[10].z = m.z;
        v[11].x = m.x; v[11].y = m.y; v[11].z = m.z;
        v[12].x = m.x; v[12].y = m.y; v[12].z = M.z;
        v[13].x = m.x; v[13].y = m.y; v[13].z = m.z;
        v[14].x = m.x; v[14].y = m.y; v[14].z = M.z;
        v[15].x = m.x; v[15].y = M.y; v[15].z = M.z;
        v[16].x = m.x; v[16].y = m.y; v[16].z = M.z;
        v[17].x = M.x; v[17].y = m.y; v[17].z = M.z;
        v[18].x = M.x; v[18].y = m.y; v[18].z = m.z;
        v[19].x = M.x; v[19].y = m.y; v[19].z = M.z;
        v[20].x = M.x; v[20].y = m.y; v[20].z = m.z;
        v[21].x = m.x; v[21].y = m.y; v[21].z = m.z;
        v[22].x = M.x; v[22].y = m.y; v[22].z = m.z;
        v[23].x = M.x; v[23].y = M.y; v[23].z = m.z;
        BeginDebugDraw();
        SetDebugUntextured();
        DrawDebugLines(m_matrix, v, 24);
        ResetAlphaBlend();
    }
}

// FUNCTION: 0x00131e30
void CPhysicsDebug::DrawRect(float x0, float y0, float z0, float x1, float y1, float z1, const CVec4 *colour)
{
    CDebugVertex v[4];
    for (int i = 0; i < 4; i++)
        v[i].colour.Set(*colour);
    v[0].x = x0;
    v[0].y = y1;
    v[0].z = z0;
    v[1].x = x0;
    v[1].y = y0;
    v[1].z = z0;
    v[2].x = x1;
    v[2].y = y1;
    v[2].z = z1;
    v[3].x = x1;
    v[3].y = y0;
    v[3].z = z1;
    BeginDebugDraw();
    SetDebugUntextured();
    DrawDebugTriStrip(m_matrix, v, 4);
    ResetAlphaBlend();
}
