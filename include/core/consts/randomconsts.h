// Random-number constants (532 files). krRandomIntToUnit turns a random 32-bit integer into 0 to 1 (core/random.h). It must be
// made from the integer: 11 small files have it but no 2^32 float.
#ifndef CORE_CONSTS_RANDOMCONSTS_H
#define CORE_CONSTS_RANDOMCONSTS_H

const unsigned int kuRandomMax = 0xFFFFFFFF;
const float krRandomRange      = 4294967296.0f;                 // kept by core/consts/randomfloat.h
const float krRandomIntToUnit  = 1.0f / (float)kuRandomMax;     // 2^-32

#endif
