// Stand-in for CParticleType::AddParticle (0x35C00): this=EAX, pos=EDX, nine more stack dwords, ret 0x24; realigns the stack.
// esc248 (from decompdecomp): the real body (copy of src/render/streaks.cpp), so its callers see the game's
// leaf (size, clobbers).
// h1b: the copy still had the pre-esc532 statement order (pos.y first, a memberwise colour copy), and LTCG then
// pushed `this` with pos=EAX / colour=EDX: the same register set, so the conv line said SAME, but every caller's
// argument set-up differed. Keep it equal to streaks.cpp's MATCHing body.
#include "fx/effectsmanager.h"
#include "render/trails.h"
#include "common/conv.h"
bool CParticleType::AddParticle(const CVec4 &pos, const CVec4 &colour, float segTime, float inner, float width,
                         float u, float v, float alpha, bool force, bool second)
{
    CONV_STACK(colour); CONV_STACK(segTime); CONV_STACK(inner); CONV_STACK(width); CONV_STACK(u); CONV_STACK(v);
    CONV_STACK(alpha); CONV_STACK(force); CONV_STACK(second);
    CParticleRing *list = second ? &lists[1] : &lists[0];
    CParticle *seg = &list->segs[list->next];
    float *c0 = seg->vel;
    if (!force) {
        if (time - seg->time < list->life) {
            return false;
        }
    }
    CVec4 c;
    c.v = colour.v;
    seg->pos[0] = pos.x;
    seg->pos[1] = pos.y;
    seg->pos[2] = pos.z;
    seg->time = segTime;
    c0[0] = c.x;
    c0[1] = c.y;
    c0[2] = c.z;
    seg->spin = alpha;
    seg->halfLightRange = width * 0.5f;
    seg->midLight = inner + seg->halfLightRange;
    seg->size = u;
    seg->opacity = v;
    list->lastTime = segTime;
    if (!list->next) {
        list->next = list->count;
    }
    list->next--;
    return true;
}
