# Matching notes: src/eaonline/protohttp.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00219020 ProtoHttpCreate

FUNCTION: 0x00219020 _ProtoHttpCreate (k1s 9 -> MATCH: one `if (failed) { clean up } else { fill in }` with a single return.
Earlier notes: only EBX/EBP swapped between the ssl and buffer pointers; tried: declaration order x3, single `&&` condition vs nested ifs, `if (pBuf) { if (pHttp) .. }`, the failure branch first (ea21e, all 9); the permuter's MATCH needs a duplicated `pBuf != 0` test and `if (pBuf) return pHttp; else return pHttp;` (dead code, not applied): the game gives pBuf more weight than ours; ea23e: goto fail / nossl, an else arm, one
`pSsl && pBuf && pHttp` test with separate cleanup ifs (VC threads it to the same code), ternary clamp, nulling
the freed locals, reordered stores and declarations: all 9; best score 9)

## 0x002190E0 ProtoHttpUpdate

FUNCTION: 0x002190E0 _ProtoHttpUpdate (k1s 266 -> MATCH: the head scan's cursor set before its end, the blank scan testing for the
NUL too, the body loop a while with the full-buffer case first and one shared failure block, and the done test after the
header as two arms that both store 6 (one `||` moves that block behind the body loop). Earlier: first pass: states 1-4 agree in structure, the header parse and body loop differ in register homes / order (44 moved, 42 operand, 23 regalloc, 10 missing); tried: one form; suspect: the inlined number / strstr loops, ebx=2 / ebp=3 constants kept in registers; best score 266; the state machine: 1 connecting, 2 send the request, 3 first byte, 4 header, 5 body, 6 done, 7 failed)

## 0x00219570 ProtoHttpRequest

FUNCTION: 0x00219570 _ProtoHttpRequest (k1s 404 -> MATCH: the scheme copied by index, the host bound unsigned (sizeof), the compare an
__inline, HEAD / GET from the old mode. Earlier notes: first pass, parses [scheme://]host[:..]/path, reuses or reopens the connection and queues "GET|HEAD url HTTP/1.0"; tried: `char aScheme[0x40] = ""` (memset form 464 -> 404); suspect: the game inlines strlen/strcpy/strcat as loops and rep movs, unrolls the host copy 4x, stricmp as a local static; best score 404)
