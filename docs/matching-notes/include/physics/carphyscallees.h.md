# Matching notes: include/physics/carphyscallees.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Conventions of the undecompiled functions the remaining physics/vehicle functions call (esc42, from
tools/convprobe.py on the original). Declarations here are free-function stand-in shapes using the
canonical layouts of physics/cardamage.h; when a TU already declares the function (listed below with its
header) use that declaration instead. Under LTCG the register a parameter arrives in is decided by the
compiler: the declarations give the parameter list, the comments give where the game passes each one.
