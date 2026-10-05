#include <new>
#include <float.h>
struct V3 { float x, y, z; };
struct P { V3 pos; V3 vel; int flags; float volume, pitch, range; int prio; P(); };
inline P::P() { pos.x = pos.y = pos.z = FLT_MIN; flags = 0; vel.x = vel.y = vel.z = 0.0f;
                volume = range = pitch = -1.0f; prio = -1; }
struct Q { V3 pos; V3 vel; int flags; float volume, pitch, range; int prio; Q(); };
Q::Q() { pos.x = pos.y = pos.z = FLT_MIN; flags = 0; vel.x = vel.y = vel.z = 0.0f;
         volume = range = pitch = -1.0f; prio = -1; }
// keep an out-of-line user so the inline body is emitted in this module
__declspec(noinline) void *MakeP(void *m) { return new (m) P; }
