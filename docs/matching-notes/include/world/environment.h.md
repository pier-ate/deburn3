# Matching notes: include/world/environment.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

sin el, sin az * cos el; SetupFlareA 0x32DC0 projects it). esc656: was m_color

`float      m_sunColour[3];`
+0x70 the sun flare's rgb (SetupFlareA scales it by 128). esc656: was m_sunDir

`float      m_90;`
+0x90 the sun flare's size (SetupFlareA's last argument; esc230: float)
