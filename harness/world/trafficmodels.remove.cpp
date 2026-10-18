// Stand-in for CB3TrafficVehicle::Remove (0x1A75A0, this=ECX; recursive through the driver at +0x110).
// esc127: shaped like the game's body: a member of a recursive cycle keeps its declared thiscall convention
// (R1), so the stand-in recurses too (the old opaque tail-call body came out this=EAX); it sets the +0x17A flag,
// calls out, recurses on +0x110 and clears +0x174, using this after its calls (EDI in the game).
#include "traffic/trafficcar.h"
static void (*volatile g_fpRemove)();
volatile int g_sinkRemove;
void CB3TrafficVehicle::Remove()
{
    *((unsigned char *)this + 0x17A) |= 1;
    g_fpRemove();
    CB3TrafficVehicle *next = *(CB3TrafficVehicle **)((char *)this + 0x110);
    if (next && !(*((unsigned char *)this + 0x174) & 2))
        next->Remove();
    g_fpRemove();
    *((unsigned char *)this + 0x174) = 0;
}
