// The type of the header's constant vectors: 16 bytes, built by a constructor. LTCG turns the
// constructor calls into static data (.data 0x3F7CA0-0x418290, all-zero ones go to .bss), but every
// object still takes two of the compiler's $E/$S numbers, which the .bss order of the floats behind it
// depends on (docs/research/bss-order.md).
#ifndef CORE_CONSTS_CONSTVECTOR_H
#define CORE_CONSTS_CONSTVECTOR_H

struct __declspec(align(16)) CConstVector
{
    CConstVector(float rX, float rY, float rZ, float rW = 0.0f) : x(rX), y(rY), z(rZ), w(rW) {}

    float x, y, z, w;
};

#endif
