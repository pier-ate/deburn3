// Harness driver for src/vehicle/vehicleflags.cpp: two virtuals of the vehicle classes, reached through their vtables only, so both keep the
// declared convention.
#include "core/vec4.h"
#include "world/entitymgr.h"
#include "common/pin.h"

typedef bool (SStreamedBody::*PFN_Flags2)();
PIN_METHOD(SStreamedBody, IsOutsideStream, PFN_Flags2);
typedef int (SStreamedBody::*PFN_Flags)();
PIN_METHOD(SStreamedBody, IsCarOutsideStream, PFN_Flags);

extern "C" __declspec(dllexport) int HarnessEntry(SStreamedBody *v)
{
    return v->IsCarOutsideStream() + v->IsOutsideStream();
}
