# Matching notes: src/eaonline/eaonline_226500.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

EA online SDK: the asynchronous host lookup list (.text 0x226500-0x226970, config/tu_split_eaonline.csv ea22):
a linked list of pending lookups (an Xbox user id or a host name), polled until the XDK has an answer.
Callers: 0x222390..0x222450 (list create / add / get result / destroy). Non-/GL C compiled as C++ with C linkage
(tools/srcsets.py; see src/eaonline/tagfield.cpp); the helpers with register parameters are `static` (ea3e).

## 0x00226500 EaDnsAdd

FUNCTION: 0x00226500 _EaDnsAdd
ea10e: the tail walk is a `for` over the link slot with an empty body; the same walk as a `while` drops the
loop-entry copy (33), a cursor + tail pair swaps EAX / ECX (6).

## 0x002265E0 EaDnsStepUser

a flag local, not the condition itself: the game lays the lookup arm first and the matching-user arm
after it (`je` out of line from the second compare; ea16e: every if / || / && / goto form gave 28)

## 0x002267E0 EaDnsCreate

the zeroing through a copy of the pointer (`xor ecx,ecx; mov edx,eax`) is memset (ea8e / ea16e)
