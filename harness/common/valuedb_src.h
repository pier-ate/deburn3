// (q33x) src/cg1/valuedb/valuedb.cpp for the harness of another file. Since q33x it also defines g_valueDB, which these harnesses define
// themselves (most of them without /GL, *.vdbptr.nogl.cpp): the file's own pointer gets another name here; nothing reads it.
#include "core/valuedb.h"
#define g_valueDB g_valueDBOfValueDBFile
#include "../../src/cg1/valuedb/valuedb.cpp"
#undef g_valueDB
