// PC port: run-time evaluation of the XBE's .CRT$XCU initialisers (port/platform/xcueval.cpp, docs/research/pc-port.md
// "XCU at run time (xcu1)"). The build carries no values from the game: the table is decoded from the user's
// default.xbe at start-up.
#pragma once

#include <stddef.h>
#include <vector>

struct PortXcuWrite {
    unsigned addr;
    unsigned value;
    unsigned size;   // 1 / 2 / 4; 0x100 | 4 = an address stored as an integer (translated); 0 = constructor marker
                     // (addr = the initialiser's own address, value = its slot in the table)
};

struct PortXcuStats {
    unsigned initialisers, evaluated, constructors, unknown;
    double ms;   // wall time of the evaluation
};

// Evaluates every initialiser of the .CRT$XCU table in `file` (the whole default.xbe), in table order, into the
// result PortXcuResult() returns. Replaces an earlier result. An initialiser the evaluator does not know is reported
// on stderr and left out (never guessed).
void PortXcuEvaluate(const unsigned char *file, size_t size, PortXcuStats *stats);
const std::vector<PortXcuWrite> &PortXcuResult();

// B3_XCU_DUMP=<file> writes the result as little-endian {addr, value, size} dwords; B3_XCU_CHECK=<file> compares it
// with such a file (tools/portxcu.py --write-ref: the build-time evaluator's table) entry by entry and exits 0 when
// identical, 1 otherwise. Called by the start-up after the evaluation.
void PortXcuDiagnostics();
