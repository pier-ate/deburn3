// Random-number constants (block H1, 521 files). The scale comes from the integer: the small files at the end
// of the link have its initialiser but no 2^32 float.
#ifndef CORE_CONSTS_RANDOMCONSTS_H
#define CORE_CONSTS_RANDOMCONSTS_H

const unsigned int kuRandomMax = 0xFFFFFFFF;
const float krRandomRange      = 4294967296.0f;                 // kept by core/consts/randomfloat.h
const float krRandomIntToUnit  = 1.0f / (float)kuRandomMax;     // 2^-32

#endif
