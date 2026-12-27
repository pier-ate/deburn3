// esc518: the real body of 0x1637C0 AddPoint (src/camera/cameratuning.cpp, MATCH there) for the
// CB3BehaviourAftermath harness (esc510). With the stand-in (writes only sinks and path->m_numKeys) 0x159750
// re-read g_replayCameraBase from memory around each call; the game keeps the base in EBX.
#include "camera/cameratuning.h"
#include "camera/pathcamera.h"

// 0x1637C0: path in EAX, point in EDX (caller-pop).
void AddPoint(CCamPathObj *path, const CVec4 *p)
{
    CKey *keys = (CKey *)path;
    if (0 == path->m_numKeys) {
        path->m_length = 0.0f;
    } else {
        CVec4 d = Vec4Sub((keys + (path->m_numKeys - 1))->pos, *p);
        __m128 sq = _mm_mul_ps(d.v, d.v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        CVec4 t;
        t.v = _mm_add_ss(_mm_add_ss(sq, yzwx), _mm_shuffle_ps(yzwx, yzwx, 0x39));
        t.v = _mm_sqrt_ss(t.v);
        float dist;
        _mm_store_ss(&dist, t.v);
        (keys + (path->m_numKeys - 1))->dt = dist;
        path->m_length = path->m_length + keys[path->m_numKeys - 1].dt;
    }
    keys[path->m_numKeys].pos = *p;
    path->m_numKeys++;
}
