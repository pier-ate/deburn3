// The step counters of the functions that are called every frame until they return true (Prepare, PrepareStep, LoadStep ..):
// each class counts its own steps from 1 up, but the ends are the same in all of them.
#ifndef CORE_LOADSTEPS_H
#define CORE_LOADSTEPS_H

enum ELoadStep
{
    LOADSTEP_BEGIN     = 1,             // nothing is loaded yet: start at the first step
    LOADSTEP_READY     = 0x17,          // all steps are done
    LOADSTEP_RELEASED  = 0x18,          // after Release: the next Prepare starts at the first step again
    LOADSTEP_DESTROYED = 0x19           // after Destruct or the like: the same
};

#endif
