// deburn3 web build: force-included into every TU the web build compiles (tools/webbuild.py `-include`), before
// anything else. Only what the MSVC compiler predefines or implies; everything Win32 comes from windows.h here.
#pragma once

// VC 7.1 / `/Zc:wchar_t-`: wchar_t is a typedef of unsigned short, not a keyword (the game's UTF16 text and L"" literals
// mix freely); the build passes -fshort-wchar and -fno-wchar (tools/webbuild.py)
#if defined(__cplusplus) && !defined(_WCHAR_T_DEFINED)
#define _WCHAR_T_DEFINED
// Emscripten's em_asm.h specialises a template for both wchar_t and unsigned short; include it first with wchar_t
// standing for a type of its own (its guard keeps it from being read again)
struct __b3_em_asm_wchar {};
#define wchar_t __b3_em_asm_wchar
#include <emscripten/em_asm.h>
#undef wchar_t
typedef unsigned short wchar_t;
#endif

// MSVC's calling-convention keywords: clang accepts them on wasm32 with a warning (ignored), as long as
// -fms-extensions is on; the build passes -Wno-ignored-attributes.
#include "msvccrt.h"

// -fms-extensions makes `__unaligned` a keyword, and Emscripten's xmmintrin.h names a struct `__unaligned`; neither
// the game nor the port uses the keyword
#define __unaligned __b3_unaligned_struct
