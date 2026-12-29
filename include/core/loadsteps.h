// The step counters of the functions that are called every frame until they return true (Prepare, PrepareStep, LoadStep ..):
// each class counts its own steps from 1 up, but these four numbers mean the same in all that use them.
#ifndef CORE_LOADSTEPS_H
#define CORE_LOADSTEPS_H

enum ELoadStep
{
    LOADSTEP_BEGIN     = 1,             // nothing is loaded yet: start at the first step
    LOADSTEP_READY     = 0x17,          // all steps are done
    LOADSTEP_RELEASED  = 0x18,          // after Release: the next Prepare starts at the first step again
    LOADSTEP_DESTROYED = 0x19           // after Destruct or the like: not to be used again (only CMusicPlayer::PrepareStep starts from it)
};

#endif
