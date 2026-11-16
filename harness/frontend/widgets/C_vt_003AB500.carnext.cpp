// 0x158B10 FindNextCar (camera_005.cpp, matching): the real body as the stand-in for Func_E7640.
#include "camera/cartables.h"
// g_carIds: the real table, defined in camera_005.cpp (esc682).
const int   g_carClass[NUM_CARS] = { 1, 1, 1, 2 };
const int   g_carRank[NUM_CARS] = { 16, 16, 16, 0 };
const CgsID g_trafficIds[NUM_TRAFFIC_IDS] = { 1, 2 };
#include "../../../src/camera/camera_005.cpp"
