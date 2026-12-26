// FLT_MAX at 0x003B172C, compiled without /GL: SnapToGroundShort (0x1631E0) compares against it
// from memory and does not fold `best != FLT_MAX` on the no-hit path, so LTCG must not see its value
// (esc150; an `extern const` defined in the /GL driver is folded like a literal).
extern const float g_k3B172C = 3.402823466e+38f;   // q31x: the whole-program link has it in core/pooldata.cpp, without /GL too (q19x: 16 source forms with the value visible all lose the compare, 39 / 44 at best)
