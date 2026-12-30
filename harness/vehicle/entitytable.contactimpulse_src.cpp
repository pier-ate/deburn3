// HARNESS-ORDER: link-first
// (q22x) contactimpulse.cpp was part of entitytable.cpp and stands in front of it in the game's link order: 0x112E70 matches only in that order.
#include "../../src/vehicle/contactimpulse.cpp"
// (q34x) 0x112E70 is a tie (config/ties.csv): two loads of one priority whose order follows the symbol numbers modulo 64. It is right at about 45 of
// the 64 positions. The 16 pad names that stood here are not needed since the 28 monitor ids are single variables (pc2).
