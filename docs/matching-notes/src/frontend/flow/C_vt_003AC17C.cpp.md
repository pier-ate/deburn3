# Matching notes: src/frontend/flow/C_vt_003AC17C.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0006ECC0 FlowState17C_6ECC0

`g_xnetLink.CXNetLink::Disconnect();`
q17x: qualified (here and below): g_xnetLink is a place in g_netSession, so VC does not know its class for sure and would call by vtable

## 0x0006EE00 C_vt_003AC17C::OnMessage

`return;`
a non-empty arm keeps label 3, so 4 labels -> jump table (esc22 S02)
