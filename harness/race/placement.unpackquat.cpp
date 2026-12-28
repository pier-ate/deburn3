// Stand-in for 0x117520 UnpackQuat (vehicle/playercarphysics, not decompiled): a reconstruction of
// the real body, so its convention (slot in EAX, packed in EDI) and clobbers come out the same.
#include "race/placement.h"

CQuat UnpackQuat(unsigned packed)
{
    unsigned n = packed >> 14;
    int k = (int)Sqrt((float)(int)n);
    float b;
    float a = (float)k * 0.0019569471f * 1.5707964f;
    if (k * 2 > 0)
        b = (float)(int)(n - k * k) / (float)(k * 2) * 1.5707964f;
    else
        b = 0.0f;
    float ca = Cos(a);
    float sb = Sin(b);
    float w = (float)(int)(packed & 0x3FF) * 0.0009775171f;
    float r = Sqrt(1.0f - w * w);
    float x, y, z;
    if (r > 0.001f) {
        x = r * sb;
        y = r * ca;
        z = 1.0f - x * x - y * y - w * w;
        z = z > 0.0f ? Sqrt(z) : 0.0f;
        if (packed & 0x400)  x = 0.0f - x;
        if (packed & 0x800)  y = 0.0f - y;
        if (packed & 0x1000) z = 0.0f - z;
        if (packed & 0x2000) w = 0.0f - w;
    } else {
        x = y = z = 0.0f;
    }
    CQuat q;
    q.x = x;
    q.y = y;
    q.z = z;
    q.w = w;
    return q;
}
