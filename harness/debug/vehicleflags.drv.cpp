// Harness driver for src/debug/vehicleflags.cpp: two virtuals of the vehicle classes, reached through their vtables only, so both keep the
// declared convention.
#include "core/vec4.h"
#include "debug/entitymgr.h"
#include "common/pin.h"

typedef bool (SVehicleFlags::*PFN_Flags2)();
PIN_METHOD(SVehicleFlags, IsOutsideStream, PFN_Flags2);
typedef int (SVehicleFlags::*PFN_Flags)();
PIN_METHOD(SVehicleFlags, Func_1A98D0, PFN_Flags);

extern "C" __declspec(dllexport) int HarnessEntry(SVehicleFlags *v)
{
    return v->Func_1A98D0() + v->IsOutsideStream();
}
