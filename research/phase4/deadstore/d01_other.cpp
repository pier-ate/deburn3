#include <float.h>
struct V3 { float x, y, z; };
#define FIELDS V3 pos; V3 vel; int flags; float volume, pitch, range; int prio;
#define BODY pos.x = pos.y = pos.z = FLT_MIN; flags = 0; vel.x = vel.y = vel.z = 0.0f; \
             volume = range = pitch = -1.0f; prio = -1;
struct PD { FIELDS PD(); };
PD::PD() { BODY }
