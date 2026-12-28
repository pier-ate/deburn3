// Harness driver for src/vehicle/vehicleflags.cpp: two virtuals of the vehicle classes, reached through their vtables only, so both keep the
// declared convention.
#include "core/vec4.h"
#include "world/entitymgr.h"
#include "common/pin.h"

typedef bool (SVehicleFlags::*PFN_Flags2)();
PIN_METHOD(SVehicleFlags, IsOutsideStream, PFN_Flags2);
typedef int (SVehicleFlags::*PFN_Flags)();
PIN_METHOD(SVehicleFlags, IsCarOutsideStream, PFN_Flags);

extern "C" __declspec(dllexport) int HarnessEntry(SVehicleFlags *v)
{
    return v->IsCarOutsideStream() + v->IsOutsideStream();
}
