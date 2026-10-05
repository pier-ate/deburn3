#!/bin/sh
# usage: count.sh file.cpp symsub  -> per function: number of stack slots stored more than once (kept dead stores)
python "$(dirname "$0")/../conventions/run.py" "$@" --dis 2>&1 | awk '
/^\(base\)/{ if (name!="") { d=0; for (k in c) if (c[k]>1) d++; print name, "dup-stored slots:", d } ; name=$2; delete c }
/mov(ss|) (dword|byte) ptr \[esp[^]]*\], /{ match($0, /\[esp[^]]*\]/); c[substr($0,RSTART,RLENGTH)]++ }
END{ d=0; for (k in c) if (c[k]>1) d++; print name, "dup-stored slots:", d }'
