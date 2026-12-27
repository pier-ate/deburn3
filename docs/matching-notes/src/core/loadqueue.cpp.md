# Matching notes: src/core/loadqueue.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00011030 CLoadQueue::Init

FUNCTION: 0x00011030 ?Init@CLoadQueue@@
A void method, not a constructor (esc285): written as CLoadQueue() the implicit `return this`
put `this` in EAX instead of the game's EDX (score 14 with every body form tried).
