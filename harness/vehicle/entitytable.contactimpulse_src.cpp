// HARNESS-ORDER: link-first
// (q22x) contactimpulse.cpp was part of entitytable.cpp and stands in front of it in the game's link order: 0x112E70 matches only in that order.
#include "../../src/vehicle/contactimpulse.cpp"
// (q34x) 0x112E70 is a tie (config/ties.csv): two loads of one priority whose order follows the symbol numbers modulo 64. It is right at about 45 of
// the 64 positions; since five tuning values of entitytable.cpp are function statics it stood just outside. These names only move the numbers.
int g_tiePad0, g_tiePad1, g_tiePad2, g_tiePad3, g_tiePad4, g_tiePad5, g_tiePad6, g_tiePad7, g_tiePad8, g_tiePad9;
int g_tiePadA, g_tiePadB, g_tiePadC, g_tiePadD, g_tiePadE, g_tiePadF;
