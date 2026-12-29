// .rdata const objects this TU reads from memory, compiled without /GL so LTCG cannot fold them into the
// expression (esc203; esc208/esc212: every positive degree-to-radian multiply in the game reads pi/180 from 0x3A1248).
extern const float g_k3A1248 = 0.017453292f;  // 0x003A1248 pi/180
// q28x: collidingbody.cpp's start-up constants
extern const float krSkidMinSq = 1440000.0f;  // 0x005A538C
extern const float krRestSpin2 = 0.09f;       // 0x005A3A94
