// Glow sprites (include/render/glowpool.h): camera-facing quads that fade with the distance.
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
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
#include "core/rdataconst.h"
#include "render/glowpool.h"
#include "core/matrix.h"
#include "cg1/viewcamera.h"
#include "cg1/twod.h"
#include "app/racetask.h"
#include "render/viewrender.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krGlowShare = 0.53125f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants80(float r) { return r * krGlowShare; }

// The alignment is read from the 24 unused bytes in front of the array: 16 would leave 8 there.
__declspec(align(32)) CGlowSprite g_fxListParticles[270];                      // 0x0045D4C0 the sprites of all pools; CB3EffectsManager::Construct shares them out

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);    // 0x001D7D50 (RenderWare)

// The current RenderWare camera (RwCamera, rw/rwcore.h), of which only the near plane is read here. 0x7592A0 is the first field of
// RenderWare's globals (RwGlobals::curCamera).
struct SRwCameraNear { char pad[0x80]; float nearPlane; };
extern SRwCameraNear *g_rwCurrentCamera;     // 0x007592A0

// One vertex of a glow quad (0x18 bytes: position, colour, uv).
struct SGlowVertex
{
    RwV3d        pos;
    unsigned int colour;
    float        u, v;
};

// FUNCTION: 0x00042b00
void CGlowPool::Add(const RwV3d &pos, const CVec4 &colour, float range, float size, float pushDistance)
{
    if (count != max) {
        CGlowSprite *s = &sprites[count];
        CVec4 d = colour * 64.0f;
        s->pos.x = pos.x;
        s->pos.y = pos.y;
        s->pos.z = pos.z;
        s->range = range;
        s->halfSize = size * 0.5f;
        s->pushDistance = pushDistance;
        s->colour.x = d.x;
        s->colour.y = d.y;
        s->colour.z = d.z;
        s->m_2C = 0;
        count++;
    }
}

// FUNCTION: 0x00042bc0 DrawGlowPool
// Draws the pool's glows: each a quad that faces the camera, moved pushDistance towards it, fading out towards its range.
void DrawGlowPool(CGlowPool *pool, C2DTexture *tex)
{
    SRwCameraNear *view = g_rwCurrentCamera;
    if (pool->count == 0)
        return;
    CMatrix m;
    CViewTarget *target = g_graphicsManager.m_currentView->m_target;     // must stay a local
    m = target->m_placement.ToMatrix();
    CVec4 eye = *(CVec4 *)g_graphicsManager.m_eye;
    CVec4 left;
    left.v = m.row[0].v;
    CVec4 up;
    up.v = m.row[1].v;
    up.Normalise();
    left.Normalise();
    InvertRigid(&m);
    g_2dBoundTexture = tex;
    SGlowVertex q[4];
    CVec4 corner0, corner1, corner2, corner3;
    for (int i = 0; i < pool->max; i++) {
        CGlowSprite *s = &pool->sprites[i];
        CVec4 inView;       // as the camera sees it: z is how far in front
        {
            CVec4 place;    // must stay in a block of its own
            place = *(CVec4 *)s;
            inView = TransformPoint(m, place);
        }
        if (kNearZero >= Abs(s->range))     // the constant (2^-16) must come first
            continue;
        if (view->nearPlane >= inView.z)
            continue;
        if (inView.z >= s->range)
            continue;
        CVec4 toLeft = left * s->halfSize;
        CVec4 centre;
        centre = *(CVec4 *)s;
        CVec4 toTop = up * s->halfSize;
        CVec4 push;         // away from the eye; taken off below, which brings the quad nearer
        push.v = _mm_sub_ps(centre.v, eye.v);
        push.Normalise();
        float ratio = (inView.z - view->nearPlane) / (s->range - view->nearPlane);
        push = push * s->pushDistance;
        unsigned int col = (unsigned int)((1.0f - ratio) * 255.0f);
        col = (col << 8) | ((int)s->colour.x & 0xff);
        col = (col << 8) | ((int)s->colour.y & 0xff);
        col = (col << 8) | ((int)s->colour.z & 0xff);
        q[0].colour = col;
        q[1].colour = col;
        q[2].colour = col;
        q[3].colour = col;
        corner0.v = _mm_sub_ps(_mm_sub_ps(_mm_add_ps(centre.v, toLeft.v), toTop.v), push.v);
        q[0].pos = *(RwV3d *)&corner0;
        corner1.v = _mm_sub_ps(_mm_sub_ps(_mm_sub_ps(centre.v, toLeft.v), toTop.v), push.v);
        q[1].pos = *(RwV3d *)&corner1;
        corner2.v = _mm_sub_ps(_mm_add_ps(_mm_sub_ps(centre.v, toLeft.v), toTop.v), push.v);
        q[2].pos = *(RwV3d *)&corner2;
        corner3.v = _mm_sub_ps(_mm_add_ps(_mm_add_ps(centre.v, toLeft.v), toTop.v), push.v);
        q[3].pos = *(RwV3d *)&corner3;
        q[0].u = 0.0f; q[0].v = 0.0f;
        q[1].u = 1.0f; q[1].v = 0.0f;
        q[2].u = 1.0f; q[2].v = 1.0f;
        q[3].u = 0.0f; q[3].v = 1.0f;
        RwXbDrawWithState(8 /* D3DPT_QUADLIST */, 4, (int)q, sizeof(SGlowVertex));
    }
}
