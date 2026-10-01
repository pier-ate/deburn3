// consts: header constants included by a.cpp and b.cpp (internal linkage, one copy per TU).
const int H_TABLE[4] = {0x11, 0x12, 0x13, 0x14};   // indexed -> must be emitted
const int H_SCALAR = 0x15;                          // only used by value -> folded
