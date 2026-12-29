# Matching notes: include/hud/awardmessage.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define g_awardRows (g_awardRowTab - 1)`
b7x: the lookup counts from 1; 0x38915C itself is a float constant

Inlined into CB3HUDPrimaryMessage::Init 0x54630 (no out-of-line copy). The arguments are
evaluated before the body, so the dict's m_owner load follows the caller's m_progress store and
the three argument stores come after the zero stores (esc605: 49 -> MATCH; open-coded stores
in either order scheduled differently).
