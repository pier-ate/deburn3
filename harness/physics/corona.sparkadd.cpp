// i7b: the REAL CSparkPool::Add (0x43FC0). The old stand-in in corona.drv.cpp stored its pointer arguments, which made
// SpawnParticlesAlongLine's velocity escape in the harness only (6 here, 78 in the whole-program link).
#include "../../src/render/addspark.cpp"
