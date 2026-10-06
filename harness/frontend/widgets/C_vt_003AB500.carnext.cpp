// 0x158B10 FindNextCar (camera_005.cpp, matching): the real body as the stand-in for Func_E7640.
#include "camera/cartables.h"
const CgsID g_carIds[NUM_CARS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };
const int   g_carClass[NUM_CARS] = { 1, 1, 1, 2 };
const int   g_carRank[NUM_CARS] = { 16, 16, 16, 0 };
const CgsID g_trafficIds[NUM_TRAFFIC_IDS] = { 1, 2 };
#include "../../../src/camera/camera_005.cpp"
