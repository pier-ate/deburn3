// deburn3 web build: <mmintrin.h> (MMX). WebAssembly SIMD has no 64-bit vectors; the one TU that includes this header
// (src/world/trafficsystem.cpp) uses only SSE intrinsics, so this only brings in the SSE headers.
#pragma once
#include <xmmintrin.h>
